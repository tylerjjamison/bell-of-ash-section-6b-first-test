#include "BoaGame.h"
#include "BoaTables.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "EvoVisuals.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace BoaLook
{
	// Linear versions of the browser build's colors
	static const FLinearColor Gold(1.f, 0.67f, 0.19f), Red(1.f, 0.051f, 0.04f), Ember(1.f, 0.145f, 0.012f), Stillness(0.578f, 0.479f, 0.871f), Pale(0.62f, 0.79f, 1.f),
		Rock(0.1f, 0.075f, 0.12f), Ink(0.85f, 0.82f, 0.75f), Wave(1.f, 0.262f, 0.127f), Bright(1.f, 0.82f, 0.6f);
	static constexpr double Scale = 2.0;	// centimetres in one browser pixel
	static FVector At(double X, double Y, double Z = 0.0) { return FVector((X - Boa::Room.X) * Scale, (Y - Boa::Room.Y) * Scale, Z); }
	static EvoScene::FV3 Scene(const FVector& V) { EvoScene::FV3 O; O.X = static_cast<float>(V.X); O.Y = static_cast<float>(V.Y); O.Z = static_cast<float>(V.Z); return O; }
	static float Deg(double Radians) { return static_cast<float>(Radians * 57.29577951); }
	static float InOut(float K) { K = FMath::Clamp(K, 0.f, 1.f); return K < 0.5f ? 2.f * K * K : 1.f - (2.f - 2.f * K) * (2.f - 2.f * K) * 0.5f; }
	static float Out(float K) { K = 1.f - FMath::Clamp(K, 0.f, 1.f); return 1.f - K * K * K; }
	static float Near(float Rate, float Dt) { return 1.f - FMath::Exp(-Rate * Dt); }
	static float TurnTo(float From, double To, float Most) { return From + FMath::Clamp(static_cast<float>(Boa::AngleBetween(From, To)), -Most, Most); }
}

ABoaPawn::ABoaPawn()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(RootComponent);
	FPostProcessSettings& Post = Camera->PostProcessSettings;
	Post.bOverride_AutoExposureMinBrightness = true; Post.AutoExposureMinBrightness = 1.f;
	Post.bOverride_AutoExposureMaxBrightness = true; Post.AutoExposureMaxBrightness = 1.f;
	Post.bOverride_MotionBlurAmount = true; Post.MotionBlurAmount = 0.f;
	Post.bOverride_BloomIntensity = true; Post.bOverride_VignetteIntensity = true; Post.bOverride_FilmGrainIntensity = true;
	Post.bOverride_SceneFringeIntensity = true; Post.bOverride_ColorSaturation = true; Post.bOverride_ColorContrast = true;
	MagicLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("MagicLight"));
	MagicLight->SetupAttachment(RootComponent);
	MagicLight->IntensityUnits = ELightUnits::Candelas;
	MagicLight->Intensity = 0.f; MagicLight->AttenuationRadius = 900.f; MagicLight->CastShadows = false;
	bUseControllerRotationYaw = false;
}

void ABoaPawn::BeginPlay()
{
	Super::BeginPlay();
	Tables = NewObject<UBoaTables>(this);
	bReady = Tables->LoadFight(StartingClass, Difficulty, Build);
	for (const FString& Problem : Tables->Problems) { UE_LOG(LogTemp, Error, TEXT("Bell of Ash: %s"), *Problem); }
	if (!bReady) { return; }
	Sim.C = Tables->Fight;
	Sim.Reset(static_cast<unsigned>(FMath::Rand()) + 1u);
	bAutoplay = FParse::Param(FCommandLine::Get(), TEXT("BoaAutoplay"));

	UWorld* World = GetWorld();
	const FVector Lantern = BoaLook::At(Sim.C.T.StartX - 45.0, Boa::Room.Y);
	for (const double Angle : Boa::Braziers)
	{
		const double R = Boa::Room.R - Boa::BrazierInset;
		Fires.push_back(BoaLook::Scene(BoaLook::At(Boa::Room.X + FMath::Cos(Angle) * R, Boa::Room.Y + FMath::Sin(Angle) * R)));
	}
	Fx = World->SpawnActor<AEvoFx>();
	if (bBuildArena)
	{
		const float Radius = static_cast<float>(Boa::Room.R * BoaLook::Scale);
		Arena = World->SpawnActor<AEvoArena>();
		Arena->Build(Radius, Lantern, *Tables);
		BellRoom = World->SpawnActor<AEvoModelActor>();
		BellRoom->Show(EvoScene::BuildBellRoom(Radius, BoaLook::Scene(Lantern), Fires), *Tables, 30.f);
	}
	if (BossLook) { OssricCustom = World->SpawnActor<AActor>(BossLook); }
	SpawnHero();
	Ossric = World->SpawnActor<AEvoFighterVisual>();
	Ossric->Show(EvoScene::BuildOssric(), *Tables, 9.f);
	Ossric->SetActorHiddenInGame(OssricCustom != nullptr);

	HeroAt = HeroWas = BoaLook::At(Sim.P.X, Sim.P.Y);
	BossAt = BossWas = BoaLook::At(Sim.B.X, Sim.B.Y);
	Banner(Tables->Hero.Title, Tables->Hero.Line, Magic);
	FString Asked;
	if (FParse::Value(FCommandLine::Get(), TEXT("BoaTester="), Asked)) { Playtester = FName(*Asked); }
	SetPlaytester(bAutoplay && Playtester.IsNone() ? FName(TEXT("Veteran")) : Playtester);
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		PC->SetInputMode(FInputModeGameOnly());
		PC->SetShowMouseCursor(false);
	}
}

void ABoaPawn::SpawnHero()
{
	if (Hero) { Hero->Destroy(); }
	if (HeroCustom) { HeroCustom->Destroy(); HeroCustom = nullptr; }
	const TSubclassOf<AActor>* Own = ClassLooks.Find(Tables->HeroRow);
	const TSubclassOf<AActor> Look = Own ? *Own : Tables->HeroRow == StartingClass ? HeroLook : TSubclassOf<AActor>();
	if (Look) { HeroCustom = GetWorld()->SpawnActor<AActor>(Look); }
	Magic = FLinearColor(FColor::FromHex(Tables->Hero.ArtColorHex));
	Hero = GetWorld()->SpawnActor<AEvoFighterVisual>();
	Hero->Show(Tables->HeroRow == FName(TEXT("Zenks")) ? EvoScene::BuildZenks() : EvoScene::BuildUnbroken(), *Tables, 4.5f);
	Hero->SetActorHiddenInGame(HeroCustom != nullptr);
}

void ABoaPawn::SwapClass()
{
	const TArray<FName> Classes = Tables->RowNames(TEXT("BoaClasses"));
	if (Classes.Num() < 2) { return; }
	Restart(Classes[(Classes.IndexOfByKey(Tables->HeroRow) + 1) % Classes.Num()], Build);
	Banner(Tables->Hero.Title, Tables->Hero.Line, Magic);
}
void ABoaPawn::SwapBuild()
{
	const TArray<FName> Builds = Tables->RowNames(TEXT("BoaBuilds"));
	if (Builds.Num() < 2) { return; }
	Restart(Tables->HeroRow, Builds[(Builds.IndexOfByKey(Build) + 1) % Builds.Num()]);
	Banner(Tables->Build.Title, Tables->Build.Line, Magic);
}
// A fresh fight. If a table is broken, everything stays as it was.
void ABoaPawn::Restart(FName ClassRow, FName BuildRow)
{
	const FName Was = Tables->HeroRow;
	if (!Tables->LoadFight(ClassRow, Difficulty, BuildRow))
	{
		for (const FString& Problem : Tables->Problems) { UE_LOG(LogTemp, Error, TEXT("Bell of Ash: %s"), *Problem); }
		bReady = Tables->LoadFight(Was, Difficulty, Build);
		return;
	}
	Build = BuildRow;
	Sim = Boa::FSim();
	Sim.C = Tables->Fight;
	Sim.Reset(static_cast<unsigned>(FMath::Rand()) + 1u);
	HeroAt = HeroWas = BoaLook::At(Sim.P.X, Sim.P.Y); BossAt = BossWas = BoaLook::At(Sim.B.X, Sim.B.Y);
	Spikes.Reset(); Cracks.Reset(); Rises.Reset(); Trail.Reset(); BossDeadFor = 0.f; Yaw = 0.f; bCameraPlaced = false;
	if (ClassRow != Was) { SpawnHero(); }
}

void ABoaPawn::SetPlaytester(FName Row)
{
	const bool bKnown = Tables->RowNames(TEXT("BoaTesters")).Contains(Row);
	if (!bKnown && !Row.IsNone()) { UE_LOG(LogTemp, Warning, TEXT("Bell of Ash: no playtester called %s"), *Row.ToString()); }
	Playtester = bKnown ? Row : FName();
	TesterTitle.Reset(); TesterHabit.Reset();
	Sim.ReleaseAll(); Sim.MoveX = Sim.MoveY = 0.0;
	if (!bKnown) { return; }
	const FBoaTestersRow Info = Tables->TesterInfo(Row);
	TesterTitle = Info.Title; TesterHabit = Info.Habit;
	Tester.Begin(Tables->Persona(Row), static_cast<unsigned>(FMath::Rand()));
}

void ABoaPawn::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bReady) { return; }
	const float Dt = FMath::Min(DeltaSeconds, 0.1f);
	Clock += Dt; MessageAge += Dt; BannerAge += Dt;
	ReadInput(Dt);
	if (bAutoplay) { Autoplay(); }

	Accumulator += Dt;
	while (Accumulator >= Boa::Step)
	{
		Accumulator -= static_cast<float>(Boa::Step);
		HeroWas = BoaLook::At(Sim.P.X, Sim.P.Y); BossWas = BoaLook::At(Sim.B.X, Sim.B.Y);
		if (!TesterTitle.IsEmpty()) { Tester.Play(Sim); Sim.Tick(); Tester.Watch(Sim); } else { Sim.Tick(); }
		HandleEvents();
	}
	// Draw between the last two steps, so motion is smooth on any display
	const float Between = Accumulator / static_cast<float>(Boa::Step);
	HeroAt = FMath::Lerp(HeroWas, BoaLook::At(Sim.P.X, Sim.P.Y), Between);
	BossAt = FMath::Lerp(BossWas, BoaLook::At(Sim.B.X, Sim.B.Y), Between);
	SetActorLocation(HeroAt);

	const float Moving = Sim.Stop > 0.0 ? 0.f : Dt;	// bodies freeze during a hit stop
	ShowHero(Moving);
	ShowBoss(Moving * (Sim.P.Breath > 0.0 ? static_cast<float>(Sim.C.T.BreathSlow) : 1.f));
	ShowTells();
	ShowMagic(Dt);
	ShowGround(Dt);
	if (Arena) { Arena->Breathe(*Fx, Tables->Look, Magic, Calm * Tables->Look.MoodShift, Clock); }
	if (bBuildArena)
	{
		EvoScene::FPart Outer, Core;
		for (size_t I = 0; I < Fires.size(); ++I) { EvoScene::FV3 F = Fires[I]; F.Z = 108.f; EvoScene::AddFlame(Outer, Core, F, 46.f, Clock, static_cast<float>(I) * 4.f); }
		Fx->Batch(BoaLook::Ember, 8.f) = Outer;
		Fx->Batch(FLinearColor(1.f, 0.65f, 0.25f), 14.f) = Core;
	}
	Fx->DrawMotes(HeroAt, Tables->Look, FMath::Lerp(BoaLook::Ember, BoaLook::Stillness, Calm), 5.f, Clock);
	Fx->StepSparks(Moving);
	Fx->Commit();
	UpdateCamera(Dt);
}

// ---------- Controls ----------
void ABoaPawn::ReadInput(float DeltaSeconds)
{
	const APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC || bAutoplay) { return; }
	if (PC->WasInputKeyJustPressed(EKeys::P))
	{
		// You, then each playtester in turn, then you again
		const TArray<FName> People = Tables->RowNames(TEXT("BoaTesters"));
		const int32 Next = People.IndexOfByKey(Playtester) + 1;
		SetPlaytester(People.IsValidIndex(Next) ? People[Next] : FName());
	}
	const auto Down = [PC](const FKey& Key) { return PC->IsInputKeyDown(Key); };
	const auto Pressed = [PC](const FKey& Key) { return PC->WasInputKeyJustPressed(Key); };

	float MouseX = 0.f, MouseY = 0.f;
	PC->GetInputMouseDelta(MouseX, MouseY);
	const auto Stick = [PC](const FKey& Key) { const float V = PC->GetInputAnalogKeyState(Key); return FMath::Abs(V) > 0.18f ? V : 0.f; };
	const float LookX = (Down(EKeys::Right) ? 1.f : 0.f) - (Down(EKeys::Left) ? 1.f : 0.f) + Stick(EKeys::Gamepad_RightX);
	const float LookY = (Down(EKeys::Up) ? 1.f : 0.f) - (Down(EKeys::Down) ? 1.f : 0.f) + Stick(EKeys::Gamepad_RightY);
	const float Mouse = FMath::DegreesToRadians(Tables->Tuning.CameraMouseSpeed), Turn = static_cast<float>(Sim.C.T.CameraPadSpeed) * DeltaSeconds;
	Yaw += MouseX * Mouse + LookX * Turn;
	Pitch = FMath::Clamp(Pitch - MouseY * Mouse * 0.75f - LookY * Turn * 0.375f, 0.06f, 1.1f);

	if (Pressed(EKeys::H)) { bShowHelp = !bShowHelp; }
	if (!TesterTitle.IsEmpty()) { return; }
	const float Ahead = (Down(EKeys::W) ? 1.f : 0.f) - (Down(EKeys::S) ? 1.f : 0.f) + Stick(EKeys::Gamepad_LeftY);
	const float Side = (Down(EKeys::D) ? 1.f : 0.f) - (Down(EKeys::A) ? 1.f : 0.f) + Stick(EKeys::Gamepad_LeftX);
	Sim.MoveX = FMath::Cos(Yaw) * Ahead - FMath::Sin(Yaw) * Side;
	Sim.MoveY = FMath::Sin(Yaw) * Ahead + FMath::Cos(Yaw) * Side;

	Sim.Guard(Down(EKeys::LeftShift) || Down(EKeys::RightShift) || Down(EKeys::Gamepad_LeftShoulder));
	Sim.Dodge(Down(EKeys::SpaceBar) || Down(EKeys::Gamepad_FaceButton_Right));
	if (Pressed(EKeys::LeftMouseButton) || Pressed(EKeys::J) || Pressed(EKeys::Gamepad_RightShoulder)) { Sim.Press(Boa::EAct::Light); }
	if (Pressed(EKeys::RightMouseButton) || Pressed(EKeys::K) || Pressed(EKeys::Gamepad_RightTrigger)) { Sim.Press(Boa::EAct::Heavy); }
	if (Pressed(EKeys::X) || Pressed(EKeys::Gamepad_FaceButton_Left)) { Sim.Press(Boa::EAct::Magic); }
	if (Pressed(EKeys::R) || Pressed(EKeys::Gamepad_LeftThumbstick)) { Sim.Press(Boa::EAct::Shot); }
	if (Pressed(EKeys::F) || Pressed(EKeys::Gamepad_FaceButton_Top)) { Sim.Press(Boa::EAct::Flask); }
	if (Pressed(EKeys::Q) || Pressed(EKeys::MiddleMouseButton) || Pressed(EKeys::Gamepad_RightThumbstick)) { Sim.ToggleLock(); }
	if ((Pressed(EKeys::E) || Pressed(EKeys::Gamepad_FaceButton_Bottom)) && Sim.Rest()) { bCameraPlaced = false; HandleEvents(); }
	if (Pressed(EKeys::B)) { Yaw += UE_PI; Sim.bLock = false; }
	if ((Pressed(EKeys::C) || Pressed(EKeys::Gamepad_DPad_Up)) && CanSwap()) { SwapClass(); }
	if ((Pressed(EKeys::V) || Pressed(EKeys::Gamepad_DPad_Down)) && CanSwap()) { SwapBuild(); }
}

// Checks a build: a playtester fights as the first class, then as the next. UnrealEditor <project> -game -BoaAutoplay
void ABoaPawn::Autoplay()
{
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC) { return; }
	if (Clock > 3.f + AutoShots * 5.f) { ++AutoShots; PC->ConsoleCommand(TEXT("Shot")); }
	if (Clock > 35.f && !bSwapped) { bSwapped = true; SwapClass(); }
	if (Clock > 70.f)
	{
		UE_LOG(LogTemp, Display, TEXT("BELL OF ASH AUTOPLAY OK. %s as %s. Health %.0f, Ossric %.0f, phase %d"), *TesterTitle, *Tables->Hero.Title, Sim.P.HP, Sim.B.HP, Sim.B.Phase);
		PC->ConsoleCommand(TEXT("quit"));
		bAutoplay = false;
	}
}

// ---------- What happened ----------
void ABoaPawn::Say(const TCHAR* TextRow) { MessageText = Tables->Say(TextRow); MessageAge = 0.f; }
void ABoaPawn::Banner(const FString& Main, const FString& Sub, const FLinearColor& Color) { BannerText = Main; BannerSub = Sub; BannerColor = Color; BannerAge = 0.f; }

void ABoaPawn::HandleEvents()
{
	using Boa::EEvent;
	const auto Sound = [this](EEvoSound Kind, float Volume, float Tone = 1.f) { EvoAudio::Play(this, Kind, Volume, Tone * FMath::FRandRange(0.95f, 1.05f)); };
	for (const Boa::FEvent& E : Sim.Events)
	{
		const FVector Where = BoaLook::At(E.X, E.Y), Way(FMath::Cos(E.Angle), FMath::Sin(E.Angle), 0.0);
		const TCHAR* Moment = nullptr;
		switch (E.Kind)
		{
		case EEvent::Hit:
			// Flash, sound, sparks along the swing, shake. The freeze and the recoil are part of the rules.
			Moment = E.bBig ? TEXT("HeavyHit") : TEXT("Hit");
			BossFlash = E.bBig ? 0.09f : 0.055f; bBossFlashHeavy = E.bBig;
			Sound(EEvoSound::Whack, E.bBig ? 1.f : 0.7f, E.bBig ? 0.8f : 1.15f);
			Fx->Burst(Where + FVector(0, 0, 125), Way, E.bBig ? 26 : 14, E.bBig ? 900.f : 620.f, 0.55f, E.bBig ? 7.f : 5.f, 0.5f, BoaLook::Bright, 8.f);
			Fx->Burst(Where + FVector(0, 0, 125), Way, E.bBig ? 10 : 4, 420.f, 0.9f, 9.f, 0.9f, Tables->Palette.Colors[EvoScene::S_Ash], 0.f);
			Shake = FMath::Max(Shake, E.bBig ? 10.f : 5.f); Kick = E.bBig ? 22.f : 10.f; Zoom = E.bBig ? 3.5f : 1.6f;
			break;
		case EEvent::Parry:
			Moment = TEXT("Parry"); Say(TEXT("Parried")); Sound(EEvoSound::Clang, 1.f);
			Fx->Burst(Where + FVector(0, 0, 125), FVector::ZeroVector, 30, 560.f, 1.2f, 5.f, 0.5f, BoaLook::Gold, 11.f);
			Shake = FMath::Max(Shake, 9.f); Flash = 0.35f; Kick = 12.f;
			break;
		case EEvent::Block: Moment = TEXT("Block"); Sound(EEvoSound::Clang, 0.5f, 0.8f); Fx->Burst(Where + Way * 36.0 + FVector(0, 0, 110), Way, 10, 320.f, 1.f, 4.f, 0.35f, BoaLook::Gold, 7.f); Shake = FMath::Max(Shake, 4.f); break;
		case EEvent::GuardBreak: Moment = TEXT("GuardBreak"); Say(TEXT("GuardBroken")); Sound(EEvoSound::Clang, 0.9f, 0.5f); HeroFlash = 0.15f; Shake = FMath::Max(Shake, 10.f); break;
		case EEvent::Hurt:
			Moment = TEXT("Hurt"); Sound(EEvoSound::Whack, 0.9f, 0.65f); HeroFlash = 0.15f; Shake = FMath::Max(Shake, E.bBig ? 12.f : 7.f); Kick = -18.f; Zoom = -3.f;
			Fx->Burst(Where + FVector(0, 0, 100), Way, 12, 480.f, 0.7f, 5.f, 0.5f, FLinearColor(0.45f, 0.02f, 0.03f), 2.f);
			break;
		case EEvent::Land: Sound(EEvoSound::Whack, 0.3f, 0.6f); Shake = FMath::Max(Shake, 4.f); Fx->Burst(Where, FVector(0, 0, 0.4), 7, 260.f, 0.9f, 6.f, 0.6f, BoaLook::Rock, 0.f); break;
		case EEvent::Roll: Moment = TEXT("Roll"); Fx->Burst(Where, -Way, 6, 180.f, 0.6f, 5.f, 0.5f, BoaLook::Rock, 0.f); break;
		case EEvent::Drink: Moment = TEXT("Drink"); break;
		case EEvent::Heal: Linger(Where + FVector(0, 0, 60), 45.f, 22, FLinearColor(0.27f, 0.77f, 1.f), 6.f); break;
		case EEvent::Breath:
			Moment = TEXT("Breath"); Say(TEXT("Held")); Sound(EEvoSound::Bell, 0.5f, 1.6f); Flash = 0.55f; Shake = FMath::Max(Shake, 6.f);
			Eruption(Where, 230.f, 22, 95.f, BoaLook::Stillness, 3.f, true);
			Linger(Where + FVector(0, 0, 70), 260.f, 50, BoaLook::Stillness, 6.f);
			break;
		case EEvent::Gale:
			// His edges blow away in his shape, then catch up with him
			Moment = TEXT("Gale"); Sound(EEvoSound::Whack, 0.45f, 2.3f); Sound(EEvoSound::Bell, 0.18f, 2.6f); Kick = 16.f; Zoom = -4.f; Flash = 0.12f;
			for (int32 I = 0; I < 70; ++I)
			{
				const float Tall = FMath::FRandRange(6.f, 178.f), Wide = Tall > 150.f ? 14.f : Tall > 75.f ? 27.f : 19.f;
				FRise Edge;
				Edge.At = Where + FVector(FMath::FRandRange(-Wide, Wide), FMath::FRandRange(-Wide, Wide), Tall);
				Edge.Life = FMath::FRandRange(0.35f, 0.75f); Edge.Age = 0.f; Edge.Size = FMath::FRandRange(1.4f, 3.6f);
				Edge.Velocity = Way * (FMath::FRandRange(330.f, 520.f) / Edge.Life) + FVector(0, 0, FMath::FRandRange(-12.f, 26.f));
				const bool bLit = I % 4 == 0;
				Edge.Color = bLit ? Magic : Tables->Palette.Colors[EvoScene::S_Ash]; Edge.Glow = bLit ? 6.f : 0.f;
				Rises.Add(Edge);
			}
			break;
		case EEvent::Backstab: Fx->Burst(Where + FVector(0, 0, 130), Way, 12, 640.f, 0.6f, 5.f, 0.45f, BoaLook::Ember, 9.f); break;
		case EEvent::Shot: Moment = TEXT("Shot"); Sound(EEvoSound::Whack, 0.5f, 1.9f); Kick = -4.f; Fx->Burst(Where + Way * 55.0 + FVector(0, 0, 118), Way, 8, 500.f, 0.35f, 4.f, 0.25f, BoaLook::Pale, 9.f); break;
		case EEvent::ShotGone: Fx->Burst(Where + FVector(0, 0, 118), FVector::ZeroVector, 9, 320.f, 1.f, 4.f, 0.4f, BoaLook::Pale, 8.f); break;
		case EEvent::Slam:
			Moment = TEXT("Slam"); Sound(EEvoSound::Whack, 1.f, 0.4f); Shake = FMath::Max(Shake, E.bBig ? 14.f : 8.f);
			if (E.bBig) { Eruption(Where, 130.f, 13, 80.f, BoaLook::Rock, 0.f, false); Linger(Where + FVector(0, 0, 20), 150.f, 26, BoaLook::Ember, 5.f); }
			Fx->Burst(Where, FVector(0, 0, 0.8), 18, 480.f, 0.9f, 13.f, 1.1f, BoaLook::Rock, 0.f);
			break;
		case EEvent::Toll: Moment = TEXT("Toll"); Sound(EEvoSound::Bell, E.bBig ? 1.f : 0.7f, 0.75f); Shake = FMath::Max(Shake, 9.f); break;
		case EEvent::PostureBreak: Moment = TEXT("PostureBreak"); Say(TEXT("PostureBroken")); Sound(EEvoSound::Clang, 1.f, 0.45f); Flash = 0.4f; Shake = FMath::Max(Shake, 12.f); Fx->Burst(Where + FVector(0, 0, 190), FVector::ZeroVector, 26, 600.f, 1.f, 8.f, 0.9f, BoaLook::Gold, 7.f); break;
		case EEvent::Riposte: Moment = TEXT("Riposte"); Say(TEXT("Riposte")); Fx->Burst(Where + FVector(0, 0, 140), Way, 26, 800.f, 0.8f, 6.f, 0.6f, BoaLook::Gold, 10.f); break;
		case EEvent::Hush: Say(TEXT("Hushed")); break;
		case EEvent::Phase: Moment = TEXT("Phase"); Banner(Tables->Say(Sim.B.Phase == 2 ? TEXT("Phase2") : TEXT("Phase3")), FString(), FLinearColor(1.f, 0.144f, 0.122f)); Sound(EEvoSound::Bell, 1.f, 0.6f); Shake = 10.f; break;
		case EEvent::Wake: Moment = TEXT("Wake"); Banner(Tables->Say(TEXT("Boss")), FString(), BoaLook::Ink); Sound(EEvoSound::Bell, 1.f, 0.7f); break;
		case EEvent::Died: Moment = TEXT("Died"); Banner(Tables->Say(TEXT("Dead")), FString(), FLinearColor(0.6f, 0.03f, 0.03f)); Sound(EEvoSound::Bell, 0.8f, 0.5f); break;
		case EEvent::Respawn: Moment = TEXT("Respawn"); Spikes.Reset(); Cracks.Reset(); Trail.Reset(); BossDeadFor = 0.f; bCameraPlaced = false; Yaw = 0.f; HeroWas = BoaLook::At(Sim.P.X, Sim.P.Y); BossWas = BoaLook::At(Sim.B.X, Sim.B.Y); break;
		case EEvent::Won:
		{
			Moment = TEXT("Won");
			const int32 Seconds = FMath::FloorToInt32(static_cast<float>(Sim.B.FightTime));
			Banner(Tables->Say(TEXT("Won")), FString::Printf(TEXT("%d:%02d     Hits taken %d     Parries %d     Flasks %d"), Seconds / 60, Seconds % 60, Sim.B.HitsTaken, Sim.B.Parries, Sim.B.FlasksUsed), BoaLook::Gold);
			Sound(EEvoSound::Bell, 1.f, 1.f); Sound(EEvoSound::Whack, 1.f, 0.5f); Flash = 0.8f; Shake = 16.f; Kick = 30.f;
			Fx->Burst(Where + FVector(0, 0, 170), FVector(0, 0, 0.3), 46, 760.f, 1.1f, 17.f, 1.9f, Tables->Palette.Colors[EvoScene::S_Ash], 0.f);
			Fx->Burst(Where + FVector(0, 0, 170), FVector(0, 0, 0.3), 60, 900.f, 1.2f, 7.f, 1.3f, BoaLook::Gold, 9.f);
			Linger(Where + FVector(0, 0, 90), 190.f, 70, BoaLook::Ember, 7.f);
			break;
		}
		case EEvent::NoFocus: Say(TEXT("NoFocus")); break;
		case EEvent::NoFlask: Say(TEXT("NoFlask")); break;
		default: break;
		}
		if (Moment) { OnCombatMoment(FName(Moment), Where); }
	}
	Sim.Events.clear();
}

// ---------- Bodies ----------
void ABoaPawn::ShowHero(float Dt)
{
	const Boa::FPlayer& P = Sim.P;
	const float T = static_cast<float>(P.T);
	const float RestYaw = Tables->Weapon.RestYaw, RestPitch = Tables->Weapon.RestPitch;
	float WantYaw = RestYaw, WantPitch = RestPitch, Thrust = 0.f, Lean = 0.f, Spin = 0.f, Rate = 14.f;
	const bool bSwing = P.State == Boa::EPlayer::Light || P.State == Boa::EPlayer::Heavy;
	switch (P.State)
	{
	case Boa::EPlayer::Light: case Boa::EPlayer::Heavy:
	{
		const FBoaMovesRow& M = Tables->Moves[P.State == Boa::EPlayer::Heavy ? 3 : P.Chain];
		const float Wind = static_cast<float>(M.WindUp), Active = static_cast<float>(M.Active);
		if (T < Wind) { const float K = BoaLook::InOut(T / Wind); WantYaw = FMath::Lerp(RestYaw, BoaLook::Deg(M.SweepStart), K); WantPitch = FMath::Lerp(RestPitch, BoaLook::Deg(M.LiftStart), K); Lean = 5.f * K; Thrust = -0.5f * M.Thrust * K; }
		else { const float K = BoaLook::Out((T - Wind) / Active); WantYaw = FMath::Lerp(BoaLook::Deg(M.SweepStart), BoaLook::Deg(M.SweepEnd), K); WantPitch = FMath::Lerp(BoaLook::Deg(M.LiftStart), BoaLook::Deg(M.LiftEnd), K); Lean = BoaLook::Deg(M.Lean) * K; Thrust = M.Thrust * K * (1.f - BoaLook::InOut((T - Wind - Active) / FMath::Max(0.01f, static_cast<float>(M.Recover)))); }
		Rate = 60.f;
		break;
	}
	case Boa::EPlayer::Block: WantYaw = -52.f; WantPitch = 42.f; Lean = -4.f; Rate = 30.f; break;
	case Boa::EPlayer::Roll: Spin = -360.f * FMath::Clamp(T / 0.42f, 0.f, 1.f); if (Spin <= -360.f) { Spin = 0.f; } break;
	case Boa::EPlayer::Cast:
	{
		if (IsGale()) { WantYaw = 109.f; WantPitch = 0.f; Lean = T < static_cast<float>(Sim.C.T.GaleDash) ? -34.f : -8.f; Rate = 40.f; break; }
		const bool bGone = T > static_cast<float>(P.bShot ? Sim.C.T.ShotAt : Sim.C.T.CastAt);
		WantYaw = P.bShot ? 5.f : 20.f; WantPitch = bGone ? (P.bShot ? 0.f : 12.f) : (P.bShot ? 30.f : 75.f); Lean = bGone ? -8.f : 5.f; Rate = 24.f;
		break;
	}
	case Boa::EPlayer::Heal: WantYaw = 70.f; WantPitch = -60.f; Lean = 9.f; break;
	case Boa::EPlayer::Hurt: Lean = 20.f; Rate = 30.f; break;
	case Boa::EPlayer::GuardBreak: WantYaw = 110.f; WantPitch = 20.f; Lean = 24.f; Rate = 30.f; break;
	case Boa::EPlayer::Dead: Lean = -86.f * BoaLook::Out(T / 0.9f); WantPitch = -70.f; Rate = 6.f; break;
	default: Lean = P.bSprint ? -14.f : P.bMoving ? -5.f : 0.f; break;
	}
	const float K = BoaLook::Near(Rate, Dt);
	HeroYaw = FMath::Lerp(HeroYaw, WantYaw, K); HeroPitch = FMath::Lerp(HeroPitch, WantPitch, K); HeroLean = P.State == Boa::EPlayer::Dead ? Lean : FMath::Lerp(HeroLean, Lean, K);
	const float Face = BoaLook::Deg(P.Face);
	const FVector Forward(FMath::Cos(P.Face), FMath::Sin(P.Face), 0.0);
	const bool bWind = Sim.C.Principle == Boa::EPrinciple::Wind;
	// The wind never lets go of the pirate's coat, even when he stands still
	Hero->Animate(HeroAt + Forward * Thrust, Face, HeroYaw, HeroPitch, HeroLean, Spin, Tables->Look.CloakTrail, Dt, 0.f, bWind ? 17.f + 9.f * FMath::Sin(Clock * 1.9f) + 5.f * FMath::Sin(Clock * 5.3f) : 0.f);
	if (bWind && Dt > 0.f && P.State != Boa::EPlayer::Dead && FMath::FRandRange(0.f, 1.f) < Dt * (IsGale() ? 90.f : 7.f + static_cast<float>(FVector2D(P.VX, P.VY).Size()) * 0.05f))
	{
		FRise Edge;
		Edge.At = HeroAt - Forward * 16.0 + FMath::VRand() * 18.0 + FVector(0, 0, FMath::FRandRange(20.f, 165.f));
		Edge.Velocity = Forward * -FMath::FRandRange(40.f, 130.f) + FVector(0, 0, FMath::FRandRange(-10.f, 24.f));
		Edge.Age = 0.f; Edge.Life = FMath::FRandRange(0.5f, 1.2f); Edge.Size = FMath::FRandRange(1.f, 2.4f);
		Edge.Color = Tables->Palette.Colors[EvoScene::S_Ash]; Edge.Glow = 0.f;
		Rises.Add(Edge);
	}
	HeroFlash = FMath::Max(0.f, HeroFlash - Dt);
	Hero->SetTint(BoaLook::Red, HeroFlash > 0.f ? 0.75f : 0.f);
	Hero->SetBlade(P.Riposte > 0.0 ? BoaLook::Gold : P.Breath > 0.0 || IsGale() ? Magic : Tables->Palette.Colors[EvoScene::S_Shard], P.Riposte > 0.0 || P.Breath > 0.0 || IsGale() ? 5.f : Tables->Palette.Glow[EvoScene::S_Shard]);
	Crumble(*Hero, HeroAt, static_cast<float>(P.HP / Sim.MaxHP()), HeroFlash, 34.f, 150.f, Dt);
	if (HeroCustom) { HeroCustom->SetActorLocationAndRotation(HeroAt, FRotator(0, Face, 0)); }

	// Slash trail
	for (int32 I = Trail.Num() - 1; I >= 0; --I) { Trail[I].Age += Dt; if (Trail[I].Age > Tables->Look.TrailTime) { Trail.RemoveAt(I); } }
	const Boa::FMove& M = Sim.Move();
	if (bSwing && T > M.WindUp - 0.03 && T < M.WindUp + M.Active + 0.05 && Dt > 0.f) { FTrail Point; Hero->GetBlade(Point.Base, Point.Tip); Point.Age = 0.f; Trail.Add(Point); }
	else if (!bSwing) { Trail.Reset(); }
	EvoScene::FPart& Part = Fx->Batch(P.Riposte > 0.0 ? BoaLook::Gold : M.bBig ? BoaLook::Bright : BoaLook::Pale, M.bBig ? 6.f : 4.f);
	for (int32 I = 1; I < Trail.Num(); ++I)
	{
		const float A = Trail[I - 1].Age / Tables->Look.TrailTime, B = Trail[I].Age / Tables->Look.TrailTime;
		Part.Ribbon(Trail[I - 1].Base + (Trail[I - 1].Tip - Trail[I - 1].Base) * A, Trail[I - 1].Tip, Trail[I].Base + (Trail[I].Tip - Trail[I].Base) * B, Trail[I].Tip);
	}
}

void ABoaPawn::ShowBoss(float Dt)
{
	const Boa::FBoss& B = Sim.B;
	const float T = static_cast<float>(B.T);
	float Swing = 69.f + 6.f * FMath::Sin(Clock * 2.f), Lift = -9.f, Reach = 190.f, Lean = 0.f, Twist = 0.f, Air = 0.f;
	bool bWarn = false;
	if (const Boa::FStrike* S = Sim.Strike())
	{
		const float Wind = static_cast<float>(Sim.StrikeWindUp()), Side = static_cast<float>(S->Side), W = FMath::Clamp(T / Wind, 0.f, 1.f), A = FMath::Clamp((T - Wind) / static_cast<float>(S->Active), 0.f, 1.f), Left = Wind - T;
		const bool bOn = Left <= 0.f;
		bWarn = !bOn && (Left < 0.22f || FMath::Sin(Clock * 30.f) > 0.4f);
		if (S->Pose == "Sweep") { Swing = (bOn ? FMath::Lerp(112.f, -112.f, BoaLook::Out(A)) : FMath::Lerp(63.f, 112.f, BoaLook::InOut(W))) * Side; Twist = (bOn ? FMath::Lerp(-29.f, 29.f, A) : -29.f * W) * -Side; Lean = bOn ? -11.f : 5.f * W; }
		else if (S->Pose == "Fall") { Swing = 9.f; Lift = bOn ? FMath::Lerp(86.f, -43.f, BoaLook::Out(A)) : FMath::Lerp(-9.f, 86.f, BoaLook::InOut(W * 1.4f)); Reach = bOn ? 170.f : 120.f; Lean = bOn ? -24.f : 11.f * W; }
		else if (S->Pose == "Leap") { if (Left < 0.45f && !bOn) { Air = FMath::Sin((0.45f - Left) / 0.45f * UE_PI); } Swing = 17.f; Lift = bOn ? -29.f : 72.f; Reach = 100.f; Lean = bOn ? -17.f : -11.f * Air; }
		else if (S->Pose == "Charge") { Swing = 143.f; Lean = bOn ? -24.f : 9.f * W; }
		else { Twist = bOn ? A * 360.f : -29.f * W; Swing = 86.f; Reach = 110.f; }
	}
	else if (B.State == Boa::EBoss::Toll || B.State == Boa::EBoss::Shift) { Lift = 69.f + 10.f * FMath::Sin(T * 9.f); Reach = 60.f; Swing = 34.f; Lean = 5.f; }
	else if (B.State == Boa::EBoss::Rest) { const float K = FMath::Sin(FMath::Min(1.f, T / FMath::Max(0.01f, static_cast<float>(B.Rest))) * UE_PI); Lean = -11.f * K; Lift = -9.f - 20.f * K; }
	else if (B.State == Boa::EBoss::Broken) { Lean = -23.f + FMath::Sin(Clock * 20.f); Lift = -50.f; }
	else if (B.State == Boa::EBoss::Reel) { Lean = 13.f + 2.f * FMath::Sin(Clock * 20.f); }
	if (B.Phase == 3) { Reach *= 0.82f; }

	BossYaw = FMath::Lerp(BossYaw, Swing, Sim.Strike() ? BoaLook::Near(60.f, Dt) : BoaLook::Near(6.f, Dt));
	BossPitch = FMath::Lerp(BossPitch, Lift, BoaLook::Near(26.f, Dt)); BossReach = FMath::Lerp(BossReach, Reach, BoaLook::Near(20.f, Dt)); BossLean = FMath::Lerp(BossLean, Lean, BoaLook::Near(18.f, Dt));
	FVector At = BossAt + FVector(0, 0, 170.f * Air);
	float ShownLean = BossLean + BossFlash * 60.f;
	if (!B.bAlive)
	{
		// He topples, then sinks. The burst when he dies is in HandleEvents.
		BossDeadFor += Dt;
		ShownLean = -32.f * FMath::Min(1.f, BossDeadFor / 1.2f);
		At.Z = -FMath::Max(0.f, BossDeadFor - 1.8f) * 240.f;
	}
	const float Face = BoaLook::Deg(B.Face) + Twist;
	const bool bShown = B.bAlive || BossDeadFor < 3.2f;
	Ossric->SetActorHiddenInGame(!bShown || OssricCustom != nullptr);
	Ossric->Animate(At, Face, BossYaw, BossPitch, ShownLean, 0.f, 26.f, Dt, BossReach);
	if (OssricCustom) { OssricCustom->SetActorLocationAndRotation(At, FRotator(0, Face, 0)); OssricCustom->SetActorHiddenInGame(!bShown); }
	BossFlash = FMath::Max(0.f, BossFlash - (Dt > 0.f ? Dt : 0.008f));
	if (BossFlash > 0.f) { Ossric->SetTint(bBossFlashHeavy ? BoaLook::Red : FLinearColor::White, 0.8f); }
	Crumble(*Ossric, At, B.bAlive ? static_cast<float>(B.HP / FMath::Max(1.0, B.MaxHP)) : 0.f, BossFlash, 90.f, 260.f, Dt);
	if (BossFlash <= 0.f) { Ossric->SetTint(BoaLook::Ember, bWarn ? 0.3f : B.bAlive && B.Phase == 3 ? 0.08f : 0.f); }
}

// Everything is made of ash. Wounds open the cracks, fire shows through, and flakes begin to fall.
void ABoaPawn::Crumble(AEvoFighterVisual& Who, const FVector& At, float Health, float Struck, float Wide, float Tall, float Dt)
{
	const EvoScene::FLook& L = Tables->Look;
	const float Wound = 1.f - FMath::Clamp(Health, 0.f, 1.f), Pulse = 1.f + 0.25f * Wound * FMath::Sin(Clock * (2.5f + 3.f * Wound));
	Who.SetHeat((L.CrackRest + (L.CrackHurt - L.CrackRest) * Wound * Wound) * Pulse + (Struck > 0.f ? L.CrackHurt : 0.f));
	if (Dt <= 0.f || FMath::FRandRange(0.f, 1.f) > L.AshFall * Wound * Dt) { return; }
	const float Angle = FMath::FRandRange(0.f, UE_TWO_PI);
	FRise Flake;
	Flake.At = At + FVector(FMath::Cos(Angle) * Wide, FMath::Sin(Angle) * Wide, Tall * FMath::FRandRange(0.3f, 1.f));
	Flake.Velocity = FVector(FMath::Cos(Angle) * 14.f, FMath::Sin(Angle) * 14.f, FMath::FRandRange(-55.f, -20.f));
	Flake.Age = 0.f; Flake.Life = FMath::FRandRange(0.9f, 1.8f); Flake.Size = FMath::FRandRange(1.2f, 3.f);
	const bool bLit = FMath::FRandRange(0.f, 1.f) < 0.3f;
	Flake.Color = bLit ? BoaLook::Ember : Tables->Palette.Colors[EvoScene::S_Ash]; Flake.Glow = bLit ? 6.f : 0.f;
	Rises.Add(Flake);
}

// ---------- Warnings on the floor: gold can be parried, red must be rolled ----------
void ABoaPawn::Ring(const FVector& At, float Radius, float Thickness, const FLinearColor& Color, float Glow)
{
	EvoScene::FV3 Center = BoaLook::Scene(At); Center.Z += 3.f;
	Fx->Batch(Color, Glow).Ring(Center, FMath::Max(0.f, Radius - Thickness), Radius, 0.f, UE_TWO_PI, 48);
}
void ABoaPawn::ShowTells()
{
	const Boa::FBoss& B = Sim.B;
	const float Scale = static_cast<float>(BoaLook::Scale);
	for (const Boa::FWave& W : Sim.Waves)
	{
		const FVector At = BoaLook::At(W.X, W.Y);
		if (W.Wait > 0.0) { Ring(At, 28.f + 8.f * FMath::Sin(Clock * 20.f), 10.f, BoaLook::Red, 3.f); continue; }
		const float R = static_cast<float>(W.R) * Scale;
		Ring(At, R + 18.f, 36.f, BoaLook::Wave, 1.4f); Ring(At + FVector(0, 0, 1), R + 4.f, 8.f, BoaLook::Bright, 5.f);
	}
	if (Sim.P.Riposte > 0.0 && B.bAlive) { Ring(BossAt, 116.f + 8.f * FMath::Sin(Clock * 14.f), 12.f, BoaLook::Gold, 4.f); }
	if (B.State == Boa::EBoss::Toll || B.State == Boa::EBoss::Shift) { Ring(BossAt, (54.f + FMath::Fmod(static_cast<float>(B.T), 0.9f) * 26.f) * Scale, 12.f, BoaLook::Red, 3.f); }
	const Boa::FStrike* S = Sim.Strike();
	if (!S || B.T >= Sim.StrikeWindUp()) { return; }
	const float K = FMath::Clamp(static_cast<float>(B.T / Sim.StrikeWindUp()), 0.f, 1.f), Face = static_cast<float>(B.Face);
	EvoScene::FPart& Edge = Fx->Batch(S->bParryable ? BoaLook::Gold : BoaLook::Red, 0.7f + 2.6f * K);
	EvoScene::FV3 At = BoaLook::Scene(BossAt); At.Z = 3.f;
	if (S->Shape == Boa::EShape::Arc)
	{
		const float R = static_cast<float>(S->Reach + Sim.C.T.BodyRadius) * Scale, Half = FMath::Min(UE_PI, static_cast<float>(S->Arc)), Slim = 6.f / R;
		Edge.Ring(At, R - 12.f, R, Face - Half, Face + Half, 32);
		Edge.Ring(At, FMath::Max(0.f, R * K - 5.f), R * K, Face - Half, Face + Half, 32);
		if (Half < 3.f) { Edge.Ring(At, 80.f, R, Face - Half - Slim, Face - Half + Slim, 1); Edge.Ring(At, 80.f, R, Face + Half - Slim, Face + Half + Slim, 1); }
	}
	else if (S->Shape == Boa::EShape::Dash)
	{
		const float L = static_cast<float>(S->Length) * Scale, W = static_cast<float>(S->Width) * Scale;
		EvoScene::FTurn Turn; Turn.Yaw = BoaLook::Deg(Face);
		const auto Bar = [&](float X0, float X1, float Y0, float Y1)
		{
			std::vector<EvoScene::FV3> Loop; const float Xs[] = { X0, X1, X1, X0 }, Ys[] = { Y0, Y0, Y1, Y1 };
			for (int32 I = 0; I < 4; ++I) { EvoScene::FV3 V; V.X = Xs[I]; V.Y = Ys[I]; Loop.push_back(EvoScene::Rotate(Turn, V) + At); }
			EvoScene::FV3 Up; Up.Z = 1.f; Edge.Face(Loop, Up);
		};
		Bar(0, L, -W, -W + 10.f); Bar(0, L, W - 10.f, W); Bar(L - 10.f, L, -W, W); Bar(L * K - 6.f, L * K, -W, W);
	}
	else
	{
		EvoScene::FV3 Target = BoaLook::Scene(BoaLook::At(B.TX, B.TY)); Target.Z = 3.f;
		const float R = static_cast<float>(S->Radius) * Scale;
		Edge.Ring(Target, R - 12.f, R, 0.f, UE_TWO_PI, 40); Edge.Ring(Target, FMath::Max(0.f, R * K - 7.f), R * K, 0.f, UE_TWO_PI, 40);
	}
}

// ---------- Magic: gather, erupt, crack the floor, shatter, linger ----------
void ABoaPawn::ShowMagic(float Dt)
{
	const Boa::FPlayer& P = Sim.P;
	const FLinearColor Color = P.bShot ? BoaLook::Pale : Magic;
	const float At = static_cast<float>(P.bShot ? Sim.C.T.ShotAt : Sim.C.T.CastAt);
	float Light = 0.f;
	if (IsGale())
	{
		EvoScene::AddAura(Fx->Batch(Magic, 6.f), 1, BoaLook::Scene(HeroAt), 16, Clock * 2.f);
		Light = 16.f;
	}
	else if (P.State == Boa::EPlayer::Cast && P.T < At)
	{
		// Slivers of light gather at the tip of the blade, faster and tighter as the cast nears
		const float K = static_cast<float>(P.T) / At;
		EvoScene::FV3 Base, Tip; Hero->GetBlade(Base, Tip);
		EvoScene::FPart& Part = Fx->Batch(Color, 8.f);
		for (int32 I = 0; I < 18; ++I)
		{
			const float A = I * 2.4f + Clock * 5.f, H = FMath::Sin(I * 1.7f), R = 75.f * (1.f - K) * (0.5f + 0.5f * FMath::Fmod(I * 0.37f, 1.f)) + 3.f;
			EvoScene::FV3 V; V.X = FMath::Cos(A) * R; V.Y = FMath::Sin(A) * R; V.Z = H * R;
			EvoScene::FV3 Size; Size.X = 1.5f; Size.Y = 1.5f; Size.Z = 3.f + 4.f * K;
			EvoScene::FTurn Turn; Turn.Yaw = A * 57.f; Turn.Pitch = H * 60.f;
			Part.Gem(Tip + V, Size, Turn);
		}
		Light = 14.f * K;
	}
	for (const Boa::FShot& S : Sim.Shots)
	{
		EvoScene::FTurn Turn; Turn.Yaw = BoaLook::Deg(FMath::Atan2(S.VY, S.VX)); Turn.Roll = Clock * 900.f;
		const FVector Place = BoaLook::At(S.X, S.Y, 118.0), Way = FVector(S.VX, S.VY, 0.0) * (BoaLook::Scale / Sim.C.T.ShotSpeed);
		for (int32 I = 0; I < 5; ++I)
		{
			EvoScene::FV3 Size; Size.X = 20.f - I * 3.f; Size.Y = Size.Z = 5.5f - I;
			Fx->Batch(BoaLook::Pale, 9.f - I * 1.5f).Gem(BoaLook::Scene(Place - Way * (I * 13.0)), Size, Turn);
		}
		Linger(Place, 4.f, 1, BoaLook::Pale, 5.f);
		Light = 8.f;
	}
	const bool bHeld = P.Breath > 0.0;
	Calm = FMath::Lerp(Calm, bHeld ? 1.f : 0.f, BoaLook::Near(7.f, Dt));
	if (bHeld) { EvoScene::AddAura(Fx->Batch(BoaLook::Stillness, 5.f), 0, BoaLook::Scene(HeroAt), 24, Clock); Light = 9.f; }
	MagicLight->SetRelativeLocation(FVector(0, 0, 60));
	MagicLight->SetLightColor(Color);
	MagicLight->SetIntensity(FMath::Lerp(MagicLight->Intensity, Light, BoaLook::Near(12.f, Dt)));
}

void ABoaPawn::Eruption(const FVector& At, float Radius, int32 Count, float Height, const FLinearColor& Color, float Glow, bool bRing)
{
	for (int32 I = 0; I < Count; ++I)
	{
		// Grows outward: each ring of spikes is taller than the last, with small ones leaning out at the sides
		const float A = I * 2.39996f, Share = bRing ? 0.45f + 0.55f * static_cast<float>(I) / Count : FMath::Sqrt(static_cast<float>(I) / Count);
		FSpike Spike;
		Spike.At = At + FVector(FMath::Cos(A), FMath::Sin(A), 0) * (Radius * Share);
		Spike.Yaw = FMath::RadiansToDegrees(A); Spike.Lean = 12.f + 26.f * Share + FMath::FRandRange(-6.f, 6.f);
		Spike.Height = Height * (bRing ? 0.4f + 0.75f * Share : 1.1f - 0.65f * Share) * FMath::FRandRange(0.8f, 1.15f); Spike.Width = Spike.Height * 0.17f;
		Spike.Age = -0.14f * Share; Spike.Life = 0.75f + 0.25f * Share; Spike.Color = Color; Spike.Glow = Glow; Spike.bShattered = false;
		Spikes.Add(Spike);
	}
	for (int32 I = 0; I < 9; ++I)
	{
		FCrack Crack;
		Crack.At = At; Crack.Yaw = I * 40.f + FMath::FRandRange(-14.f, 14.f); Crack.Length = Radius * FMath::FRandRange(0.8f, 1.35f); Crack.Age = 0.f; Crack.Life = 2.4f;
		Crack.Color = Glow > 0.f ? Color : BoaLook::Ember; Crack.Glow = Glow > 0.f ? 3.f : 2.2f;
		Cracks.Add(Crack);
	}
}
void ABoaPawn::Linger(const FVector& At, float Radius, int32 Count, const FLinearColor& Color, float Glow)
{
	for (int32 I = 0; I < Count; ++I)
	{
		FRise Mote;
		Mote.At = At + FMath::VRand() * (Radius * FMath::FRandRange(0.2f, 1.f)); Mote.At.Z = FMath::Max(Mote.At.Z, 6.0);
		Mote.Velocity = FMath::VRand() * 18.0 + FVector(0, 0, FMath::FRandRange(12.f, 55.f));
		Mote.Age = 0.f; Mote.Life = FMath::FRandRange(0.8f, 1.9f); Mote.Size = FMath::FRandRange(1.f, 2.4f); Mote.Color = Color; Mote.Glow = Glow;
		Rises.Add(Mote);
	}
}
void ABoaPawn::ShowGround(float Dt)
{
	for (int32 I = Cracks.Num() - 1; I >= 0; --I)
	{
		FCrack& C = Cracks[I];
		C.Age += Dt;
		if (C.Age > C.Life) { Cracks.RemoveAt(I); continue; }
		const float Grown = BoaLook::Out(C.Age / 0.18f), Wide = 5.f * FMath::Min(1.f, (C.Life - C.Age) / 1.4f);
		EvoScene::FV3 From = BoaLook::Scene(C.At); From.Z = 2.f;
		float Heading = C.Yaw;
		EvoScene::FV3 Up; Up.Z = 1.f;
		for (int32 J = 0; J < 4; ++J)
		{
			// Each crack zigzags outward and narrows to a point
			Heading = C.Yaw + (J % 2 ? 19.f : -17.f);
			EvoScene::FTurn Turn; Turn.Yaw = Heading;
			EvoScene::FV3 Along; Along.X = C.Length * Grown * 0.25f;
			EvoScene::FV3 Across; Across.Y = 1.f;
			const EvoScene::FV3 To = From + EvoScene::Rotate(Turn, Along), Side = EvoScene::Rotate(Turn, Across);
			const float W0 = Wide * (1.f - J * 0.25f), W1 = Wide * (0.75f - J * 0.25f);
			Fx->Batch(C.Color, C.Glow).Face({ From + Side * W0, To + Side * W1, To - Side * W1, From - Side * W0 }, Up);
			From = To;
		}
	}
	for (int32 I = Spikes.Num() - 1; I >= 0; --I)
	{
		FSpike& S = Spikes[I];
		S.Age += Dt;
		if (S.Age < 0.f) { continue; }
		if (S.Age > S.Life) { Spikes.RemoveAt(I); continue; }
		const float Melt = FMath::Clamp((S.Age - S.Life * 0.55f) / (S.Life * 0.45f), 0.f, 1.f), Tall = S.Height * BoaLook::Out(S.Age / 0.12f) * (1.f - Melt);
		if (Melt > 0.f && !S.bShattered)
		{
			// The top breaks off first
			S.bShattered = true;
			Fx->Burst(S.At + FVector(0, 0, S.Height * 0.8f), FVector::ZeroVector, 3, 110.f, 1.f, S.Width * 0.8f, 0.9f, S.Color, S.Glow);
		}
		EvoScene::FPlace Place; Place.At = BoaLook::Scene(S.At); Place.Turn.Yaw = S.Yaw; Place.Turn.Pitch = -S.Lean;
		const float Top = S.Width * 0.75f * Melt;
		Fx->Batch(S.Color, S.Glow).Prism(Place, 5, S.Width, S.Width, Top, Top, FMath::Max(1.f, Tall));
	}
	for (int32 I = Rises.Num() - 1; I >= 0; --I)
	{
		FRise& R = Rises[I];
		R.Age += Dt;
		if (R.Age > R.Life) { Rises.RemoveAt(I); continue; }
		R.At += R.Velocity * Dt;
		const float Half = R.Size * FMath::Sin(R.Age / R.Life * UE_PI);
		EvoScene::FV3 Size; Size.X = Size.Y = Half; Size.Z = Half * 1.6f;
		EvoScene::FTurn Turn; Turn.Yaw = R.Age * 120.f;
		Fx->Batch(R.Color, R.Glow).Gem(BoaLook::Scene(R.At), Size, Turn);
	}
}

// ---------- Camera, as in 17.3 ----------
void ABoaPawn::UpdateCamera(float Dt)
{
	const Boa::FPlayer& P = Sim.P;
	if (Sim.bLock)
	{
		Yaw = BoaLook::TurnTo(Yaw, FMath::Atan2(BossAt.Y - HeroAt.Y, BossAt.X - HeroAt.X), 5.f * Dt);
		Pitch = FMath::Lerp(Pitch, 0.42f, BoaLook::Near(2.4f, Dt));
	}
	// Pull in when a wall is behind the camera, and rise to look over the hero
	const float Full = static_cast<float>(Sim.C.T.CameraDistance), Flat = FMath::Cos(Pitch);
	const FVector Back(-FMath::Cos(Yaw), -FMath::Sin(Yaw), 0.0);
	float Room = 0.8f;
	for (float K = 0.8f; K <= Full; K += 0.2f)
	{
		const FVector At = HeroAt + Back * (K * Flat * 100.f);
		const bool bOpen = FVector2D(At.X, At.Y).Size() < Boa::Room.R * BoaLook::Scale - 12.0 || (At.X < 0.0 && At.X > -1290.0 && FMath::Abs(static_cast<float>(At.Y)) < 148.f);
		if (bBuildArena && !bOpen) { break; }
		Room = K;
	}
	CameraDistance = FMath::Lerp(CameraDistance, Room, BoaLook::Near(Room < CameraDistance ? 40.f : 3.7f, Dt));
	FVector WantLook = HeroAt + FVector(0, 0, 140);
	if (Sim.bLock) { WantLook = FMath::Lerp(WantLook, BossAt + FVector(0, 0, 230), 0.35); }
	if (!bCameraPlaced) { bCameraPlaced = true; CameraFocus = HeroAt; CameraLook = WantLook; }
	CameraFocus = FMath::Lerp(CameraFocus, HeroAt, BoaLook::Near(11.f, Dt));
	CameraLook = FMath::Lerp(CameraLook, WantLook, BoaLook::Near(9.f, Dt));
	const float Rise = 1.5f + FMath::Max(FMath::Sin(Pitch) * Full, FMath::Sin(Pitch) * CameraDistance + (Full - CameraDistance) * 0.75f);
	FVector Eye = CameraFocus + Back * (CameraDistance * Flat * 100.f) + FVector(0, 0, Rise * 100.f);
	FVector Toward = CameraLook - Eye;
	const double Length = FMath::Max(1.0, Toward.Size());
	Toward = Toward / Length;
	Eye += Toward * Kick + FMath::VRand() * (Shake * 0.55f);
	Shake *= FMath::Exp(-7.7f * Dt); Kick *= FMath::Exp(-16.f * Dt); Zoom *= FMath::Exp(-10.f * Dt);
	const FRotator Look(FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(static_cast<float>(Toward.Z), -1.f, 1.f))), FMath::RadiansToDegrees(FMath::Atan2(Toward.Y, Toward.X)), 0);
	Camera->SetWorldLocationAndRotation(Eye, Look);

	// The browser measures the view top to bottom, Unreal side to side
	const float Want = 55.f + (IsGale() ? 9.f : P.State == Boa::EPlayer::Roll ? 6.f : P.bSprint ? 4.f : 0.f) + (Sim.B.bActive && Sim.B.bAlive ? 4.f : 0.f) - (HeroFlash > 0.f ? 2.5f : 0.f) - Zoom;
	FieldOfView = FMath::Lerp(FieldOfView, Want, BoaLook::Near(6.f, Dt));
	Camera->SetFieldOfView(FMath::RadiansToDegrees(2.f * FMath::Atan2(FMath::Sin(FMath::DegreesToRadians(FieldOfView * 0.5f)) * 1.7778f, FMath::Cos(FMath::DegreesToRadians(FieldOfView * 0.5f)))));

	const EvoScene::FLook& L = Tables->Look;
	const float Health = static_cast<float>(P.HP / Sim.MaxHP());
	Dread = FMath::Lerp(Dread, L.LowHealthShare > 0.f ? FMath::Clamp(1.f - Health / L.LowHealthShare, 0.f, 1.f) : 0.f, BoaLook::Near(4.f, Dt));
	Flash = FMath::Max(0.f, Flash - Dt * 3.5f);
	FPostProcessSettings& Post = Camera->PostProcessSettings;
	Post.BloomIntensity = L.Bloom + Flash * 2.5f;
	Post.VignetteIntensity = L.Vignette + Dread * 0.6f + Calm * 0.35f;
	Post.FilmGrainIntensity = L.Grain + Dread * 0.2f;
	Post.SceneFringeIntensity = L.Fringe + Dread * 1.5f + Flash * 3.f;
	const float Color = L.Saturation * (1.f - 0.75f * Dread) * (1.f - 0.5f * Calm);
	Post.ColorSaturation = FVector4(Color, Color, Color, 1.0);
	Post.ColorContrast = FVector4(L.Contrast, L.Contrast, L.Contrast, 1.0);
}

// ---------- For Blueprints ----------
FName ABoaPawn::GetHeroState() const
{
	const TCHAR* Names[] = { TEXT("Idle"), TEXT("Block"), TEXT("Roll"), TEXT("Light"), TEXT("Heavy"), TEXT("Cast"), TEXT("Heal"), TEXT("Hurt"), TEXT("GuardBreak"), TEXT("Dead") };
	return FName(Names[static_cast<int32>(Sim.P.State)]);
}
FName ABoaPawn::GetBossState() const
{
	const TCHAR* Names[] = { TEXT("Idle"), TEXT("Strike"), TEXT("Rest"), TEXT("Reel"), TEXT("Broken"), TEXT("Shift"), TEXT("Toll"), TEXT("Dead") };
	return FName(Names[static_cast<int32>(Sim.B.State)]);
}
FName ABoaPawn::GetBossStrike() const { const Boa::FStrike* S = Sim.Strike(); return S ? FName(UTF8_TO_TCHAR(S->Name.c_str())) : FName(); }
float ABoaPawn::GetHeroStateTime() const { return static_cast<float>(Sim.P.T); }
float ABoaPawn::GetBossStateTime() const { return static_cast<float>(Sim.B.T); }

// ---------- HUD ----------
void ABoaHUD::DrawHUD()
{
	AHUD::DrawHUD();
	const ABoaPawn* Pawn = Cast<ABoaPawn>(GetOwningPawn());
	if (!Pawn || !Canvas || !Pawn->Tables) { return; }
	U = Canvas->ClipY / 1080.f;
	const float Wide = Canvas->ClipX / U;
	const FLinearColor Gold(0.87f, 0.392f, 0.03f), Dim(0.42f, 0.4f, 0.4f), Navy(0.005f, 0.009f, 0.03f, 0.82f), Blood(0.42f, 0.02f, 0.02f), Pale(0.55f, 0.4f, 0.25f);
	if (!Pawn->bReady)
	{
		float Y = 200.f;
		Text(TEXT("The tables could not be loaded, so the fight cannot start."), 60, 150, 32, BoaLook::Ink);
		for (const FString& Problem : Pawn->Tables->Problems) { Text(Problem, 60, Y, 26, FLinearColor(1.f, 0.2f, 0.15f)); Y += 32.f; if (Y > 900.f) { break; } }
		return;
	}
	const Boa::FSim& Sim = Pawn->Sim;
	const Boa::FPlayer& P = Sim.P;
	const auto Share = [](double A, double B) { return B > 0.0 ? static_cast<float>(A / B) : 0.f; };
	const float HealthWide = static_cast<float>(Sim.MaxHP()) * 3.6f, StaminaWide = static_cast<float>(Sim.MaxStamina()) * 3.6f;
	Bar(60, 50, HealthWide, 18, Share(P.HPShown, Sim.MaxHP()), Pale);
	DrawRect(Blood, 60 * U, 50 * U, HealthWide * Share(P.HP, Sim.MaxHP()) * U, 18 * U);
	Bar(60, 78, StaminaWide, 14, Share(P.Stamina, Sim.MaxStamina()), FLinearColor(0.05f, 0.33f, 0.1f));
	Bar(60, 102, static_cast<float>(Sim.MaxFocus()) * 3.3f, 14, Share(P.Focus, Sim.MaxFocus()), FLinearColor(0.03f, 0.12f, 0.55f));
	Text(FString::Printf(TEXT("%s     Flasks %d     Vig %.0f  End %.0f  Str %.0f  Int %.0f"), *Pawn->Tables->Hero.Title, P.Flasks, Sim.C.Vigor, Sim.C.Endurance, Sim.C.Strength, Sim.C.Intelligence), 60, 126, 24, BoaLook::Ink);

	const Boa::FBoss& B = Sim.B;
	if (B.bActive && B.bAlive)
	{
		const float X = Wide * 0.5f - 420.f;
		Text(Pawn->Tables->Say(TEXT("Boss")), X, 924, 28, BoaLook::Ink);
		Bar(X, 962, 840, 16, Share(B.HPShown, B.MaxHP), Pale);
		DrawRect(Blood, X * U, 962 * U, 840 * Share(B.HP, B.MaxHP) * U, 16 * U);
		Bar(X, 986, 840, 6, B.State == Boa::EBoss::Broken ? 1.f : static_cast<float>(B.Posture) / 100.f, Gold);
	}
	if (Sim.bLock)
	{
		const FVector Screen = Project(BoaLook::At(B.X, B.Y, 190.0));
		if (Screen.Z > 0.0) { DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.9f), static_cast<float>(Screen.X) - 4.f * U, static_cast<float>(Screen.Y) - 4.f * U, 8 * U, 8 * U); }
	}
	if (Sim.NearLantern()) { Text(Pawn->Tables->Say(B.bAlive ? TEXT("Rest") : TEXT("Again")), Wide * 0.5f, 800, 28, Gold, true); if (Pawn->CanSwap()) { Text(Pawn->Tables->Say(TEXT("Swap")), Wide * 0.5f, 834, 28, Gold, true); } }
	if (!Pawn->TesterTitle.IsEmpty())
	{
		Text(FString::Printf(TEXT("%s: %s     Deaths %d"), *Pawn->Tables->Say(TEXT("Watching")), *Pawn->TesterTitle, Pawn->Tester.Deaths), 60, 164, 24, Gold);
		Text(Pawn->TesterHabit, 60, 194, 22, BoaLook::Ink);
	}
	if (Pawn->MessageAge < 2.8f) { FLinearColor Color = BoaLook::Ink; Color.A = FMath::Clamp((2.8f - Pawn->MessageAge) * 2.f, 0.f, 1.f); Text(Pawn->MessageText, Wide * 0.5f, 870, 30, Color, true); }
	if (Pawn->BannerAge < 4.f)
	{
		const float Fade = FMath::Clamp(FMath::Min(Pawn->BannerAge * 4.f, (4.f - Pawn->BannerAge) * 1.5f), 0.f, 1.f);
		DrawRect(FLinearColor(0, 0, 0, 0.55f * Fade), 0, 300 * U, Canvas->ClipX, 150 * U);
		FLinearColor Main = Pawn->BannerColor, Sub = BoaLook::Ink; Main.A = Sub.A = Fade;
		Text(Pawn->BannerText, Wide * 0.5f, 316, 72, Main, true); Text(Pawn->BannerSub, Wide * 0.5f, 402, 28, Sub, true);
	}
	if (!Pawn->bShowHelp) { Text(TEXT("H  Keys"), Wide - 160.f, 50, 22, Dim); return; }
	const FString Magic = FString::Printf(TEXT("X  %s        R  Shoot"), *Pawn->Tables->Hero.Art);
	const TCHAR* Lines[] = {
		TEXT("WASD  Move        Mouse  Camera"), TEXT("Left click  Attack (three-hit chain)"), TEXT("Right click  Strong attack"), TEXT("Shift  Guard. Just in time: parry"),
		TEXT("Space  Dodge. Hold: sprint"), TEXT("Q / middle click  Lock on"), *Magic, TEXT("F  Flask        E  Rest at the lantern"), TEXT("C, V  Change class, build at the lantern"), TEXT("P  Watch a playtester"), TEXT(""),
		TEXT("Gold edge: parry it"), TEXT("Red edge: roll through it"), TEXT("H  Hide this") };
	const float Left = Wide - 480.f;
	DrawRect(Navy, Left * U, 40 * U, 430 * U, (UE_ARRAY_COUNT(Lines) * 29 + 24) * U);
	float Y = 52.f;
	for (const TCHAR* Line : Lines) { Text(Line, Left + 20.f, Y, 22, BoaLook::Ink); Y += 29.f; }
}

ABoaGameMode::ABoaGameMode()
{
	DefaultPawnClass = ABoaPawn::StaticClass();
	HUDClass = ABoaHUD::StaticClass();
}
