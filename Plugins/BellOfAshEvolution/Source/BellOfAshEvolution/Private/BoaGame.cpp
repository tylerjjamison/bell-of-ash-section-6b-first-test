#include "BoaGame.h"
#include <algorithm>
#include "BoaTables.h"
#include "Camera/CameraComponent.h"
#include "CanvasItem.h"
#include "Components/PointLightComponent.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "EvoVisuals.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"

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
	LampLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("LampLight"));
	LampLight->SetupAttachment(RootComponent);
	LampLight->IntensityUnits = ELightUnits::Candelas;
	LampLight->Intensity = 0.f; LampLight->AttenuationRadius = 1100.f; LampLight->CastShadows = false;
	Post.bOverride_ColorGain = true;
	bUseControllerRotationYaw = false;
}

void ABoaPawn::BeginPlay()
{
	Super::BeginPlay();
	Tables = NewObject<UBoaTables>(this);
	bAutoplay = FParse::Param(FCommandLine::Get(), TEXT("BoaAutoplay"));
	bRoad = bJourney && bBuildArena && !bAutoplay;	// the check fights two bosses first, then walks the road
	bReady = Tables->LoadFight(StartingClass, Difficulty, bRoad ? FName(TEXT("Fresh")) : Build, bRoad ? FName(TEXT("Jailer")) : StartingBoss, bRoad);
	for (const FString& Problem : Tables->Problems) { UE_LOG(LogTemp, Error, TEXT("Bell of Ash: %s"), *Problem); }
	if (!bReady) { return; }
	Sim.C = Tables->Fight;
	if (bRoad) { SetOut(); }
	Sim.Reset(static_cast<unsigned>(FMath::Rand()) + 1u);
	if (!bRoad) { Sim.Points = FMath::Clamp(StartingEvolutions, 0, 3); }

	UWorld* World = GetWorld();
	const FVector Lantern = BoaLook::At(Sim.C.T.StartX - 45.0, Boa::Room.Y - 62.0);
	for (const double Angle : Boa::Braziers)
	{
		const double R = Boa::Room.R - Boa::BrazierInset;
		Fires.push_back(BoaLook::Scene(BoaLook::At(Boa::Room.X + FMath::Cos(Angle) * R, Boa::Room.Y + FMath::Sin(Angle) * R)));
	}
	Fx = World->SpawnActor<AEvoFx>();
	if (bBuildArena)
	{
		const float Radius = static_cast<float>(Boa::Room.R * BoaLook::Scale);
		SpawnArena();
		BellRoom = World->SpawnActor<AEvoModelActor>();
		BellRoom->Show(EvoScene::BuildBellRoom(Radius, BoaLook::Scene(Lantern), Fires), *Tables, 30.f);
	}
	SpawnHero();
	SpawnBoss();
	SpawnRoad();

	HeroAt = HeroWas = BoaLook::At(Sim.P.X, Sim.P.Y);
	BossAt = BossWas = BoaLook::At(Sim.B.X, Sim.B.Y);
	Banner(Tables->Hero.Title, bRoad ? Tables->Hero.Stake : Tables->Hero.Line, Magic);
	if (bRoad && !Sim.J.bBell) { Say(TEXT("Objective")); }
	FString Asked;
	if (FParse::Value(FCommandLine::Get(), TEXT("BoaTester="), Asked)) { Playtester = FName(*Asked); }
	SetPlaytester(bAutoplay && Playtester.IsNone() ? FName(TEXT("Veteran")) : Playtester);
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		PC->SetInputMode(FInputModeGameOnly());
		PC->SetShowMouseCursor(false);
		PC->ActivateTouchInterface(nullptr);	// Unreal's own thumbsticks would cover the game's
	}
#if PLATFORM_IOS || PLATFORM_ANDROID
	bTouch = true;
#endif
}

void ABoaPawn::SpawnHero()
{
	if (Hero) { Hero->Destroy(); }
	if (HeroCustom) { HeroCustom->Destroy(); HeroCustom = nullptr; }
	const TSubclassOf<AActor>* Own = ClassLooks.Find(Tables->HeroRow);
	const TSubclassOf<AActor> Look = Own ? *Own : Tables->HeroRow == StartingClass ? HeroLook : TSubclassOf<AActor>();
	if (Look) { HeroCustom = GetWorld()->SpawnActor<AActor>(Look); }
	RefreshMagic();
	Hero = GetWorld()->SpawnActor<AEvoFighterVisual>();
	Hero->Show(EvoScene::BuildHero(TCHAR_TO_UTF8(*Tables->HeroRow.ToString())), *Tables, 4.5f);
	Hero->Gait = Tables->Gait;
	Hero->SetActorHiddenInGame(HeroCustom != nullptr);
}

// The same room for every boss, dressed and lit as their own place
void ABoaPawn::SpawnArena()
{
	if (!bBuildArena) { return; }
	if (Arena) { Arena->Destroy(); }
	const FBoaPlacesRow& Place = Tables->Place;
	const auto Hex = [](const FString& Text) { return FLinearColor(FColor::FromHex(Text)); };
	Arena = GetWorld()->SpawnActor<AEvoArena>();
	Arena->Build(static_cast<float>(Boa::Room.R * BoaLook::Scale), BoaLook::At(Sim.C.T.StartX - 45.0, Boa::Room.Y - 62.0), *Tables, EvoScene::FindDress(TCHAR_TO_UTF8(*Place.Dress)), bRoad);
	Arena->Tone(Hex(Place.GlassHex), Hex(Place.GlassDeepHex), Hex(Place.FogHex), Hex(Place.SunHex), Hex(Place.SkyHex), Hex(Place.StoneHex));
}

void ABoaPawn::SpawnBoss()
{
	if (Foe) { Foe->Destroy(); }
	if (FoeCustom) { FoeCustom->Destroy(); FoeCustom = nullptr; }
	const TSubclassOf<AActor>* Own = BossLooks.Find(Tables->BossRow);
	const bool bOssric = Tables->Fight.Foe == Boa::EFoe::Ossric;
	const TSubclassOf<AActor> Look = Own ? *Own : bOssric ? BossLook : TSubclassOf<AActor>();
	if (Look) { FoeCustom = GetWorld()->SpawnActor<AActor>(Look); }
	Foe = GetWorld()->SpawnActor<AEvoFighterVisual>();
	Foe->Show(EvoScene::BuildBoss(TCHAR_TO_UTF8(*Tables->BossRow.ToString())), *Tables, Tables->Fight.Foe == Boa::EFoe::Vesna ? 4.5f : 9.f);	// the giants need less detail
	Foe->SetActorHiddenInGame(FoeCustom != nullptr);
}

void ABoaPawn::SwapBoss()
{
	const TArray<FName> Bosses = Tables->RowNames(TEXT("BoaBosses"));
	if (Bosses.Num() < 2) { return; }
	Restart(Tables->HeroRow, Build, Bosses[(Bosses.IndexOfByKey(Tables->BossRow) + 1) % Bosses.Num()]);
	Banner(Tables->Boss.Title, Tables->Boss.Line, Tables->BossColor);
}
void ABoaPawn::SwapClass()
{
	const TArray<FName> Classes = Tables->RowNames(TEXT("BoaClasses"));
	if (Classes.Num() < 2) { return; }
	Restart(Classes[(Classes.IndexOfByKey(Tables->HeroRow) + 1) % Classes.Num()], Build, Tables->BossRow);
	Banner(Tables->Hero.Title, Tables->Hero.Line, Magic);
}
void ABoaPawn::SwapBuild()
{
	const TArray<FName> Builds = Tables->RowNames(TEXT("BoaBuilds"));
	if (Builds.Num() < 2) { return; }
	Restart(Tables->HeroRow, Builds[(Builds.IndexOfByKey(Build) + 1) % Builds.Num()], Tables->BossRow);
	Banner(Tables->Build.Title, Tables->Build.Line, Magic);
}
// A fresh fight. If a table is broken, everything stays as it was.
void ABoaPawn::Restart(FName ClassRow, FName BuildRow, FName BossRow)
{
	const FName Was = Tables->HeroRow, BossWasRow = Tables->BossRow;
	if (!Tables->LoadFight(ClassRow, Difficulty, bRoad ? FName(TEXT("Fresh")) : BuildRow, BossRow, bRoad))
	{
		for (const FString& Problem : Tables->Problems) { UE_LOG(LogTemp, Error, TEXT("Bell of Ash: %s"), *Problem); }
		bRoad = Sim.C.Map.bOn; bRebuild = false;
		bReady = Tables->LoadFight(Was, Difficulty, bRoad ? FName(TEXT("Fresh")) : Build, BossWasRow, bRoad);
		return;
	}
	// A new build or boss keeps your evolutions. A new class starts its own path.
	const bool bSame = ClassRow == Was && !bRoad && !Sim.C.Map.bOn;
	const std::vector<Boa::FEvolution> Path = Sim.C.Path;
	const Boa::EArt Chosen = Sim.Chosen;
	const Boa::EPrinciple Free = Sim.Free;
	const int32 Signed = Sim.Signed;
	const int32 Points = bSame ? Sim.Points : FMath::Clamp(StartingEvolutions, 0, 3);
	const bool bGift = bSame && Sim.bBossGift;
	const int32 Found = bSame ? Sim.FlasksFound : 0, Brew = bSame ? Sim.Brew : 0;
	const Boa::EPrinciple GiftOf = Sim.GiftOf;
	if (!bRoad) { Build = BuildRow; }
	Sim = Boa::FSim();
	Sim.C = Tables->Fight;
	if (bSame) { Sim.C.Path = Path; Sim.Chosen = Chosen; Sim.Free = Free; Sim.Signed = Signed; }
	Sim.Points = Points; Sim.bBossGift = bGift; Sim.GiftOf = GiftOf; Sim.FlasksFound = Found; Sim.Brew = Brew;
	if (bRoad) { SetOut(); }
	Sim.Reset(static_cast<unsigned>(FMath::Rand()) + 1u);
	HeroAt = HeroWas = BoaLook::At(Sim.P.X, Sim.P.Y); BossAt = BossWas = BoaLook::At(Sim.B.X, Sim.B.Y);
	Rises.Reset(); ClearEffects(); BossDeadFor = 0.f; Yaw = 0.f; Pitch = 0.2f; bCameraPlaced = false;
	if (ClassRow != Was) { SpawnHero(); }
	if (BossRow != BossWasRow || bRebuild) { SpawnArena(); SpawnBoss(); }
	if (bRebuild) { SpawnRoad(); }
	bRebuild = false; LandPose.Reach = Sim.J.bBell ? 325.f : 0.f;
	RefreshMagic();
}
// The journey this fighter has saved, or the first step of a new one
void ABoaPawn::SetOut()
{
	Sim.Points = 0; Sim.FlasksFound = Sim.Brew = 0; Sim.Dropped = 0;
	LoadJourney();
	for (int32 I = 0; I < 3; ++I) { Sim.Owed(); }
	DeedsSeen = Sim.J.Deeds; bEndSeen = Sim.J.bEnd; StoryPages.Reset(); bResting = false; TaleWait = 0.f; AreaTitle.Reset();
}
void ABoaPawn::EndPlay(const EEndPlayReason::Type Reason) { if (bReady) { SaveJourney(); } Super::EndPlay(Reason); }
void ABoaPawn::ClearEffects() { Bodies.Reset(); Cuts.Reset(); Spikes.Reset(); Cracks.Reset(); Trail.Reset(); Pulses.Reset(); Slashes.Reset(); }
// Your color is the power you chose last
void ABoaPawn::RefreshMagic() { Magic = Tables->PowerColor(Sim.Lead()); }

// ---------- Evolving at the lantern ----------
void ABoaPawn::OpenEvolution()
{
	bEvolving = true;
	EvoPick = static_cast<int32>(Sim.Second());
	Sim.ReleaseAll(); Sim.MoveX = Sim.MoveY = 0.0;
}
void ABoaPawn::EvolutionInput()
{
	const APlayerController* PC = Cast<APlayerController>(GetController());
	const auto Pressed = [PC](const FKey& Key) { return PC->WasInputKeyJustPressed(Key); };
	if (Touch.bTapped)
	{
		const int32 Tapped = Boa::RingAt(Touch.TapX, Touch.TapY, Boa::Powers, static_cast<int32>(Sim.C.Principle), TouchWide);
		if (Tapped >= 0 && (Sim.Stage() == 0 || Sim.Has(static_cast<Boa::EPrinciple>(Tapped)))) { EvoPick = Tapped; }
	}
	const int32 Turn = (Pressed(EKeys::D) || Pressed(EKeys::Right) || Pressed(EKeys::Gamepad_DPad_Right) ? 1 : 0) - (Pressed(EKeys::A) || Pressed(EKeys::Left) || Pressed(EKeys::Gamepad_DPad_Left) ? 1 : 0);
	if (Turn != 0)
	{
		// After the first choice, only your two powers can be deepened
		for (int32 I = 0; I < Boa::Powers; ++I)
		{
			EvoPick = (EvoPick + Turn + Boa::Powers) % Boa::Powers;
			if (Sim.Stage() == 0 || Sim.Has(Picked())) { break; }
		}
	}
	if (Pressed(EKeys::E) || Pressed(EKeys::Gamepad_FaceButton_Bottom) || Touch.Pressed(Boa::ETouch::Take)) { TakeEvolution(false); }
	else if (Pressed(EKeys::V) || Pressed(EKeys::Gamepad_FaceButton_Left) || Touch.Pressed(Boa::ETouch::Vow)) { if (Sim.MayVow(Picked())) { TakeEvolution(true); } }
	else if (Pressed(EKeys::R) || Pressed(EKeys::Gamepad_FaceButton_Top) || Touch.Pressed(Boa::ETouch::Forget)) { Sim.Forget(); RefreshMagic(); EvoPick = static_cast<int32>(Sim.C.Principle); }
	else if (Pressed(EKeys::T) || Pressed(EKeys::Gamepad_FaceButton_Right) || Touch.Pressed(Boa::ETouch::Close)) { bEvolving = false; }
}
void ABoaPawn::TakeEvolution(bool bVow)
{
	if (Sim.Points <= 0) { Say(TEXT("NoPoints")); return; }
	if (!Sim.Evolve(Picked(), bVow)) { return; }
	bEvolving = Sim.Points > 0 && !bAutoplay;
	RefreshMagic();
	Banner(Tables->FormName(Sim), Tables->ArtName(Sim, Boa::EArt::Fused), Magic);
	HandleEvents();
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
	Clock += Dt; MessageAge += Dt; BannerAge += Dt; RestAge = bResting ? RestAge + Dt : 0.f;
	ReadInput(Dt);
	if (bAutoplay) { Autoplay(); }

	WatchTales(Dt);
	if (bSaveSoon) { SaveJourney(); }
	if (StoryPages.Num() > 0) { Accumulator = 0.f; } else { Accumulator += Dt; }	// the world waits while they talk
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
	if ((BoaLook::At(Sim.P.X, Sim.P.Y) - HeroWas).Size() > 400.0) { HeroAt = HeroWas = BoaLook::At(Sim.P.X, Sim.P.Y); bCameraPlaced = false; }	// woke somewhere else
	for (int32 I = 0; I < Bodies.Num(); ++I) { if (Bodies[I].Foe >= static_cast<int32>(Sim.Foes.size())) { Bodies[I].Foe = -1; Bodies[I].bPlaced = false; } }
	SetActorLocation(HeroAt);

	const float Moving = Sim.Stop > 0.0 ? 0.f : Dt;	// bodies freeze during a hit stop
	ShowHero(Moving);
	ShowBoss(Moving * (Sim.P.Breath > 0.0 ? static_cast<float>(Sim.C.T.BreathSlow) : 1.f));
	ShowLamp(Dt);
	ShowFoes(Moving);
	ShowTells();
	ShowMagic(Dt);
	ShowGround(Dt);
	ShowWorld(Dt);
	ShowRoadLights(Dt);
	if (Land && Sim.C.Map.bOn) { LandPose.Trail = Tables->Look.BannerSway; Land->ApplyPose(LandPose); }
	HearAll();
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
unsigned ABoaPawn::TouchButtons() const
{
	using Boa::Bit; using Boa::ETouch;
	if (!bTouch || !bReady || bAutoplay) { return 0; }
	if (bEvolving) { return Bit(ETouch::Take) | Bit(ETouch::Forget) | Bit(ETouch::Close) | (Sim.MayVow(Picked()) ? Bit(ETouch::Vow) : 0u); }
	if (!TesterTitle.IsEmpty()) { return Bit(ETouch::Watch); }
	unsigned Shown = Boa::FightTouches;
	Shown |= Bit(ETouch::Switch);
	if (Sim.Stage() > 0 && !Sim.C.bBook) { Shown |= Bit(ETouch::Magic2); }
	if (Sim.C.Map.bOn) { if (bResting) { return Bit(ETouch::Close) | Bit(ETouch::Evolve) | Bit(ETouch::Class) | Bit(ETouch::Boss); } if (StoryPages.Num() > 0) { return 0; } if (Sim.EmberNear() >= 0 || Sim.BellNear() || Sim.NoteNear() >= 0 || Sim.TaleNow() != Boa::ETale::None) { Shown |= Bit(ETouch::Rest); } }
	else if (Sim.NearLantern()) { Shown |= Bit(ETouch::Rest) | Bit(ETouch::Class) | Bit(ETouch::Build) | Bit(ETouch::Evolve) | Bit(ETouch::Boss) | Bit(ETouch::Watch); }
	return Shown;
}
void ABoaPawn::ReadTouch(const APlayerController& PC)
{
	int32 Across = 0, Down = 0;
	PC.GetViewportSize(Across, Down);
	if (Across <= 0 || Down <= 0) { return; }
	Aspect = static_cast<float>(Across) / static_cast<float>(Down);
	const float Unit = 1080.f / static_cast<float>(Down);
	TouchWide = Aspect * 1080.f;
	TouchMargin = FMath::Clamp((TouchWide - 1920.f) * 0.35f, 0.f, 150.f);	// long phones have a notch and round corners
	std::vector<Boa::FFinger> Fingers(Boa::FTouchPad::Fingers);
	bool bDown = false;
	for (int32 I = 0; I < Boa::FTouchPad::Fingers; ++I)
	{
		float X = 0.f, Y = 0.f;
		bool bOn = false;
		PC.GetInputTouchState(static_cast<ETouchIndex::Type>(I), X, Y, bOn);
		Boa::FFinger& F = Fingers[static_cast<size_t>(I)];
		F.bDown = bOn; F.X = X * Unit; F.Y = Y * Unit;
		bDown |= bOn;
	}
	bFingers = bDown || bFingerWasDown;	// one frame longer, for a click that Unreal makes from a touch
	bFingerWasDown = bDown;
	if (bDown) { bTouch = true; }
	Touch.Step(Fingers, TouchWide, TouchMargin, TouchButtons(), !bEvolving && !bResting && StoryPages.Num() == 0, static_cast<float>(FApp::GetDeltaTime()));
}
void ABoaPawn::ReadInput(float DeltaSeconds)
{
	const APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC) { return; }
	ReadTouch(*PC);
	if (bAutoplay) { return; }
	if (PC->WasInputKeyJustPressed(EKeys::P) || Touch.Pressed(Boa::ETouch::Watch))
	{
		// You, then each playtester in turn, then you again
		const TArray<FName> People = Tables->RowNames(TEXT("BoaTesters"));
		const int32 Next = People.IndexOfByKey(Playtester) + 1;
		SetPlaytester(People.IsValidIndex(Next) ? People[Next] : FName());
	}
	const auto Down = [PC](const FKey& Key) { return PC->IsInputKeyDown(Key); };
	const auto Pressed = [PC](const FKey& Key) { return PC->WasInputKeyJustPressed(Key); };

	float MouseX = 0.f, MouseY = 0.f;
	if (!bFingers) { PC->GetInputMouseDelta(MouseX, MouseY); }
	const auto Stick = [PC](const FKey& Key) { const float V = PC->GetInputAnalogKeyState(Key); return FMath::Abs(V) > 0.18f ? V : 0.f; };
	// Picking up a keyboard or controller hides the touch buttons until the next touch
	if (bTouch && !bFingers && (Stick(EKeys::Gamepad_LeftX) != 0.f || Stick(EKeys::Gamepad_LeftY) != 0.f || Down(EKeys::W) || Down(EKeys::A) || Down(EKeys::S) || Down(EKeys::D)
		|| Down(EKeys::Gamepad_FaceButton_Bottom) || Down(EKeys::Gamepad_FaceButton_Right) || Down(EKeys::Gamepad_RightShoulder))) { bTouch = false; }
	const float LookX = (Down(EKeys::Right) ? 1.f : 0.f) - (Down(EKeys::Left) ? 1.f : 0.f) + Stick(EKeys::Gamepad_RightX);
	const float LookY = (Down(EKeys::Up) ? 1.f : 0.f) - (Down(EKeys::Down) ? 1.f : 0.f) + Stick(EKeys::Gamepad_RightY);
	const float Mouse = FMath::DegreesToRadians(Tables->Tuning.CameraMouseSpeed), Turn = static_cast<float>(Sim.C.T.CameraPadSpeed) * DeltaSeconds;
	Yaw += MouseX * Mouse + LookX * Turn + Touch.Yaw;
	Pitch = FMath::Clamp(Pitch - MouseY * Mouse * 0.75f - LookY * Turn * 0.375f + Touch.Pitch, 0.06f, 1.1f);

	if (Pressed(EKeys::H)) { bShowHelp = !bShowHelp; }
	if (bEvolving && !CanSwap()) { bEvolving = false; }
	if (bEvolving) { EvolutionInput(); bSaveSoon |= !bEvolving; return; }
	if (!TesterTitle.IsEmpty()) { return; }
	if (StoryInput() || RestInput()) { return; }
	const float Ahead = (Down(EKeys::W) ? 1.f : 0.f) - (Down(EKeys::S) ? 1.f : 0.f) + Stick(EKeys::Gamepad_LeftY) + Touch.Ahead;
	const float Side = (Down(EKeys::D) ? 1.f : 0.f) - (Down(EKeys::A) ? 1.f : 0.f) + Stick(EKeys::Gamepad_LeftX) + Touch.Side;
	Sim.MoveX = FMath::Cos(Yaw) * Ahead - FMath::Sin(Yaw) * Side;
	Sim.MoveY = FMath::Sin(Yaw) * Ahead + FMath::Cos(Yaw) * Side;

	Sim.Guard(Down(EKeys::LeftShift) || Down(EKeys::RightShift) || Down(EKeys::Gamepad_LeftShoulder) || Touch.Held(Boa::ETouch::Guard));
	Sim.Dodge(Down(EKeys::SpaceBar) || Down(EKeys::Gamepad_FaceButton_Right) || Touch.Held(Boa::ETouch::Roll));
	if ((!bFingers && Pressed(EKeys::LeftMouseButton)) || Touch.Pressed(Boa::ETouch::Light) || Pressed(EKeys::J) || Pressed(EKeys::Gamepad_RightShoulder)) { Sim.Press(Boa::EAct::Light); }
	if ((!bFingers && Pressed(EKeys::RightMouseButton)) || Touch.Pressed(Boa::ETouch::Heavy) || Pressed(EKeys::K) || Pressed(EKeys::Gamepad_RightTrigger)) { Sim.Press(Boa::EAct::Heavy); }
	Sim.HoldHeavy((!bFingers && Down(EKeys::RightMouseButton)) || Touch.Held(Boa::ETouch::Heavy) || Down(EKeys::K) || Down(EKeys::Gamepad_RightTrigger));
	if (Touch.Pressed(Boa::ETouch::Magic) || Pressed(EKeys::X) || Pressed(EKeys::Gamepad_FaceButton_Left)) { Sim.Press(Boa::EAct::Magic); }
	if (Touch.Pressed(Boa::ETouch::Shoot) || Pressed(EKeys::R) || Pressed(EKeys::Gamepad_LeftThumbstick)) { Sim.Press(Boa::EAct::Shot); }
	if (Touch.Pressed(Boa::ETouch::Flask) || Pressed(EKeys::F) || Pressed(EKeys::Gamepad_FaceButton_Top)) { Sim.Press(Boa::EAct::Flask); }
	if (Touch.Pressed(Boa::ETouch::Lock) || Pressed(EKeys::Q) || Pressed(EKeys::MiddleMouseButton) || Pressed(EKeys::Gamepad_RightThumbstick)) { Sim.ToggleLock(); }
	if (Pressed(EKeys::G) || Pressed(EKeys::Gamepad_DPad_Right)) { Sim.Press(Boa::EAct::Art); }	// what this weapon can do that no other can
	if (Pressed(EKeys::E) || Pressed(EKeys::Gamepad_FaceButton_Bottom) || Touch.Pressed(Boa::ETouch::Rest))
	{
		if (Sim.C.Map.bOn) { UseHere(); if (bResting || StoryPages.Num() > 0) { return; } }
		else if (Sim.Rest()) { bCameraPlaced = false; HandleEvents(); }
	}
	if (!Sim.C.Map.bOn && CanSwap() && bBuildArena && (Pressed(EKeys::M) || Pressed(EKeys::Gamepad_Special_Right))) { SwapRoad(); return; }
	if (Pressed(EKeys::B)) { Yaw += UE_PI; Sim.bLock = false; }
	const bool bWasAtLantern = CanSwap() && !Sim.C.Map.bOn;	// there the same keys do something else
	if (bWasAtLantern)
	{
		// At the lantern these change who you are
		if (Pressed(EKeys::C) || Pressed(EKeys::Gamepad_DPad_Up) || Touch.Pressed(Boa::ETouch::Class)) { SwapClass(); }
		else if (Pressed(EKeys::V) || Pressed(EKeys::Gamepad_DPad_Down) || Touch.Pressed(Boa::ETouch::Build)) { SwapBuild(); }
		else if (Pressed(EKeys::T) || Pressed(EKeys::Gamepad_DPad_Left) || Touch.Pressed(Boa::ETouch::Evolve)) { OpenEvolution(); }
		else if (Pressed(EKeys::N) || Pressed(EKeys::Gamepad_DPad_Right) || Touch.Pressed(Boa::ETouch::Boss)) { SwapBoss(); }
	}
	// Anywhere else, as in 17.3: C or V casts your next power, T switches them
	const bool bKeys = !bWasAtLantern;
	if ((bKeys && (Pressed(EKeys::C) || Pressed(EKeys::V) || Pressed(EKeys::Gamepad_LeftTrigger))) || Touch.Pressed(Boa::ETouch::Magic2)) { Sim.Press(Boa::EAct::Magic2); }
	if ((bKeys && (Pressed(EKeys::T) || Pressed(EKeys::Gamepad_DPad_Left))) || Touch.Pressed(Boa::ETouch::Switch))
	{
		if (Sim.Stage() == 0 && !Sim.C.bBook) { Say(bTouch ? TEXT("OneArtTouch") : TEXT("OneArt")); }
		else { Sim.PickNext(); RefreshMagic(); MessageText = Tables->ArtName(Sim, Sim.Held().Art); MessageAge = 0.f; }
	}
	// The number keys cast straight from the book, in the order the HUD shows them
	if (Sim.C.bBook)
	{
		const FKey Numbers[] = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six, EKeys::Seven, EKeys::Eight, EKeys::Nine };
		const std::vector<Boa::FSpell> Book = Sim.Book();
		for (size_t I = 0; I < Book.size(); ++I) { if (Pressed(Numbers[I])) { Sim.Pick(Book[I]); Sim.Press(Boa::EAct::Magic); RefreshMagic(); } }
	}
}

// Checks a build: a playtester fights the first boss as the first class, then the next boss as the next class. UnrealEditor <project> -game -BoaAutoplay
void ABoaPawn::Autoplay()
{
	APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC) { return; }
	if (Clock > 3.f + AutoShots * 5.f) { ++AutoShots; PC->ConsoleCommand(TEXT("Shot")); }
	if (Clock > 35.f && !bSwapped) { bSwapped = true; SwapClass(); SwapBoss(); }
	// Fire for the first class, Cold for the second, so the pictures show evolved magic
	if (Sim.Points > 0 && Sim.NearLantern()) { EvoPick = static_cast<int32>(bSwapped ? Boa::EPrinciple::Cold : Boa::EPrinciple::Fire); TakeEvolution(false); }
	if (Clock > 52.f && !bAutoRoad && bBuildArena)
	{
		// The last part walks the road, so its models, enemies and lights are checked too
		bAutoRoad = true; SetPlaytester(FName()); SwapRoad();
		if (!Sim.C.Map.bOn || Crowd.Num() == 0 || !Land) { UE_LOG(LogTemp, Error, TEXT("Bell of Ash: the road did not open")); PC->ConsoleCommand(TEXT("quit")); bAutoplay = false; return; }
		RoadFrom = HeroAt;
	}
	if (bAutoRoad) { Sim.MoveX = 1.0; Sim.MoveY = 0.0; Yaw = 0.f; }
	if (Clock > 70.f && bAutoRoad && (HeroAt - RoadFrom).Size() < 100.0) { UE_LOG(LogTemp, Error, TEXT("Bell of Ash: nobody walked on the road")); PC->ConsoleCommand(TEXT("quit")); bAutoplay = false; return; }
	if (Clock > 70.f)
	{
		UE_LOG(LogTemp, Display, TEXT("BELL OF ASH AUTOPLAY OK. The road and two bosses, as %s. Health %.0f, %s %.0f, phase %d"), *Tables->Hero.Title, Sim.P.HP, *Tables->Boss.Title, Sim.B.HP, Sim.B.Phase);
		PC->ConsoleCommand(TEXT("quit"));
		bAutoplay = false;
	}
}

// ---------- What happened ----------
void ABoaPawn::Say(const TCHAR* TextRow) { MessageText = Tables->Say(TextRow); MessageAge = 0.f; }
void ABoaPawn::Banner(const FString& Main, const FString& Sub, const FLinearColor& Color) { BannerText = Main; BannerSub = Sub; BannerColor = Color; BannerAge = 0.f; }

void ABoaPawn::Pulse(const FVector& At, float Radius, const FLinearColor& Color, float Glow, float Life)
{
	FPulse P; P.At = At; P.Radius = Radius; P.Age = 0.f; P.Life = Life; P.Color = Color; P.Glow = Glow;
	Pulses.Add(P);
}
// Ash in the shape of the body that just left it
void ABoaPawn::ShedAsh(const FVector& At, const FVector& Way, int32 Count, float Speed)
{
	for (int32 I = 0; I < Count; ++I)
	{
		const float Tall = FMath::FRandRange(6.f, 178.f), Wide = Tall > 150.f ? 14.f : Tall > 75.f ? 27.f : 19.f;
		FRise Edge;
		Edge.At = At + FVector(FMath::FRandRange(-Wide, Wide), FMath::FRandRange(-Wide, Wide), Tall);
		Edge.Life = FMath::FRandRange(0.35f, 0.75f); Edge.Age = 0.f; Edge.Size = FMath::FRandRange(1.4f, 3.6f);
		Edge.Velocity = Way * (Speed * FMath::FRandRange(0.78f, 1.22f) / Edge.Life) + FVector(0, 0, FMath::FRandRange(-12.f, 26.f));
		const bool bLit = I % 4 == 0;
		Edge.Color = bLit ? Magic : Tables->Palette.Colors[EvoScene::S_Ash]; Edge.Glow = bLit ? 6.f : 0.f;
		Rises.Add(Edge);
	}
}

// What each fighter leaves in the air while they dodge
void ABoaPawn::DodgeTrail(float K, float Was, float Dt)
{
	const FName Who = Tables->HeroRow;
	const bool bIron = Sim.C.Dodges[static_cast<int32>(Sim.P.Way)].Time >= 0.52 || Who == TEXT("Unbroken"), bWater = Sim.C.Principle == Boa::EPrinciple::Water, bCurse = Who == TEXT("Curseborn");
	if (bIron && Was < 0.36f && K >= 0.36f)
	{
		// Plate on stone
		Noise(EEvoSound::Whack, 0.45f, 0.75f); Shake = FMath::Max(Shake, 2.5f);
		if (Sim.P.Way != Boa::EWay::Back) { Fx->Burst(HeroAt + FVector(0, 0, 8), FVector(0, 0, 1), 9, 260.f, 1.f, 2.2f, 0.35f, BoaLook::Gold, 8.f); }
	}
	if (Was < 0.8f && K >= 0.8f) { Fx->Burst(HeroAt + FVector(0, 0, 6), FVector(0, 0, 1), bIron ? 9 : 5, 130.f, 1.f, bIron ? 6.f : 4.f, 0.5f, BoaLook::Rock, 0.f); }
	const FVector Along(FMath::Cos(Sim.P.RollDir), FMath::Sin(Sim.P.RollDir), 0.0);
	for (float Left = Dt * 150.f; Left > 0.f && K < 0.8f; Left -= 1.f)
	{
		if (Left < 1.f && FMath::FRandRange(0.f, 1.f) > Left) { break; }
		FRise Bit;
		Bit.At = HeroAt + FVector(FMath::FRandRange(-22.f, 22.f), FMath::FRandRange(-22.f, 22.f), FMath::FRandRange(6.f, bIron ? 70.f : 130.f));
		Bit.Age = 0.f; Bit.Life = FMath::FRandRange(0.25f, 0.6f); Bit.Size = FMath::FRandRange(1.2f, 2.8f);
		Bit.Velocity = Along * -FMath::FRandRange(20.f, 90.f) + FVector(0, 0, bWater ? FMath::FRandRange(-60.f, 10.f) : FMath::FRandRange(0.f, 40.f));
		const bool bLit = FMath::FRandRange(0.f, 1.f) < (bIron ? 0.1f : 0.45f);
		Bit.Color = !bLit ? Tables->Palette.Colors[EvoScene::S_Ash] : bIron ? BoaLook::Ember : bCurse ? Tables->Palette.Colors[EvoScene::S_Ruby] : Tables->PowerColor(Sim.C.Principle);
		Bit.Glow = bLit ? 5.f : 0.f;
		Rises.Add(Bit);
	}
}

// What the blade sounds like against what it met
void ABoaPawn::Contact(Boa::ESurface What, float Volume, bool bBig)
{
	const float Tone = static_cast<float>(Sim.C.Weapon.Tone) * (bBig ? 0.8f : 1.f) * FMath::FRandRange(0.95f, 1.05f), Metal = static_cast<float>(Sim.C.Weapon.Metal);
	Noise(static_cast<EEvoSound>(static_cast<int32>(EEvoSound::Stone) + static_cast<int32>(What)), Volume, bBig ? 0.85f : FMath::FRandRange(0.97f, 1.08f));
	const float Hard = What == Boa::ESurface::Cloth ? 0.15f : What == Boa::ESurface::Wet ? 0.45f : 0.8f;
	if (Metal > 0.f) { Noise(EEvoSound::Steel, Volume * Metal * Hard, Tone); }
	if (Metal < 1.f) { Noise(EEvoSound::Wood, Volume * (1.f - Metal) * Hard, Tone); }
}
// Sparks and chips where something hard met the wall
void ABoaPawn::Chip(const FVector& At, const FVector& Way, bool bBig)
{
	const FVector Where = At + FVector(0, 0, 105);
	Fx->Burst(Where, Way * -1.0, bBig ? 16 : 9, 420.f, 0.8f, 3.5f, 0.4f, BoaLook::Gold, 9.f);
	Fx->Burst(Where, Way * -0.6, bBig ? 12 : 6, 260.f, 0.9f, 7.f, 0.8f, Sim.C.Walls == Boa::ESurface::Bone ? Tables->Palette.Colors[EvoScene::S_Bone] : BoaLook::Rock, 0.f);
}

void ABoaPawn::HandleEvents()
{
	using Boa::EEvent;
	const auto Sound = [this](EEvoSound Kind, float Volume, float Tone = 1.f) { Noise(Kind, Volume, Tone * FMath::FRandRange(0.95f, 1.05f)); };
	Boa::ESurface Hurt = Sim.C.Body;
	for (const Boa::FEvent& E : Sim.Events)
	{
		const FVector Where = BoaLook::At(E.X, E.Y), Way(FMath::Cos(E.Angle), FMath::Sin(E.Angle), 0.0);
		const TCHAR* Moment = nullptr; bAnswered = HearEvent(E, Where);
		switch (E.Kind)
		{
		case EEvent::Hit:
			// Flash, sound, sparks along the swing, shake. The freeze and the recoil are part of the rules.
			Moment = E.bBig ? TEXT("HeavyHit") : TEXT("Hit");
			if (const int32 Who = BodyNear(Where, 130.f); Who >= 0) { Bodies[Who].Flash = E.bBig ? 0.09f : 0.055f; Bodies[Who].bHeavy = E.bBig; Hurt = Sim.C.Foes[static_cast<size_t>(Bodies[Who].Kind)].Body; } else { BossFlash = E.bBig ? 0.09f : 0.055f; bBossFlashHeavy = E.bBig; Hurt = Sim.C.Body; }
			Sound(EEvoSound::Whack, E.bBig ? 0.85f : 0.5f, E.bBig ? 0.8f : 1.15f);
			if (Sim.P.State == Boa::EPlayer::Light || Sim.P.State == Boa::EPlayer::Heavy) { Contact(Hurt, E.bBig ? 0.8f : 0.55f, E.bBig); }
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
		case EEvent::Land: Sound(EEvoSound::Whack, 0.2f, 0.6f); Contact(Sim.C.Floor, 0.45f, true); Shake = FMath::Max(Shake, 4.f); Fx->Burst(Where, FVector(0, 0, 0.4), 7, 260.f, 0.9f, 6.f, 0.6f, BoaLook::Rock, 0.f); break;
		case EEvent::Roll:
			// The shape you were standing in stays behind for a moment, in ash
			Moment = TEXT("Roll"); Fx->Burst(Where, -Way, 8, 200.f, 0.6f, 5.f, 0.5f, BoaLook::Rock, 0.f); ShedAsh(Where, Way, 26, 34.f);
			Sound(EEvoSound::Whack, 0.28f, 2.3f);
			if (Tables->HeroRow == TEXT("Unbroken")) { Sound(EEvoSound::Clang, 0.16f, 0.45f); }
			break;
		case EEvent::Drink: Moment = TEXT("Drink"); break;
		case EEvent::Heal: Linger(Where + FVector(0, 0, 60), 45.f, 22, FLinearColor(0.27f, 0.77f, 1.f), 6.f); break;
		case EEvent::Breath:
			Moment = TEXT("Breath"); Sound(EEvoSound::Bell, 0.5f, 1.6f); Flash = 0.55f; Shake = FMath::Max(Shake, 6.f);
			Eruption(Where, 230.f, 22, 95.f, BoaLook::Stillness, 3.f, true);
			Linger(Where + FVector(0, 0, 70), 260.f, 50, BoaLook::Stillness, 6.f);
			break;
		case EEvent::Gale:
			// His edges blow away in his shape, then catch up with him
			Moment = TEXT("Gale"); Sound(EEvoSound::Whack, 0.45f, 2.3f); Sound(EEvoSound::Bell, 0.18f, 2.6f); Kick = 16.f; Zoom = -4.f; Flash = 0.12f;
			ShedAsh(Where, Way, 70, 425.f);
			break;
		// Each spell gathers at the blade (ShowMagic), erupts, cracks the floor, shatters and lingers as ash
		case EEvent::Cinder:
			Moment = TEXT("Cinder"); Sound(EEvoSound::Whack, 0.8f, 0.55f); Kick = 10.f; Flash = 0.18f; Shake = FMath::Max(Shake, 6.f);
			for (int32 I = 0; I < static_cast<int32>(Sim.C.T.CinderCount); ++I)
			{
				const FVector At = Where + Way * ((Sim.C.T.CinderFirst + I * Sim.C.T.CinderGap) * BoaLook::Scale);
				Eruption(At, 42.f, 4, 62.f - I * 4.f, Tables->PowerColor(Boa::EPrinciple::Fire), 5.f, false);
				Linger(At + FVector(0, 0, 30), 50.f, 8, BoaLook::Ember, 7.f);
			}
			break;
		case EEvent::Sun:
			Moment = TEXT("Sunshot"); Sound(EEvoSound::Whack, 0.9f, 1.3f); Kick = -12.f; Flash = 0.35f; Shake = FMath::Max(Shake, 6.f);
			Fx->Burst(Where + Way * 55.0 + FVector(0, 0, 118), Way, 24, 900.f, 0.45f, 6.f, 0.45f, Tables->PowerColor(Boa::EPrinciple::Heat), 12.f);
			Eruption(Where + Way * 60.0, 60.f, 6, 26.f, Tables->PowerColor(Boa::EPrinciple::Heat), 5.f, true);
			break;
		case EEvent::Rage:
			Moment = TEXT("RedToll"); Sound(EEvoSound::Bell, 1.f, E.bBig ? 0.45f : 0.6f); Flash = E.bBig ? 0.55f : 0.35f; Shake = FMath::Max(Shake, E.bBig ? 16.f : 12.f); Kick = 14.f;
			Pulse(Where, static_cast<float>(Sim.C.T.RageReach * BoaLook::Scale), Tables->PowerColor(Boa::EPrinciple::Anger), 6.f);
			Eruption(Where, 300.f, 24, E.bBig ? 130.f : 85.f, Tables->PowerColor(Boa::EPrinciple::Anger), 4.f, true);
			Fx->Burst(Where + FVector(0, 0, 110), FVector::ZeroVector, 30, 700.f, 1.2f, 6.f, 0.7f, Tables->PowerColor(Boa::EPrinciple::Anger), 9.f);
			break;
		case EEvent::Tide:
			Moment = TEXT("Tidewell"); Sound(EEvoSound::Whack, 0.5f, 0.45f); Sound(EEvoSound::Bell, 0.25f, 2.1f);
			Pulse(Where, static_cast<float>(Sim.C.T.TideRadius * BoaLook::Scale) * 1.3f, Tables->PowerColor(Boa::EPrinciple::Water), 4.f, 0.7f);
			Fx->Burst(Where + FVector(0, 0, 20), FVector(0, 0, 1), 34, 520.f, 0.8f, 6.f, 0.9f, Tables->PowerColor(Boa::EPrinciple::Water), 5.f);
			Linger(Where + FVector(0, 0, 40), 170.f, 30, Tables->PowerColor(Boa::EPrinciple::Water), 5.f);
			break;
		case EEvent::Rime:
			Moment = TEXT("Rime"); Sound(EEvoSound::Clang, 0.7f, 1.7f); Sound(EEvoSound::Whack, 0.7f, 0.8f); Flash = 0.35f; Shake = FMath::Max(Shake, 9.f);
			Pulse(Where, static_cast<float>(Sim.C.T.RimeReach * BoaLook::Scale), Tables->PowerColor(Boa::EPrinciple::Cold), 5.f);
			Eruption(Where, 290.f, 34, 120.f, Tables->PowerColor(Boa::EPrinciple::Cold), 2.5f, true);
			Linger(Where + FVector(0, 0, 80), 280.f, 46, Tables->PowerColor(Boa::EPrinciple::Cold), 5.f);
			break;
		case EEvent::Cut:
		{
			Moment = TEXT("OneCut"); Sound(EEvoSound::Clang, 1.f, 0.7f); Sound(EEvoSound::Whack, 1.f, 1.5f); Flash = 0.6f; Shake = FMath::Max(Shake, 12.f); Kick = 26.f; Zoom = 4.f;
			FSlash Slash; Slash.At = Where; Slash.Way = Way; Slash.Length = static_cast<float>(Sim.C.T.CutReach * BoaLook::Scale); Slash.Age = 0.f;
			Slashes.Add(Slash);
			for (int32 I = 0; I < 9; ++I) { Fx->Burst(Where + Way * (Slash.Length * (I + 0.5f) / 9.f) + FVector(0, 0, 8), FVector(0, 0, 1), 5, 300.f, 0.7f, 6.f, 0.9f, Tables->Palette.Colors[EvoScene::S_Ash], 0.f); }
			break;
		}
		case EEvent::Fused:
			Moment = TEXT("Fused"); MessageText = Tables->ArtName(Sim, Boa::EArt::Fused); MessageAge = 0.f; Shake = FMath::Max(Shake, 8.f);
			Pulse(Where, 240.f, Tables->PowerColor(Sim.C.Principle), 6.f, 0.4f); Pulse(Where, 330.f, Tables->PowerColor(Sim.Second()), 6.f, 0.6f);
			Fx->Burst(Where + FVector(0, 0, 100), FVector::ZeroVector, 26, 620.f, 1.1f, 5.f, 0.6f, Tables->PowerColor(Sim.C.Principle), 9.f);
			break;
		case EEvent::Slip:
			// The blow lands on the ash he left standing
			Moment = TEXT("Slip"); Say(TEXT("Slipped")); Sound(EEvoSound::Bell, 0.3f, 2.4f); Flash = 0.12f; Zoom = 2.f;
			ShedAsh(Where, -Way, 54, 120.f);
			Pulse(Where, 90.f, BoaLook::Pale, 5.f, 0.3f);
			break;
		case EEvent::Evolved:
			Moment = TEXT("Evolved"); Sound(EEvoSound::Bell, 1.f, 1.3f); Sound(EEvoSound::Bell, 0.6f, 0.65f); Flash = 0.8f; Shake = FMath::Max(Shake, 8.f);
			Pulse(Where, 400.f, Tables->PowerColor(Sim.Second()), 7.f, 0.8f);
			Eruption(Where, 210.f, 20, 90.f, Tables->PowerColor(Sim.Second()), 4.f, true);
			Linger(Where + FVector(0, 0, 90), 150.f, 70, Tables->PowerColor(Sim.Second()), 7.f);
			ShedAsh(Where, FVector(0, 0, 1), 60, 160.f);
			break;
		case EEvent::NoLife: Say(TEXT("NoLife")); break;
		case EEvent::OneArt: Say(bTouch ? TEXT("OneArtTouch") : TEXT("OneArt")); break;
		case EEvent::Backstab: Fx->Burst(Where + FVector(0, 0, 130), Way, 12, 640.f, 0.6f, 5.f, 0.45f, BoaLook::Ember, 9.f); break;
		case EEvent::Shot: Moment = TEXT("Shot"); Sound(EEvoSound::Whack, 0.5f, 1.9f); Kick = -4.f; Fx->Burst(Where + Way * 55.0 + FVector(0, 0, 118), Way, 8, 500.f, 0.35f, 4.f, 0.25f, BoaLook::Pale, 9.f); break;
		case EEvent::ShotGone: Sound(static_cast<EEvoSound>(static_cast<int32>(EEvoSound::Stone) + static_cast<int32>(Sim.C.Walls)), 0.4f, 1.3f); Fx->Burst(Where + FVector(0, 0, 118), FVector::ZeroVector, 9, 320.f, 1.f, 4.f, 0.4f, BoaLook::Pale, 8.f); break;
		case EEvent::Slam:
			Moment = TEXT("Slam"); Sound(EEvoSound::Whack, 1.f, 0.4f); Sound(static_cast<EEvoSound>(static_cast<int32>(EEvoSound::Stone) + static_cast<int32>(Sim.C.Floor)), 0.9f, 0.5f); Shake = FMath::Max(Shake, E.bBig ? 14.f : 8.f);
			if (E.bBig) { Eruption(Where, 130.f, 13, 80.f, BoaLook::Rock, 0.f, false); Linger(Where + FVector(0, 0, 20), 150.f, 26, BoaLook::Ember, 5.f); }
			Fx->Burst(Where, FVector(0, 0, 0.8), 18, 480.f, 0.9f, 13.f, 1.1f, BoaLook::Rock, 0.f);
			break;
		case EEvent::Toll: Moment = TEXT("Toll"); Sound(EEvoSound::Bell, E.bBig ? 1.f : 0.7f, 0.75f); Shake = FMath::Max(Shake, 9.f); break;
		case EEvent::PostureBreak: Moment = TEXT("PostureBreak"); Say(TEXT("PostureBroken")); Sound(EEvoSound::Clang, 1.f, 0.45f); Flash = 0.4f; Shake = FMath::Max(Shake, 12.f); Fx->Burst(Where + FVector(0, 0, 190), FVector::ZeroVector, 26, 600.f, 1.f, 8.f, 0.9f, BoaLook::Gold, 7.f); break;
		case EEvent::Riposte: Moment = TEXT("Riposte"); Say(TEXT("Riposte")); Fx->Burst(Where + FVector(0, 0, 140), Way, 26, 800.f, 0.8f, 6.f, 0.6f, BoaLook::Gold, 10.f); break;
		case EEvent::Hush: Say(TEXT("Hushed")); break;
		case EEvent::Phase: Moment = TEXT("Phase"); Banner(Sim.B.Phase == 2 ? Tables->Boss.Phase2 : Tables->Boss.Phase3, FString(), Tables->BossColor); Sound(EEvoSound::Bell, 1.f, 0.6f); Shake = 10.f; break;
		case EEvent::Wake: Moment = TEXT("Wake"); Banner(Tables->Boss.Title, FString(), BoaLook::Ink); Sound(EEvoSound::Bell, 1.f, 0.7f); break;
		case EEvent::Died: Moment = TEXT("Died"); Banner(Tables->Say(TEXT("Dead")), Sim.C.Map.bOn && Sim.Dropped > 0 ? Tables->Say(TEXT("Lost")) : Sim.C.Foe == Boa::EFoe::Oracle ? Tables->Say(TEXT("DeadGlutton")) : FString(), FLinearColor(0.6f, 0.03f, 0.03f)); Sound(EEvoSound::Bell, 0.8f, 0.5f); break;
		case EEvent::Respawn: Moment = TEXT("Respawn"); ClearEffects(); BossDeadFor = Sim.J.bWon ? 99.f : 0.f; bCameraPlaced = false; Yaw = static_cast<float>(Sim.P.Face); Warden = FBody(); HeroWas = BoaLook::At(Sim.P.X, Sim.P.Y); BossWas = BoaLook::At(Sim.B.X, Sim.B.Y); break;
		case EEvent::Won:
		{
			Moment = TEXT("Won");
			if (Sim.Points > 0) { Say(bTouch ? TEXT("StirsTouch") : TEXT("Stirs")); MessageAge = -4.f; }
			const int32 Seconds = FMath::FloorToInt32(static_cast<float>(Sim.B.FightTime));
			Banner(Tables->Boss.Won, FString::Printf(TEXT("%d:%02d     Hits taken %d     Parries %d     Flasks %d"), Seconds / 60, Seconds % 60, Sim.B.HitsTaken, Sim.B.Parries, Sim.B.FlasksUsed), BoaLook::Gold);
			Sound(EEvoSound::Bell, 1.f, 1.f); Sound(EEvoSound::Whack, 1.f, 0.5f); Flash = 0.8f; Shake = 16.f; Kick = 30.f;
			Fx->Burst(Where + FVector(0, 0, 170), FVector(0, 0, 0.3), 46, 760.f, 1.1f, 17.f, 1.9f, Tables->Palette.Colors[EvoScene::S_Ash], 0.f);
			Fx->Burst(Where + FVector(0, 0, 170), FVector(0, 0, 0.3), 60, 900.f, 1.2f, 7.f, 1.3f, BoaLook::Gold, 9.f);
			Linger(Where + FVector(0, 0, 90), 190.f, 70, BoaLook::Ember, 7.f);
			break;
		}
		// Vesna
		case EEvent::Baited:
			Moment = TEXT("Baited"); Say(TEXT("Baited")); Sound(EEvoSound::Clang, 1.f, 1.3f); HeroFlash = 0.1f; Shake = FMath::Max(Shake, 8.f); Kick = -14.f;
			Fx->Burst(Where + FVector(0, 0, 125), Way * -1.0, 24, 620.f, 0.9f, 5.f, 0.45f, BoaLook::Ink, 10.f);
			break;
		case EEvent::Burned:
			Moment = TEXT("Burned"); Sound(EEvoSound::Whack, 0.45f, 1.7f); HeroFlash = 0.08f; Shake = FMath::Max(Shake, 3.f);
			Fx->Burst(Where + FVector(0, 0, 30), FVector(0, 0, 1), 12, 300.f, 0.8f, 5.f, 0.6f, BoaLook::Ember, 9.f);
			break;
		case EEvent::Flare:
			Moment = TEXT("Flare"); Sound(EEvoSound::Whack, 1.f, 0.45f); Flash = 0.35f; Shake = FMath::Max(Shake, 11.f);
			Pulse(Where, 420.f, Tables->BossColor, 6.f, 0.6f); Linger(Where + FVector(0, 0, 90), 260.f, 50, BoaLook::Ember, 8.f);
			break;
		case EEvent::Lob: Moment = TEXT("Lob"); Sound(EEvoSound::Whack, 0.4f, 1.6f); break;
		case EEvent::Bomb:
			Moment = TEXT("Bomb"); Sound(EEvoSound::Whack, 0.9f, 0.6f); Sound(EEvoSound::Clang, 0.35f, 2.2f); Shake = FMath::Max(Shake, 7.f);
			Fx->Burst(Where + FVector(0, 0, 14), FVector(0, 0, 1), 26, 560.f, 1.f, 7.f, 0.7f, BoaLook::Ember, 9.f); Pulse(Where, static_cast<float>(Sim.C.T.VesnaBombRadius * BoaLook::Scale), BoaLook::Ember, 6.f, 0.35f);
			break;
		case EEvent::Vanish: Moment = TEXT("Vanish"); Sound(EEvoSound::Whack, 0.35f, 2.2f); Linger(Where + FVector(0, 0, 95), 80.f, 44, Tables->BossColor, 7.f); break;
		case EEvent::Appear: Moment = TEXT("Appear"); Sound(EEvoSound::Whack, 0.55f, 1.8f); Fx->Burst(Where + FVector(0, 0, 95), FVector::ZeroVector, 26, 380.f, 1.f, 5.f, 0.45f, Tables->BossColor, 8.f); break;
		case EEvent::Dark: Moment = TEXT("Dark"); Say(TEXT("Dark")); Sound(EEvoSound::Bell, 0.6f, 0.4f); Linger(Where + FVector(0, 0, 190), 40.f, 20, Tables->Palette.Colors[EvoScene::S_Ash], 0.f); break;
		case EEvent::Relit: Moment = TEXT("Relit"); Say(TEXT("Relit")); Sound(EEvoSound::Bell, 0.5f, 1.9f); Flash = 0.4f; Pulse(Where, 300.f, Tables->BossColor, 6.f, 0.5f); break;
		// Corvane
		case EEvent::Plant: Moment = TEXT("Plant"); Sound(EEvoSound::Whack, 0.9f, 0.5f); Shake = FMath::Max(Shake, 7.f); Pulse(Where, 150.f, Tables->BossColor, 5.f, 0.4f); break;
		case EEvent::Bone:
			if (Clock - BoneHeard > 0.05f || Clock < BoneHeard) { BoneHeard = Clock; Sound(EEvoSound::Whack, 0.5f, FMath::FRandRange(1.1f, 1.4f)); Shake = FMath::Max(Shake, 3.f); }
			for (int32 I = 0; I < 4; ++I)
			{
				FSpike Spike; const float A = I * 1.7f + static_cast<float>(E.X); const bool bMain = I == 0;
				Spike.At = Where + FVector(FMath::Cos(A), FMath::Sin(A), 0) * (bMain ? 0.f : 34.f); Spike.Yaw = FMath::RadiansToDegrees(A); Spike.Lean = bMain ? 7.f : 25.f;
				Spike.Height = (bMain ? 165.f : 92.f) * FMath::FRandRange(0.85f, 1.15f); Spike.Width = Spike.Height * 0.085f;
				Spike.Age = 0.f; Spike.Life = 0.95f; Spike.Color = Sim.C.Foe == Boa::EFoe::Oracle ? Tables->PowerColor(Boa::EPrinciple::Cold) : Tables->Palette.Colors[EvoScene::S_Bone]; Spike.Glow = Sim.C.Foe == Boa::EFoe::Oracle ? 2.f : 0.f;	// the Oracle's are ice Spike.bShattered = false; Spikes.Add(Spike);
			}
			break;
		case EEvent::Hurl: Moment = TEXT("Hurl"); Sound(EEvoSound::Clang, 0.6f, 0.6f); Sound(EEvoSound::Whack, 0.6f, 1.4f); break;
		case EEvent::Catch: Moment = TEXT("Catch"); Sound(EEvoSound::Clang, 0.5f, 0.9f); break;
		case EEvent::Requiem: Moment = TEXT("Requiem"); Sound(EEvoSound::Bell, 0.8f, 0.45f); Shake = FMath::Max(Shake, 8.f); Pulse(Where, 340.f, Tables->BossColor, 5.f, 0.7f); Linger(Where + FVector(0, 0, 120), 220.f, 40, Tables->BossColor, 7.f); break;
		case EEvent::Choir: Moment = TEXT("Choir"); Say(TEXT("Choir")); Sound(EEvoSound::Bell, 0.5f, 1.4f); break;
		case EEvent::GraveOut:
			Sound(E.bBig ? EEvoSound::Clang : EEvoSound::Whack, 0.6f, 1.9f);
			Fx->Burst(Where + FVector(0, 0, 110), FVector::ZeroVector, 16, 380.f, 1.f, 5.f, 0.5f, Tables->BossColor, 9.f);
			break;
		case EEvent::Sink: Moment = TEXT("Sink"); Say(TEXT("Sunk")); Sound(EEvoSound::Whack, 0.8f, 0.35f); Shake = FMath::Max(Shake, 6.f); break;
		case EEvent::Emerge:
			Moment = TEXT("Emerge"); Sound(EEvoSound::Whack, 1.f, 0.4f); Shake = FMath::Max(Shake, 13.f); FoundAt = Clock;
			Eruption(Where, 150.f, 26, 190.f, Tables->Palette.Colors[EvoScene::S_Bone], 0.f, false);
			Fx->Burst(Where + FVector(0, 0, 20), FVector(0, 0, 1), 34, 760.f, 0.9f, 10.f, 0.9f, Tables->Palette.Colors[EvoScene::S_Ash], 0.f);
			break;
		// Ossric's flood
		case EEvent::Flood: Moment = TEXT("Flood"); Say(TEXT("Flood")); MessageAge = -2.5f; FloodHeard = -9.f; Sound(EEvoSound::Bell, 1.f, 0.4f); Shake = FMath::Max(Shake, 12.f); Eruption(Where, 150.f, 14, 60.f, BoaLook::Rock, 0.f, false); break;
		case EEvent::CrawlIn: Moment = TEXT("CrawlIn"); Sound(EEvoSound::Bronze, 0.5f, 0.6f); break;
		case EEvent::CrawlOut: Moment = TEXT("CrawlOut"); Sound(EEvoSound::Bronze, 0.9f, 0.7f); Shake = FMath::Max(Shake, 9.f); bCameraPlaced = false; Fx->Burst(Where + FVector(0, 0, 40), Way, 26, 520.f, 0.9f, 8.f, 0.8f, Tables->Palette.Colors[EvoScene::S_Ash], 0.f); break;
		case EEvent::Heart:
			Moment = TEXT("Heart"); Contact(Boa::ESurface::Bronze, 1.f, false); Sound(EEvoSound::Bell, 0.45f, 1.5f); Shake = FMath::Max(Shake, 8.f); Flash = 0.25f;
			Fx->Burst(BossAt + FVector(FMath::Cos(E.Angle) * 46.0, FMath::Sin(E.Angle) * 46.0, 215), FVector(0, 0, -0.4), 20, 420.f, 1.f, 5.f, 0.6f, BoaLook::Ember, 10.f);
			break;
		case EEvent::FlaskFound: Moment = TEXT("FlaskFound"); Say(TEXT("FlaskFound")); Sound(EEvoSound::Bell, 0.5f, 2.2f); Linger(Where + FVector(0, 0, 60), 45.f, 22, BoaLook::Ember, 7.f); break;
		case EEvent::Wall: Moment = TEXT("Wall"); Contact(Sim.C.Walls, E.bBig ? 0.9f : 0.6f, E.bBig); Chip(Where, Way, E.bBig); Shake = FMath::Max(Shake, 3.f); break;
		case EEvent::BossWall: Sound(static_cast<EEvoSound>(static_cast<int32>(EEvoSound::Stone) + static_cast<int32>(Sim.C.Walls)), 0.9f, 0.6f); Sound(EEvoSound::Steel, 0.4f, 0.5f); Chip(Where, Way, true); Shake = FMath::Max(Shake, 5.f); break;
		// The Glutted Oracle
		case EEvent::Inhale: Moment = TEXT("Inhale"); Say(TEXT("Inhales")); Sound(EEvoSound::Bell, 0.4f, 0.35f); Sound(EEvoSound::Whack, 0.5f, 0.3f); break;
		case EEvent::Ate:
			Moment = TEXT("Ate"); Tell(TEXT("Ate"), Sim.B.Eaten); Sound(EEvoSound::Whack, 1.f, 0.3f); Sound(EEvoSound::Bell, 0.35f, 0.5f); Shake = FMath::Max(Shake, 8.f);
			Pulse(Where, 190.f, FoodColor(Sim.B.Eaten), 6.f, 0.45f); Linger(Where + FVector(0, 0, 130), 130.f, 34, FoodColor(Sim.B.Eaten), 7.f);
			break;
		case EEvent::Serve: Moment = TEXT("Serve"); Tell(TEXT("Serves"), Sim.B.Serving); Sound(EEvoSound::Bell, 0.45f, 1.1f); Pulse(Where, 150.f, FoodColor(Sim.B.Serving), 5.f, 0.35f); break;
		case EEvent::Course:
		{
			const FLinearColor Color = FoodColor(Sim.B.Serving);
			Moment = TEXT("Course"); Sound(EEvoSound::Whack, 0.9f, 0.5f); Sound(EEvoSound::Bell, 0.5f, 0.8f); Shake = FMath::Max(Shake, 9.f); Flash = 0.25f;
			Pulse(Where, 260.f, Color, 6.f, 0.5f); Eruption(Where, 150.f, 14, 80.f, Color, 4.f, true); Fx->Burst(Where + FVector(0, 0, 150), Way, 26, 620.f, 0.9f, 7.f, 0.7f, Color, 9.f);
			if (Sim.B.Serving == static_cast<int32>(Boa::EPrinciple::Water)) { Say(TEXT("Drinks")); } else if (Sim.B.Serving == static_cast<int32>(Boa::EPrinciple::Stillness)) { Say(TEXT("Holds")); }
			break;
		}
		case EEvent::SpitUp:
			Moment = TEXT("SpitUp"); Tell(TEXT("Returned"), Sim.B.Serving); Sound(EEvoSound::Whack, 1.f, 0.7f); Sound(EEvoSound::Clang, 0.5f, 0.6f); Shake = FMath::Max(Shake, 10.f); Flash = 0.25f;
			Fx->Burst(Where + Way * 90.0 + FVector(0, 0, 130), Way, 60, 820.f, 0.7f, 9.f, 0.9f, FoodColor(Sim.B.Serving), 9.f); Fx->Burst(Where + Way * 90.0 + FVector(0, 0, 120), Way, 24, 520.f, 0.9f, 11.f, 1.f, Tables->Palette.Colors[EvoScene::S_Crisp], 0.f);
			break;
		case EEvent::Misfire: Moment = TEXT("Misfire"); Say(TEXT("Misfires")); Sound(EEvoSound::Whack, 0.7f, 0.9f); Fx->Burst(Where + FVector(0, 0, 230), FVector(0, 0, 1), 30, 420.f, 1.f, 9.f, 1.f, Tables->Palette.Colors[EvoScene::S_Ash], 0.f); break;
		case EEvent::Choke: Moment = TEXT("Choke"); Say(TEXT("Chokes")); Sound(EEvoSound::Bell, 0.7f, 0.4f); Flash = 0.4f; Linger(Where + FVector(0, 0, 240), 90.f, 46, Tables->BossColor, 8.f); break;
		case EEvent::Drained: Moment = TEXT("Drained"); Say(TEXT("Drained")); Linger(Where + FVector(0, 0, 100), 60.f, 26, Tables->BossColor, 8.f); break;
		case EEvent::Sign: Moment = TEXT("Sign"); ShowSpell(Sim.Sign(), Where, Way); break;
		case EEvent::Ward: Moment = TEXT("Ward"); Sound(EEvoSound::Clang, 1.f, 1.25f); Flash = 0.25f; Shake = FMath::Max(Shake, 6.f); Pulse(Where, 120.f, Magic, 7.f, 0.35f); Fx->Burst(Where + FVector(0, 0, 115), Way, 24, 560.f, 1.f, 5.f, 0.5f, Magic, 9.f); break;
		case EEvent::Undying: Moment = TEXT("Undying"); Say(TEXT("Undying")); Sound(EEvoSound::Bell, 1.f, 0.5f); Flash = 0.8f; Shake = FMath::Max(Shake, 14.f); Pulse(Where, 380.f, BoaLook::Gold, 7.f, 0.8f); Eruption(Where, 190.f, 22, 110.f, BoaLook::Gold, 4.f, true); ShedAsh(Where, FVector(0, 0, 1), 60, 160.f); break;
		case EEvent::Rewound:
		{
			// The place he died, the place he had been, and a thread of cold light between them
			const FVector Then = BoaLook::At(Sim.P.X, Sim.P.Y); Moment = TEXT("Rewound"); Say(TEXT("Rewound")); Sound(EEvoSound::Bell, 1.f, 1.9f); Sound(EEvoSound::Bell, 0.8f, 0.4f); Flash = 1.f; Shake = FMath::Max(Shake, 9.f); HeroWas = HeroAt = Then; bCameraPlaced = false;
			Pulse(Where, 60.f, BoaLook::Pale, 6.f, 0.5f); Pulse(Then, 300.f, Tables->AuraColor, 7.f, 0.9f); ShedAsh(Where, FVector(0, 0, 1), 60, 120.f);
			for (int32 I = 0; I < 46; ++I) { FRise Bit; Bit.At = FMath::Lerp(Where, Then, I / 45.f) + FMath::VRand() * 16.0 + FVector(0, 0, 90); Bit.Velocity = (Then - Where) * 0.5 + FVector(0, 0, 14); Bit.Age = 0.f; Bit.Life = 0.5f + I * 0.018f; Bit.Size = 2.2f; Bit.Color = Tables->AuraColor; Bit.Glow = 5.f; Rises.Add(Bit); }
			break;
		}
		case EEvent::Echo: Moment = TEXT("Echo"); LowerArms = -1.f; Sound(EEvoSound::Whack, 0.45f, 1.5f); Contact(Sim.C.Body, 0.35f, false); Fx->Burst(Where + FVector(0, 0, 105), Way, 9, 520.f, 0.5f, 4.f, 0.4f, BoaLook::Bright, 8.f); break;
		case EEvent::Charge: Moment = TEXT("Charge"); Sound(EEvoSound::Bell, E.bBig ? 0.9f : 0.45f, E.bBig ? 1.2f : 0.7f); if (E.bBig) { Flash = 0.25f; Pulse(Where, 200.f, BoaLook::Bright, 7.f, 0.4f); } break;
		case EEvent::Gorged: Moment = TEXT("Gorged"); Say(TEXT("Gorged")); Sound(EEvoSound::Wet, 0.8f, 0.5f); Pulse(Where, 90.f, BoaLook::Ember, 6.f); break;
		case EEvent::Perfect: Moment = TEXT("Perfect"); Say(TEXT("Perfect")); Sound(EEvoSound::Bell, 0.45f, 2.9f); Flash = 0.18f; Zoom = 5.f; Pulse(Where, 150.f, BoaLook::Pale, 6.f, 0.4f); break;
		case EEvent::Rally: Fx->Burst(Where + FVector(0, 0, 105), FVector::ZeroVector, 7, 190.f, 1.f, 3.f, 0.5f, BoaLook::Red, 7.f); break;
		case EEvent::Found: Moment = TEXT("Found"); Sound(EEvoSound::Bell, 1.f, 1.8f); Flash = 0.5f; Pulse(Where, 260.f, BoaLook::Pale, 7.f, 0.8f); ShedAsh(Where, FVector(0, 0, 1), 70, 150.f); break;
		case EEvent::Essence: Moment = TEXT("Essence"); Say(TEXT("Essence")); Sound(EEvoSound::Bell, 0.6f, 2.1f); Pulse(Where, 110.f, BoaLook::Ember, 6.f, 0.5f); Linger(Where + FVector(0, 0, 70), 50.f, 30, BoaLook::Ember, 8.f); break;
		// Weapon arts
		case EEvent::NoArt: Say(TEXT("NoArt")); break;
		case EEvent::ArtBeat: Moment = TEXT("ArtBeat"); ShowBeat(Where, Way, E.bBig); break;
		case EEvent::Stance: Moment = TEXT("Stance"); Sound(EEvoSound::Clang, 1.f, 1.2f); Sound(EEvoSound::Bell, 0.5f, 1.8f); Zoom = 5.f; Pulse(Where, 200.f, Tables->SpellColor(Sim.Sign()), 7.f, 0.5f); ShowBeat(Where, Way, true); break;
		// The road
		case EEvent::Braced: Moment = TEXT("Braced"); Say(TEXT("Braced")); Sound(EEvoSound::Steel, 0.9f, 0.6f); Pulse(Where, 170.f, BoaLook::Gold, 6.f, 0.5f); break;
		case EEvent::Deflected: Moment = TEXT("Deflected"); Say(TEXT("Deflected")); Sound(EEvoSound::Clang, 1.f, 0.7f); Shake = FMath::Max(Shake, 7.f); Kick = -12.f; Fx->Burst(Where + FVector(0, 0, 150), -Way, 22, 560.f, 1.f, 5.f, 0.45f, BoaLook::Gold, 10.f); break;
		case EEvent::Shielded: Moment = TEXT("Shielded"); Say(TEXT("Shielded")); Contact(Boa::ESurface::Bronze, 0.8f, E.bBig); Shake = FMath::Max(Shake, 5.f); Kick = -8.f; Fx->Burst(Where + FVector(0, 0, 105), -Way, 12, 420.f, 0.9f, 4.f, 0.4f, BoaLook::Gold, 8.f); break;
		case EEvent::FoeWake: Moment = TEXT("FoeWake"); Sound(E.bBig ? EEvoSound::Bone : EEvoSound::Cloth, 0.7f, E.bBig ? 0.7f : 0.6f); if (E.bBig) { Fx->Burst(Where, FVector(0, 0, 1), 18, 340.f, 0.9f, 8.f, 0.8f, BoaLook::Rock, 0.f); } break;
		case EEvent::FoeDown:
			Moment = TEXT("FoeDown"); Sound(EEvoSound::Whack, 0.7f, 0.5f); Sound(EEvoSound::Bell, E.bBig ? 0.6f : 0.16f, E.bBig ? 1.f : 2.4f); Shake = FMath::Max(Shake, 6.f); Fx->Burst(Where + FVector(0, 0, 100), FVector(0, 0, 0.3), 22, 420.f, 1.f, 9.f, 1.1f, Tables->Palette.Colors[EvoScene::S_Ash], 0.f);
			// What they were holding on to goes to you
			for (int32 I = 0; I < (E.bBig ? 34 : 12); ++I) { FRise Bit; Bit.At = Where + FMath::VRand() * 40.0 + FVector(0, 0, 90); Bit.Age = 0.f; Bit.Life = FMath::FRandRange(0.5f, 1.f); Bit.Velocity = (HeroAt + FVector(0, 0, 110) - Bit.At) / static_cast<double>(Bit.Life); Bit.Size = FMath::FRandRange(1.6f, 3.4f); Bit.Color = BoaLook::Gold; Bit.Glow = 8.f; Rises.Add(Bit); }
			break;
		case EEvent::Alarm: Moment = TEXT("Alarm"); Sound(EEvoSound::Bell, 0.8f, 1.6f); Pulse(Where, 700.f, BoaLook::Gold, 4.f, 0.9f); if (E.bBig) { Say(TEXT("Alarm")); } break;
		case EEvent::Bell: Moment = TEXT("Bell"); BellFor = 0.f; Banner(Tables->Say(TEXT("Bell")), FString(), BoaLook::Gold); Sound(EEvoSound::Bell, 1.f, 0.4f); Sound(EEvoSound::Bell, 1.f, 0.6f); Sound(EEvoSound::Bell, 0.7f, 0.8f); Flash = 0.5f; Shake = FMath::Max(Shake, 18.f); Pulse(Where, 1500.f, BoaLook::Gold, 6.f, 1.8f); Pulse(Where, 900.f, BoaLook::Ember, 5.f, 1.3f); break;
		case EEvent::Lit: Moment = TEXT("Lit"); Banner(Tables->Say(TEXT("Lit")), FString(), BoaLook::Ember); Sound(EEvoSound::Bell, 0.6f, 1.1f); Flash = 0.25f; Pulse(Where, 220.f, BoaLook::Ember, 6.f, 0.8f); Linger(Where + FVector(0, 0, 60), 90.f, 40, BoaLook::Ember, 8.f); break;
		case EEvent::Level: Moment = TEXT("Level"); Sound(EEvoSound::Bell, 0.8f, 1.5f); Flash = 0.25f; Pulse(Where, 180.f, BoaLook::Gold, 7.f, 0.6f); Linger(Where + FVector(0, 0, 90), 60.f, 30, BoaLook::Gold, 8.f); break;
		case EEvent::End: Moment = TEXT("End"); Banner(Tables->Say(TEXT("EndOne")), Tables->Say(TEXT("EndTwo")), BoaLook::Ink); Sound(EEvoSound::Bell, 1.f, 0.5f); Flash = 0.9f; break;
		case EEvent::NoFocus: Say(TEXT("NoFocus")); break;
		case EEvent::NoFlask: Say(TEXT("NoFlask")); break;
		default: break;
		}
		if (Moment) { OnCombatMoment(FName(Moment), Where); }
		bAnswered = false;
	}
	Sim.Events.clear();
}

// ---------- Spells of their own ----------
void ABoaPawn::ShowSpell(const Boa::FSign& Sign, const FVector& Where, const FVector& Way)
{
	const FLinearColor Color = Tables->SpellColor(Sign);
	const FString Look = Tables->SpellLook(Sign);
	const float Scale = static_cast<float>(BoaLook::Scale), Reach = static_cast<float>(Sign.Reach) * Scale, Wide = static_cast<float>(Sign.Width) * Scale;
	const FLinearColor AshColor = Tables->Palette.Colors[EvoScene::S_Ash];
	const auto Sound = [this](EEvoSound Kind, float Volume, float Tone) { Noise(Kind, Volume, Tone * FMath::FRandRange(0.96f, 1.04f)); };
	MessageText = Tables->SpellRow(Sign).Title; MessageAge = 0.f;
	switch (Sign.Kind)
	{
	case Boa::EKind::Leap: Sound(EEvoSound::Whack, 0.6f, 1.2f); ShedAsh(Where, FVector(0, 0, 1), 26, 120.f); Fx->Burst(Where, FVector(0, 0, 0.6), 14, 380.f, 1.f, 8.f, 0.7f, BoaLook::Rock, 0.f); break;
	case Boa::EKind::Spin: Sound(EEvoSound::Steel, 0.7f, 0.7f); Pulse(Where, 90.f, Color, 5.f, 0.35f); if (Look == TEXT("Engine")) { Sound(EEvoSound::Bronze, 0.9f, 0.4f); Fx->Burst(Where + FVector(0, 0, 100), Way, 26, 700.f, 1.f, 5.f, 0.6f, BoaLook::Ember, 10.f); } break;
	case Boa::EKind::Flurry: Sound(EEvoSound::Steel, 0.6f, 1.8f); Pulse(Where, 70.f, Color, 5.f, 0.3f); break;
	case Boa::EKind::Stance: Sound(EEvoSound::Cloth, 0.7f, 0.7f); Pulse(Where, 110.f, Color, 3.f, 0.7f); break;
	case Boa::EKind::Behind: Sound(EEvoSound::Whack, 0.5f, 2.2f); ShedAsh(HeroWas, Way, 70, 40.f); Linger(Where + FVector(0, 0, 95), 60.f, 24, Color, 6.f); break;
	case Boa::EKind::Line: Sound(EEvoSound::Stone, 0.9f, 0.5f); Sound(Look == TEXT("Bronze") ? EEvoSound::Bronze : Look == TEXT("Bone") ? EEvoSound::Bone : EEvoSound::Wet, 0.9f, 0.7f); Shake = FMath::Max(Shake, 8.f); Kick = 12.f; Fx->Burst(Where + Way * 40.0, Way, 16, 520.f, 0.8f, 7.f, 0.7f, BoaLook::Rock, 0.f); break;
	case Boa::EKind::Rain: Sound(EEvoSound::Bell, 0.55f, 1.7f); Pulse(Where, 120.f, Color, 5.f, 0.5f); Linger(Where + FVector(0, 0, 190), 60.f, 26, Color, 8.f); Flash = 0.15f; break;
	case Boa::EKind::Bolt:
		Sound(Look == TEXT("Bell") ? EEvoSound::Bronze : Look == TEXT("Sword") ? EEvoSound::Steel : Look == TEXT("Crystal") ? EEvoSound::Clang : EEvoSound::Whack, 0.8f, Look == TEXT("Bell") ? 0.6f : 1.6f); Kick = -10.f; Shake = FMath::Max(Shake, 4.f);
		Fx->Burst(Where + Way * 55.0 + FVector(0, 0, 118), Way, 18, 760.f, 0.6f, 5.f, 0.4f, Color, 10.f);
		break;
	case Boa::EKind::Burst:
		Sound(EEvoSound::Whack, 1.f, 0.45f); Sound(Look == TEXT("Crystal") ? EEvoSound::Clang : Look == TEXT("Blood") ? EEvoSound::Wet : Look == TEXT("Quake") ? EEvoSound::Stone : EEvoSound::Bell, 0.9f, Look == TEXT("Crystal") ? 1.5f : 0.6f);
		Flash = Look == TEXT("Dark") ? 0.f : 0.4f; Shake = FMath::Max(Shake, Look == TEXT("Quake") ? 17.f : 12.f); Kick = 14.f;
		Pulse(Where, Reach, Color, 6.f); Pulse(Where, Reach * 0.6f, Color, 4.f, 0.6f);
		Eruption(Where, Reach * 0.95f, Look == TEXT("Crystal") ? 40 : 26, Look == TEXT("Crystal") ? 130.f : Look == TEXT("Quake") ? 70.f : 95.f, Look == TEXT("Quake") ? BoaLook::Rock : Color, Look == TEXT("Quake") || Look == TEXT("Dark") ? 0.4f : 4.f, true);
		Fx->Burst(Where + FVector(0, 0, 90), FVector::ZeroVector, 30, 720.f, 1.2f, 6.f, 0.7f, Color, 8.f); Linger(Where + FVector(0, 0, 80), Reach * 0.8f, 34, Color, 5.f);
		break;
	case Boa::EKind::Dash: Sound(EEvoSound::Cloth, 1.f, 0.8f); Sound(EEvoSound::Whack, 0.4f, 1.8f); ShedAsh(Where, Way, 60, static_cast<float>(Sign.Speed * Sign.Time) * Scale); Kick = 16.f; Zoom = -4.f; Pulse(Where, 90.f, Color, 5.f, 0.35f); break;
	case Boa::EKind::Pool: Sound(EEvoSound::Bell, 0.5f, 1.2f); Pulse(Where, Wide * 1.3f, Color, 5.f, 0.7f); Eruption(Where, Wide, 14, 40.f, Color, 3.f, true); Linger(Where + FVector(0, 0, 40), Wide, 34, Color, 6.f); break;
	case Boa::EKind::Cut:
	{
		Sound(EEvoSound::Steel, 1.f, 0.7f); Sound(Look == TEXT("Note") ? EEvoSound::Bell : EEvoSound::Whack, 1.f, Look == TEXT("Note") ? 2.4f : 1.4f); Flash = 0.55f; Shake = FMath::Max(Shake, 12.f); Kick = 24.f; Zoom = 4.f;
		FSlash Slash; Slash.At = Where; Slash.Way = Way; Slash.Length = Reach; Slash.Age = 0.f; Slashes.Add(Slash);
		for (int32 I = 0; I < 9; ++I) { Fx->Burst(Where + Way * (Reach * (I + 0.5f) / 9.f) + FVector(0, 0, 8), FVector(0, 0, 1), 5, 320.f, 0.7f, 6.f, 0.9f, I % 2 ? AshColor : Color, I % 2 ? 0.f : 7.f); }
		break;
	}
	case Boa::EKind::Ward: Sound(EEvoSound::Clang, 0.5f, 1.4f); Sound(EEvoSound::Bell, 0.3f, 1.9f); Pulse(Where, 110.f, Color, 6.f, 0.5f); Linger(Where + FVector(0, 0, 90), 70.f, 24, Color, 7.f); break;
	case Boa::EKind::Fury: Sound(EEvoSound::Bell, 0.7f, 0.8f); Sound(EEvoSound::Whack, 0.9f, 0.5f); Shake = FMath::Max(Shake, 7.f); Flash = 0.3f; Pulse(Where, 200.f, Color, 6.f, 0.5f); Eruption(Where, 120.f, 14, 70.f, Color, 4.f, true); Linger(Where + FVector(0, 0, 90), 80.f, 40, Color, 8.f); break;
	case Boa::EKind::Hook: Sound(EEvoSound::Steel, 0.9f, 0.8f); Sound(EEvoSound::Whack, 0.6f, 1.6f); Kick = 12.f; HookFor = 0.42f; Fx->Burst(Where + Way * 60.0 + FVector(0, 0, 115), Way, 14, 900.f, 0.3f, 4.f, 0.35f, Color, 9.f); break;
	}
}

// What their spells and their own nature keep around them: wards, fury, a hook's line, a held charge, a hunt
void ABoaPawn::ShowSigns(float Dt)
{
	const Boa::FPlayer& P = Sim.P;
	const EvoScene::FV3 Feet = BoaLook::Scene(HeroAt);
	const auto Known = [this](Boa::EKind Kind) { for (const Boa::FSign& S : Sim.C.Signs) { if (S.Kind == Kind) { return &S; } } return static_cast<const Boa::FSign*>(nullptr); };
	if (P.Wards > 0 && P.Ward > 0.0)
	{
		if (const Boa::FSign* S = Known(Boa::EKind::Ward))
		{
			// One plate of light for each blow it will turn
			const int32 Plates = P.Wards * 3; const float Fade = FMath::Min(1.f, static_cast<float>(P.Ward));
			for (int32 I = 0; I < Plates; ++I)
			{
				const float A = Clock * 1.6f + I * UE_TWO_PI / Plates; EvoScene::FV3 At = Feet, Size; At.X += FMath::Cos(A) * 58.f; At.Y += FMath::Sin(A) * 58.f; At.Z = 96.f + 6.f * FMath::Sin(Clock * 2.f + I);
				Size.X = 1.4f; Size.Y = 9.f * Fade; Size.Z = 30.f * Fade; EvoScene::FTurn Turn; Turn.Yaw = BoaLook::Deg(A);
				Fx->Batch(Tables->SpellColor(*S), 3.5f).Gem(At, Size, Turn);
			}
		}
	}
	if (P.Fury > 0.0) { if (const Boa::FSign* S = Known(Boa::EKind::Fury)) { EvoScene::AddAura(Fx->Batch(Tables->SpellColor(*S), 6.f), 2, Feet, 16, Clock); } }
	HookFor = FMath::Max(0.f, HookFor - Dt);
	if (HookFor > 0.f || P.bPulling)
	{
		EvoScene::FV3 Base, Tip; Hero->GetBlade(Base, Tip);
		const float Out = FMath::Min(1.f, (0.42f - HookFor) / 0.09f);
		const FVector From(Tip.X, Tip.Y, Tip.Z), To = FMath::Lerp(From, P.bPulling || P.bHitBoss ? LockedAt() + FVector(0, 0, 120) : HeroAt + FVector(FMath::Cos(P.Face), FMath::Sin(P.Face), 0) * 560.0 + FVector(0, 0, 100), Out);
		const FString Look = Tables->SpellLook(*Known(Boa::EKind::Hook)); const bool bChain = Look == TEXT("Chain"); constexpr int32 Links = 22;
		for (int32 I = 0; I < Links; ++I)
		{
			const float K = (I + 0.5f) / Links; FVector At = FMath::Lerp(From, To, K); At.Z -= FMath::Sin(K * UE_PI) * 14.f;
			EvoScene::FTurn Turn; Turn.Yaw = BoaLook::Deg(FMath::Atan2(To.Y - From.Y, To.X - From.X)); Turn.Roll = I % 2 ? 90.f : 0.f; EvoScene::FV3 Size; Size.X = static_cast<float>((To - From).Size()) / Links * 0.62f; Size.Y = bChain ? 4.f : 1.8f; Size.Z = 1.8f;
			Fx->Batch(Tables->Palette.Colors[bChain ? EvoScene::S_Steel : EvoScene::S_Leather], 0.f).Gem(BoaLook::Scene(At), Size, Turn);
		}
	}
	if (P.Charge > 0.0)
	{
		// The longer it is held, the more of the room it drinks
		const float K = static_cast<float>(Sim.Charged()); EvoScene::FV3 Base, Tip; Hero->GetBlade(Base, Tip);
		Ring(HeroAt, 40.f + 120.f * K, 4.f + 8.f * K, K >= 1.f ? BoaLook::Bright : BoaLook::Ember, 2.f + 5.f * K); Shake = FMath::Max(Shake, 2.5f * K);
		if (Dt > 0.f) { FRise Bit; const float A = FMath::FRandRange(0.f, UE_TWO_PI), R = 90.f + 60.f * K; Bit.At = HeroAt + FVector(FMath::Cos(A) * R, FMath::Sin(A) * R, 20); Bit.Life = 0.35f; Bit.Age = 0.f; Bit.Velocity = (FVector(Tip.X, Tip.Y, Tip.Z) - Bit.At) / 0.35; Bit.Size = 2.f + 2.f * K; Bit.Color = BoaLook::Ember; Bit.Glow = 8.f; Rises.Add(Bit); }
	}
	if (P.Gorge > 0.0) { Ring(HeroAt, 46.f, 3.f + 9.f * static_cast<float>(P.Gorge / FMath::Max(1.0, Sim.C.T.GorgeMost)), BoaLook::Ember, 3.f); }
	if (P.Counter > 0.0) { Ring(HeroAt, 52.f + 4.f * FMath::Sin(Clock * 12.f), 5.f, BoaLook::Gold, 4.f); }
	for (int32 I = 0; I < P.Pack; ++I)
	{
		const float A = -Clock * 2.6f + I * UE_TWO_PI / 6.f; EvoScene::FV3 At = Feet, Size; At.X += FMath::Cos(A) * 44.f; At.Y += FMath::Sin(A) * 44.f; At.Z = 10.f; Size.X = 7.f; Size.Y = 2.f; Size.Z = 3.f;
		EvoScene::FTurn Turn; Turn.Yaw = BoaLook::Deg(A) + 90.f; Fx->Batch(BoaLook::Ember, 5.f).Gem(At, Size, Turn);
	}
}

// Someone the bell has not finished forgetting: a low light by the wall, and a shape that will not hold still
void ABoaPawn::ShowSoul()
{
	if (!Sim.bSoul) { return; }
	const FVector At = BoaLook::At(Sim.SoulX, Sim.SoulY); const float Beat = 0.5f + 0.5f * FMath::Sin(Clock * 1.7f);
	Ring(At, 34.f + 5.f * Beat, 3.f, BoaLook::Pale, 1.5f + 1.5f * Beat); EvoScene::AddAura(Fx->Batch(BoaLook::Pale, 3.f + 2.f * Beat), 2, BoaLook::Scene(At), 14, Clock * 0.6f);
	if (FMath::FRandRange(0.f, 1.f) < 0.3f) { Linger(At + FVector(0, 0, 80), 46.f, 1, Tables->Palette.Colors[EvoScene::S_Ash], 0.f); }
}

// ---------- Bodies ----------
// Where the weight is, where the free hand goes, and how far the shoulders turn. Everything eases, nothing snaps.
void ABoaPawn::StandUp(float Dt)
{
	using Boa::EPlayer;
	const Boa::FPlayer& P = Sim.P;
	EvoScene::FStance Want; Want.bOn = true;
	const float T = static_cast<float>(P.T); float Rate = 13.f, Flying = 0.f;
	const FVector2D Going(P.VX, P.VY);
	if (Going.Size() > 20.0) { Want.Along = static_cast<float>(Boa::AngleBetween(P.Face, FMath::Atan2(P.VY, P.VX))); }
	Want.Sprint = P.bSprint ? 1.f : 0.f;
	const auto Hand = [&Want](float Pitch, float YawTo, float Roll, float Elbow, float Share) { Want.Off.Pitch = Pitch; Want.Off.Yaw = YawTo; Want.Off.Roll = Roll; Want.Elbow = Elbow; Want.OffShare = Share; };
	switch (P.State)
	{
	case EPlayer::Light: case EPlayer::Heavy:
	{
		const bool bHeavy = P.State == EPlayer::Heavy; const FBoaMovesRow& M = Tables->Moves[bHeavy ? 3 : P.Chain];
		const float Wind = static_cast<float>(M.WindUp), Active = static_cast<float>(M.Active), Deep = bHeavy ? 1.f : Sim.Move().bBig ? 0.85f : 0.55f, From = FMath::Clamp(BoaLook::Deg(M.SweepStart) * 0.32f, -34.f, 34.f), To = FMath::Clamp(BoaLook::Deg(M.SweepEnd) * 0.32f, -34.f, 34.f);
		Flying = 1.f; Rate = 34.f;
		if (T < Wind) { const float K = BoaLook::InOut(T / Wind); Want.Lunge = -Deep * K; Want.Twist = From * K * (1.f + 0.5f * static_cast<float>(Sim.Charged())); Want.Pull = 9.f + (M.Thrust > 8.f ? 70.f : 34.f) * K; Hand(58.f, 18.f, 10.f, 35.f, 0.9f * K); }
		else
		{
			const float After = FMath::Clamp((T - Wind - Active) / FMath::Max(0.01f, static_cast<float>(M.Recover)), 0.f, 1.f), Hold = 1.f - BoaLook::InOut(After);
			Want.Lunge = Deep * Hold; Want.Twist = To * Hold; Want.Pull = 9.f * After; Hand(-46.f, -14.f, 26.f, 22.f, 0.9f * Hold); Rate = After > 0.f ? 16.f : 60.f;
		}
		break;
	}
	case EPlayer::Block: Want.Crouch = 0.8f; Want.Twist = -14.f; Want.Pull = 62.f; Hand(62.f, 34.f, -6.f, 78.f, 1.f); Rate = 26.f; break;
	case EPlayer::Heal: Want.Crouch = 0.25f; Hand(96.f, 26.f, -8.f, 112.f, BoaLook::InOut(T / 0.25f)); break;
	case EPlayer::Cast:
	{
		const float At = FMath::Max(0.05f, static_cast<float>(Sim.CastAt())); const bool bGone = T > At; Flying = P.bShot ? 0.f : 1.f; Rate = 26.f;
		if (P.bShot) { Want.Twist = 22.f; Want.Lunge = bGone ? 0.35f : 0.f; Hand(88.f, 4.f, 0.f, bGone ? 24.f : 4.f, 1.f); break; }
		if (IsArt()) { const FArtPose A = ArtPose(); Want.Lunge = A.Lunge; Want.Twist = A.Twist; Want.Pull = A.Pull; Want.Crouch = A.Crouch; Rate = A.Rate; Flying = Sim.Sign().Kind == Boa::EKind::Stance ? 0.f : 1.f; Hand(A.OffPitch, 0.f, A.OffRoll, 26.f, A.OffShare); break; }
		const Boa::EKind Kind = P.Art == Boa::EArt::Sign ? Sim.Sign().Kind : Boa::EKind::Bolt;
		if (Kind == Boa::EKind::Ward) { Want.Crouch = 0.5f; Hand(70.f, 30.f, -4.f, 60.f, 1.f); }
		else if (Kind == Boa::EKind::Fury) { Want.Crouch = bGone ? 0.1f : 0.9f; Hand(bGone ? 120.f : 20.f, 0.f, bGone ? 44.f : 10.f, 30.f, 1.f); }
		else if (Kind == Boa::EKind::Burst || Kind == Boa::EKind::Pool || Kind == Boa::EKind::Line) { Want.Lunge = bGone ? 0.8f : -0.6f; Hand(bGone ? 24.f : 128.f, 10.f, 24.f, 20.f, 1.f); }
		else if (Kind == Boa::EKind::Dash || Kind == Boa::EKind::Hook) { Want.Lunge = bGone ? 1.f : -0.7f; Want.Twist = bGone ? -24.f : 26.f; Hand(bGone ? -50.f : 60.f, 0.f, 24.f, 20.f, 1.f); }
		else { Want.Lunge = bGone ? 0.5f : -0.4f; Want.Twist = bGone ? -16.f : 18.f; Hand(bGone ? 92.f : 122.f, 4.f, 10.f, bGone ? 6.f : 64.f, 1.f); }
		break;
	}
	case EPlayer::Hurt: Want.Crouch = 0.5f; Want.Twist = 22.f; Hand(58.f, 10.f, 46.f, 48.f, 1.f); Rate = 34.f; break;
	case EPlayer::GuardBreak: Want.Crouch = 0.6f; Want.Twist = 30.f; Hand(110.f, 0.f, 58.f, 26.f, 1.f); Rate = 34.f; break;
	default: break;
	}
	const float K = BoaLook::Near(Rate, Dt), Slow = BoaLook::Near(12.f, Dt);
	const auto Ease = [](float& V, float To, float Share) { V = FMath::Lerp(V, To, Share); };
	Stand.bOn = true; Stand.Along += static_cast<float>(Boa::AngleBetween(Stand.Along, Want.Along)) * Slow; Ease(Stand.Sprint, Want.Sprint, Slow); Ease(Stand.Crouch, Want.Crouch, K); Ease(Stand.Lunge, Want.Lunge, K); Ease(Stand.Twist, Want.Twist, K); Ease(Stand.Pull, Want.Pull, K);
	if (Want.OffShare > 0.f) { Ease(Stand.Off.Pitch, Want.Off.Pitch, K); Ease(Stand.Off.Yaw, Want.Off.Yaw, K); Ease(Stand.Off.Roll, Want.Off.Roll, K); Ease(Stand.Elbow, Want.Elbow, K); }
	Ease(Stand.OffShare, Want.OffShare, K);
	Stand.bSecond = Sim.C.Trait == Boa::ETrait::Echo; LowerArms = P.Echo > 0.0 ? FMath::Lerp(LowerArms, 1.f, BoaLook::Near(40.f, Dt)) : FMath::Lerp(LowerArms, 0.f, BoaLook::Near(6.f, Dt)); Stand.Second = LowerArms;
	Hero->Stance = Stand; Ease(Hero->Fly, Flying, BoaLook::Near(Flying > 0.f ? 22.f : 7.f, Dt));
}

void ABoaPawn::ShowHero(float Dt)
{
	if (Tables->Gait.Hover > 0.f && Sim.P.State != Boa::EPlayer::Dead)
	{
		// The ground under someone who floats ripples like water
		for (int32 I = 0; I < 2; ++I) { const float K = FMath::Frac(Clock * 0.45f + I * 0.5f); Ring(HeroAt, 12.f + 40.f * K, 1.6f * (1.f - K) + 0.2f, Tables->PowerColor(Boa::EPrinciple::Water), 1.1f * (1.f - K)); }
	}
	const Boa::FPlayer& P = Sim.P;
	const float T = static_cast<float>(P.T);
	const float RestYaw = Tables->Weapon.RestYaw, RestPitch = Tables->Weapon.RestPitch;
	float WantYaw = RestYaw, WantPitch = RestPitch, Thrust = 0.f, Lean = 0.f, Spin = 0.f, Rate = 14.f;
	const bool bSwing = P.State == Boa::EPlayer::Light || P.State == Boa::EPlayer::Heavy, bArt = IsArt();
	// The arts are animated in Blender. The older pose only stands in for one that has not been made yet
	EvoScene::FActCue& Act = Hero->Act; Act.bOn = bArt;
	if (bArt) { Act.Name = Sim.Sign().Name; if (Sim.Sign().Kind == Boa::EKind::Stance && P.bHitBoss) { Act.Name += "Hit"; } Act.T = T; Act.bOn = EvoScene::HasAct(Act.Name); }
	FArtPose Art = bArt ? ArtPose() : FArtPose(); if (Act.bOn) { Art = FArtPose(); Art.Yaw = RestYaw; Art.Pitch = RestPitch; }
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
	case Boa::EPlayer::Roll: Rate = 30.f; break;	// the body is posed by DodgePose
	case Boa::EPlayer::Cast:
	{
		if (bArt) { WantYaw = Art.Yaw; WantPitch = Art.Pitch; Lean = Art.Lean; Rate = Art.Rate; break; }
		if (IsGale()) { WantYaw = 109.f; WantPitch = 0.f; Lean = T < static_cast<float>(Sim.C.T.GaleDash) ? -34.f : -8.f; Rate = 40.f; break; }
		const bool bGone = T > static_cast<float>(Sim.CastAt());
		// One Cut is drawn far back, then swept straight through
		if (Sim.Casting(Boa::EPrinciple::Essentialism)) { WantYaw = bGone ? -86.f : 126.f; WantPitch = bGone ? 0.f : 11.f; Lean = bGone ? -16.f : 7.f; Rate = bGone ? 60.f : 16.f; break; }
		WantYaw = P.bShot ? 5.f : 20.f; WantPitch = bGone ? (P.bShot ? 0.f : 12.f) : (P.bShot ? 30.f : 75.f); Lean = bGone ? -8.f : 5.f; Rate = 24.f;
		break;
	}
	case Boa::EPlayer::Heal: WantYaw = 70.f; WantPitch = -60.f; Lean = 9.f; break;
	case Boa::EPlayer::Hurt: Lean = 20.f; Rate = 30.f; break;
	case Boa::EPlayer::GuardBreak: WantYaw = 110.f; WantPitch = 20.f; Lean = 24.f; Rate = 30.f; break;
	case Boa::EPlayer::Dead: Lean = Hero->IsJointed() ? -86.f * BoaLook::Out(T / 0.9f) : 0.f; WantPitch = -70.f; Rate = 6.f; break;
	default: Lean = P.bSprint ? -14.f : P.bMoving ? -5.f : 0.f; break;
	}
	const float K = BoaLook::Near(Rate, Dt);
	HeroYaw = FMath::Lerp(HeroYaw, WantYaw, K); HeroPitch = FMath::Lerp(HeroPitch, WantPitch, K); HeroLean = P.State == Boa::EPlayer::Dead ? Lean : FMath::Lerp(HeroLean, Lean, K);
	const float Face = BoaLook::Deg(P.Face);
	const FVector Forward(FMath::Cos(P.Face), FMath::Sin(P.Face), 0.0);
	const bool bWind = Sim.Has(Boa::EPrinciple::Wind);
	EvoScene::FDodgeCue& Leap = Hero->Dodge;
	const float WasAt = Leap.bOn ? Leap.K : 0.f;
	Leap.bOn = P.State == Boa::EPlayer::Roll;
	if (Leap.bOn)
	{
		Leap.Class = TCHAR_TO_UTF8(*Tables->HeroRow.ToString()); Leap.Way = static_cast<int>(P.Way); Leap.bMirror = P.Dodged % 2 == 0;
		Leap.K = FMath::Clamp(T / static_cast<float>(Sim.C.Dodges[Leap.Way].Time), 0.f, 1.f);
		DodgeTrail(Leap.K, WasAt, Dt);
	}
	if (P.State == Boa::EPlayer::Dead && !Hero->IsJointed()) { Leap.bOn = true; Leap.Class = "Any"; Leap.Way = 5; Leap.bMirror = false; Leap.K = FMath::Clamp(T / 1.15f, 0.f, 1.f); }
	StandUp(Dt);
	if (P.Inside > 0.0)
	{
		// On hands and knees into the bell, then standing, reaching up at its heart
		const float In = FMath::Clamp(static_cast<float>(P.Inside / (Sim.C.T.FloodCrawl * 1.4)), 0.f, 1.f), Hit = FMath::Clamp(static_cast<float>(P.Knock) / 0.4f, 0.f, 1.f);
		Leap.bOn = true; Leap.Class = "Any"; Leap.Way = 4; Leap.bMirror = false; Leap.K = In;
		HeroYaw = RestYaw * 0.6f; HeroPitch = Hit < 1.f ? FMath::Lerp(118.f, 30.f, BoaLook::Out(Hit)) : FMath::Lerp(HeroPitch, 30.f, K);
	}
	if (Hero->IsJointed())
	{
		EvoScene::FCue& Cue = Hero->Cue;
		Cue = EvoScene::FCue(); Cue.T = T;
		switch (P.State)
		{
		case Boa::EPlayer::Light: case Boa::EPlayer::Heavy:
		{
			static const char* const Names[] = { "Light1", "Light2", "Light3", "Heavy" };
			const int32 Which = P.State == Boa::EPlayer::Heavy ? 3 : P.Chain;
			const FBoaMovesRow& M = Tables->Moves[Which];
			Cue.Clip = Names[Which]; Cue.WindUp = static_cast<float>(M.WindUp); Cue.Active = static_cast<float>(M.Active); Cue.Recover = static_cast<float>(M.Recover);
			Cue.Reach = static_cast<float>(Sim.Move().Reach * BoaLook::Scale); Cue.bRope = true;
			break;
		}
		case Boa::EPlayer::Cast: if (Act.bOn) { Cue.Clip = "Cast"; Cue.WindUp = static_cast<float>(Sim.Sign().CastAt); Cue.Active = static_cast<float>(Sim.Sign().Time); Cue.Recover = 0.3f; Cue.Reach = static_cast<float>(Sim.Sign().Reach * BoaLook::Scale); Cue.bRope = true; break; }
			if (bArt) { const FBoaMovesRow& M = Tables->Moves[P.Beat % 3]; static const char* const Rounds[] = { "Light1", "Light2", "Light3" }; Cue.Clip = Rounds[P.Beat % 3]; Cue.WindUp = static_cast<float>(M.WindUp); Cue.Active = static_cast<float>(M.Active); Cue.Recover = static_cast<float>(M.Recover); Cue.T = T < static_cast<float>(Sim.CastAt()) ? T : Cue.WindUp + FMath::Fmod(T, Cue.Active + 0.1f); Cue.Reach = static_cast<float>(Sim.Sign().Reach * BoaLook::Scale); Cue.bRope = true; break; }
			Cue.Clip = "Cast"; Cue.WindUp = FMath::Max(0.05f, static_cast<float>(Sim.CastAt())); Cue.Active = 0.12f; Cue.Recover = 0.3f; Cue.Reach = 150.f; Cue.bRope = true; break;
		case Boa::EPlayer::Block: case Boa::EPlayer::Roll: Cue.Clip = "Guard"; break;
		case Boa::EPlayer::Heal: Cue.Clip = "Drink"; break;
		case Boa::EPlayer::Hurt: case Boa::EPlayer::GuardBreak: case Boa::EPlayer::Dead: Cue.Clip = "Hurt"; Cue.bRope = P.State == Boa::EPlayer::Dead; break;
		default: Cue.T = 0.f; break;
		}
		// Left alone for a while, they go through the whole filmed routine
		StillFor = P.State == Boa::EPlayer::Idle && !P.bMoving ? StillFor + Dt : 0.f;
		const float Routine = StillFor - 8.f;
		if (Routine > 0.f) { Cue.Clip = "Routine"; Cue.T = FMath::Fmod(Routine, 91.f); }
	}
	// The wind never lets go of whoever carries it, even when they stand still
	Hero->Animate(HeroAt + Forward * Thrust + FVector(0, 0, Art.Air), Face + Art.Turn, HeroYaw, HeroPitch, HeroLean, Spin, Tables->Look.CloakTrail, Dt, 0.f, bWind ? 17.f + 9.f * FMath::Sin(Clock * 1.9f) + 5.f * FMath::Sin(Clock * 5.3f) : 0.f);
	if (bWind && Dt > 0.f && P.State != Boa::EPlayer::Dead && FMath::FRandRange(0.f, 1.f) < Dt * (IsGale() ? 90.f : 7.f + static_cast<float>(FVector2D(P.VX, P.VY).Size()) * 0.05f))
	{
		FRise Edge;
		Edge.At = HeroAt - Forward * 16.0 + FMath::VRand() * 18.0 + FVector(0, 0, FMath::FRandRange(20.f, 165.f));
		Edge.Velocity = Forward * -FMath::FRandRange(40.f, 130.f) + FVector(0, 0, FMath::FRandRange(-10.f, 24.f));
		Edge.Age = 0.f; Edge.Life = FMath::FRandRange(0.5f, 1.2f); Edge.Size = FMath::FRandRange(1.f, 2.4f);
		Edge.Color = Tables->Palette.Colors[EvoScene::S_Ash]; Edge.Glow = 0.f;
		Rises.Add(Edge);
	}
	// The air they carry with them, from DT_BoaAuras
	if (const auto& Air = Tables->Aura; Dt > 0.f && P.State != Boa::EPlayer::Dead && FMath::FRandRange(0.f, 1.f) < Dt * Air.Rate)
	{
		FRise Bit; const float A = FMath::FRandRange(0.f, UE_TWO_PI), Out = Air.Wide * FMath::Sqrt(FMath::FRandRange(0.05f, 1.f));
		Bit.At = HeroAt + FVector(FMath::Cos(A) * Out, FMath::Sin(A) * Out, FMath::FRandRange(Air.Low, Air.High));
		Bit.Velocity = Forward * Air.Drift + FVector(FMath::FRandRange(-5.f, 5.f), FMath::FRandRange(-5.f, 5.f), Air.Rise * FMath::FRandRange(0.7f, 1.3f));
		Bit.Age = 0.f; Bit.Life = Air.Life * FMath::FRandRange(0.7f, 1.3f); Bit.Size = Air.Size * FMath::FRandRange(0.6f, 1.3f); Bit.Color = Tables->AuraColor; Bit.Glow = Air.Glow;
		Rises.Add(Bit);
	}
	HeroFlash = FMath::Max(0.f, HeroFlash - Dt);
	Hero->SetTint(BoaLook::Red, HeroFlash > 0.f ? 0.75f : 0.f);
	Hero->SetBlade(P.Riposte > 0.0 ? BoaLook::Gold : P.Slip > 0.0 ? BoaLook::Pale : P.Breath > 0.0 || IsGale() ? Magic : Tables->Palette.Colors[EvoScene::S_Shard], P.Riposte > 0.0 || P.Slip > 0.0 || P.Breath > 0.0 || IsGale() ? 5.f : Tables->Palette.Glow[EvoScene::S_Shard]);
	Crumble(*Hero, HeroAt, static_cast<float>(P.HP / Sim.MaxHP()), HeroFlash, 34.f, 150.f, Dt);
	if (HeroCustom) { HeroCustom->SetActorLocationAndRotation(HeroAt, FRotator(0, Face, 0)); }

	// Slash trail
	for (int32 I = Trail.Num() - 1; I >= 0; --I) { Trail[I].Age += Dt; if (Trail[I].Age > Tables->Look.TrailTime) { Trail.RemoveAt(I); } }
	const Boa::FMove& M = Sim.Move();
	if (bSwing && T > M.WindUp - 0.03 && T < M.WindUp + M.Active + 0.05 && Dt > 0.f) { FTrail Point; Hero->GetBlade(Point.Base, Point.Tip); Point.Age = 0.f; Trail.Add(Point); }
	else if (ArtCuts() && Dt > 0.f) { FTrail Point; Hero->GetBlade(Point.Base, Point.Tip); Point.Age = 0.f; Trail.Add(Point); }
	else if (!bSwing && !bArt) { Trail.Reset(); }
	// Bright along the edge the tip cuts, thinning toward the hand, and gone as it ages
	const FLinearColor Edge = P.Riposte > 0.0 ? BoaLook::Gold : bArt ? Tables->SpellColor(Sim.Sign()) : M.bBig ? BoaLook::Bright : BoaLook::Pale;
	const float Most = bArt ? 7.f : M.bBig ? 6.f : 4.f, From[4] = { 0.3f, 0.66f, 0.9f, 1.f }, Share[3] = { 0.06f, 0.22f, 1.f };
	for (int32 I = 1; I < Trail.Num(); ++I)
	{
		const float A = Trail[I - 1].Age / Tables->Look.TrailTime, B = Trail[I].Age / Tables->Look.TrailTime, Left = FMath::Max(0.f, 1.f - 0.5f * (A + B)), Step = 0.25f * FMath::CeilToFloat(4.f * Left * Left);
		if (Step <= 0.f) { continue; }
		const auto Old = Trail[I - 1].Tip - Trail[I - 1].Base, New = Trail[I].Tip - Trail[I].Base;
		for (int32 Band = 0; Band < 3; ++Band)
		{
			Fx->Batch(Edge, Most * Step * Share[Band]).Ribbon(Trail[I - 1].Base + Old * From[Band], Trail[I - 1].Base + Old * From[Band + 1], Trail[I].Base + New * From[Band], Trail[I].Base + New * From[Band + 1]);
		}
	}

}

void ABoaPawn::ShowBoss(float Dt)
{
	const Boa::FBoss& B = Sim.B;
	const float T = static_cast<float>(B.T);
	if (Sim.C.Foe == Boa::EFoe::Jailer)
	{
		if (!B.bAlive) { BossDeadFor += Dt; }
		const bool bThere = B.bAlive || BossDeadFor < 5.5f; Foe->SetActorHiddenInGame(!bThere || FoeCustom != nullptr); if (!Warden.bPlaced) { Warden.At = BossAt; Warden.bPlaced = true; }
		if (BossFlash > 0.f) { Warden.Flash = BossFlash; Warden.bHeavy = bBossFlashHeavy; } BossFlash = 0.f;
		Foe->Gait = EvoScene::FGait(); Foe->Gait.Stride = 21.f; Foe->Gait.Knee = 34.f; Foe->Gait.Bob = 5.f; Foe->Gait.Sway = 5.f; Foe->Gait.Lean = -5.f; Foe->Gait.Cadence = 0.52f;
		ShowFigure(Warden, *Foe, B, B.bAlive ? Sim.Strike() : nullptr, Sim.Strike() ? FMath::Max(0.05f, static_cast<float>(Sim.StrikeWindUp())) : 1.f, BossAt, FName(TEXT("Jailer")), Dt);
		if (FoeCustom) { FoeCustom->SetActorLocationAndRotation(BossAt, FRotator(0, BoaLook::Deg(B.Face), 0)); FoeCustom->SetActorHiddenInGame(!bThere); }
		return;
	}
	float Swing = 69.f + 6.f * FMath::Sin(Clock * 2.f), Lift = -9.f, Reach = 190.f, Lean = 0.f, Twist = 0.f, Air = 0.f;
	const bool bVesna = Sim.C.Foe == Boa::EFoe::Vesna, bSaint = Sim.C.Foe == Boa::EFoe::Corvane, bGlut = Sim.C.Foe == Boa::EFoe::Oracle;
	float Grip = -1000.f, Roll = 180.f;	// Corvane leans on his scythe as a crozier unless a blow says otherwise
	if (bVesna) { Swing = 40.f + 4.f * FMath::Sin(Clock * 2.f); Lift = -28.f; Reach = -24.f; }	// Reach is how high the lamp is raised
	if (bSaint) { Swing = 24.f + 3.f * FMath::Sin(Clock * 1.4f); Lift = -52.f; Reach = -34.f + 4.f * FMath::Sin(Clock * 1.1f); }	// Reach is how high the censer is held
	if (bGlut) { Swing = 26.f + 4.f * FMath::Sin(Clock * 1.7f); Lift = -34.f + 3.f * FMath::Sin(Clock * 2.1f); Reach = -30.f + 5.f * FMath::Sin(Clock * 1.3f); }	// Reach is how high the fork is held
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
		else if (S->Pose == "Cut")
		{
			// A quick flat cut from one hip to the other. The body follows the hand.
			Swing = bOn ? FMath::Lerp(98.f, -80.f, BoaLook::Out(A)) * Side : FMath::Lerp(40.f, 98.f * Side, BoaLook::InOut(W * 1.3f));
			Lift = bOn ? 3.f : 17.f; Twist = (bOn ? FMath::Lerp(26.f, -29.f, A) : 26.f * W) * Side; Lean = bOn ? -13.f : 3.f; Reach = bOn ? -46.f : -8.f;
		}
		else if (S->Pose == "Stab") { Swing = bOn ? 2.f : 43.f; Lift = bOn ? 0.f : 7.f; Twist = bOn ? -20.f : 28.f * W; Lean = bOn ? -25.f : 8.f * W; Reach = bOn ? -60.f : 6.f; }
		else if (S->Pose == "Whirl") { Twist = bOn ? A * 360.f : -52.f * W; Swing = 86.f; Lift = 0.f; Reach = 62.f; }
		else if (S->Pose == "Reap")
		{
			Swing = (bOn ? FMath::Lerp(128.f, -103.f, BoaLook::Out(A)) : FMath::Lerp(28.f, 128.f, BoaLook::InOut(W * 1.25f))) * Side; Lift = bOn ? -25.f : -6.f; Grip = 0.f; Roll = S->Side > 0 ? 0.f : 180.f;
			Twist = (bOn ? FMath::Lerp(-23.f, 26.f, A) : -23.f * W) * -Side; Lean = bOn ? -13.f : 7.f * W; Reach = -52.f;
		}
		else if (S->Pose == "Club" || S->Pose == "Helping")
		{
			// The whole bird turns behind the leg he swings
			const bool bQuick = S->Pose == "Helping"; const float Far = bQuick ? 84.f : 124.f;
			Swing = (bOn ? FMath::Lerp(Far, -Far * 0.8f, BoaLook::Out(A)) : FMath::Lerp(26.f, Far, BoaLook::InOut(W * 1.3f))) * Side; Lift = bOn ? -20.f : 16.f; Grip = 0.f;
			Twist = (bOn ? FMath::Lerp(-30.f, 34.f, A) : -30.f * W) * -Side; Lean = bOn ? -14.f : 8.f * W; Reach = bOn ? -46.f : 6.f;
		}
		else if (S->Pose == "Flop") { if (Left < 0.55f && !bOn) { Air = 1.15f * FMath::Sin((0.55f - Left) / 0.55f * UE_PI); } Swing = 72.f; Lift = bOn ? -30.f : 24.f + 46.f * W; Reach = bOn ? -30.f : 24.f + 46.f * W; Lean = bOn ? -30.f : Left < 0.3f ? -24.f : 13.f * W; Grip = 20.f; }
		else if (S->Pose == "Snatch") { Swing = 70.f; Lift = -20.f; Reach = bOn ? -2.f : FMath::Lerp(-30.f, 34.f, BoaLook::InOut(W * 1.3f)); Lean = bOn ? -26.f : 13.f * W; Twist = bOn ? 26.f : -30.f * W; }
		else if (S->Pose == "Carve") { Swing = 10.f; Lift = bOn ? FMath::Lerp(98.f, -34.f, BoaLook::Out(A)) : FMath::Lerp(-30.f, 98.f, BoaLook::InOut(W * 1.3f)); Grip = 0.f; Lean = bOn ? -25.f : 14.f * W; Reach = bOn ? -40.f : 40.f * W; }
		else if (S->Pose == "Course") { Swing = 58.f; Lift = bOn ? -12.f : 62.f * BoaLook::InOut(W); Reach = bOn ? -8.f : 62.f * BoaLook::InOut(W); Lean = bOn ? -20.f : 15.f * W; Grip = 40.f; }
		else if (S->Pose == "Grasp") { Swing = 96.f; Lift = -36.f; Reach = bOn ? -3.f : FMath::Lerp(-34.f, 58.f, BoaLook::InOut(W)); Lean = bOn ? -22.f : 8.f * W; Twist = bOn ? 18.f : -16.f * W; }
		else if (S->Pose == "Plant") { Swing = 6.f; Lift = bOn ? -62.f : FMath::Lerp(-52.f, 38.f, BoaLook::InOut(W)); Lean = bOn ? -16.f : 7.f * W; Reach = bOn ? -50.f : -10.f; }
		else if (S->Pose == "Hurl") { Swing = bOn ? -34.f : FMath::Lerp(28.f, 126.f, BoaLook::InOut(W)); Lift = 12.f; Grip = 0.f; Roll = 0.f; Lean = bOn ? -14.f : 10.f * W; Twist = bOn ? -23.f : 32.f * W; }
		else { Twist = bOn ? A * 360.f : -29.f * W; Swing = 86.f; Reach = 110.f; }
	}
	else if (B.State == Boa::EBoss::Bait) { Swing = -8.f; Lift = 62.f; Reach = -30.f; Lean = 3.f; Twist = 14.f; }
	else if (B.State == Boa::EBoss::Hop) { Swing = 58.f; Lift = -12.f; Reach = 20.f; Lean = 17.f; }
	else if (B.State == Boa::EBoss::Throw) { const bool bDone = T > static_cast<float>(Sim.C.T.VesnaThrowAt); Swing = 66.f; Lift = -20.f; Reach = bDone ? -20.f : 72.f; Lean = bDone ? -16.f : 9.f; }
	else if (B.State == Boa::EBoss::Relight) { const bool bDone = T > static_cast<float>(Sim.C.T.VesnaRelightAt); Swing = 74.f; Lift = -46.f; Reach = bDone ? 48.f : -4.f; Lean = bDone ? 4.f : -17.f; }
	else if (bVesna && B.State == Boa::EBoss::Shift) { Swing = 74.f; Lift = 14.f; Reach = 68.f; Lean = 7.f; }
	else if (bVesna && B.State == Boa::EBoss::Rest) { const float K = FMath::Sin(FMath::Min(1.f, T / FMath::Max(0.01f, static_cast<float>(B.Rest))) * UE_PI); Lean = -12.f * K; Lift = -28.f - 24.f * K; Reach = -24.f - 18.f * K; }
	else if (bSaint && (B.State == Boa::EBoss::Shift || B.State == Boa::EBoss::Requiem || B.State == Boa::EBoss::Choir))
	{
		// He lifts off the floor with both arms wide, and the candles answer
		Swing = 34.f; Lift = 44.f; Reach = 38.f; Lean = 6.f; Air = 0.5f * BoaLook::InOut(T / 0.7f) * (1.f - BoaLook::InOut((T - 1.2f) / 0.4f));
	}
	else if (B.State == Boa::EBoss::Inhale)
	{
		// He leans in with his beak open, then throws his head back to swallow
		const float Eat = static_cast<float>(Sim.C.T.OracleInhaleAt); const bool bDown = T > Eat;
		Swing = 78.f; Lift = 14.f + 5.f * FMath::Sin(Clock * 23.f); Reach = 16.f + 5.f * FMath::Sin(Clock * 21.f); Lean = bDown ? 19.f : -21.f * BoaLook::InOut(T / 0.4f) + 1.6f * FMath::Sin(Clock * 26.f); Grip = 30.f;
	}
	else if (B.State == Boa::EBoss::Fizz) { const float K = FMath::Sin(FMath::Min(1.f, T / 0.8f) * UE_PI); Lean = 16.f * K * FMath::Sin(T * 21.f); Swing = 60.f; Lift = 20.f * K; Reach = 20.f * K; }
	else if (bGlut && B.State == Boa::EBoss::Shift) { Swing = 74.f; Lift = 48.f; Reach = 48.f; Lean = 10.f + 3.f * FMath::Sin(Clock * 28.f); Grip = 40.f; }
	else if (B.State == Boa::EBoss::Await) { Swing = -23.f; Lift = 16.f; Reach = -20.f; Twist = -12.f; }
	else if (B.State == Boa::EBoss::Bury) { Swing = 30.f; Lift = 30.f; Reach = 30.f; }
	else if (bSaint && B.State == Boa::EBoss::Rest) { const float K = FMath::Sin(FMath::Min(1.f, T / FMath::Max(0.01f, static_cast<float>(B.Rest))) * UE_PI); Lean = -13.f * K; Reach = -34.f - 24.f * K; Swing = 24.f - 12.f * K; }
	else if (B.State == Boa::EBoss::Flood) { Lift = -58.f; Reach = 70.f; Swing = 60.f; Lean = -7.f; }
	else if (B.State == Boa::EBoss::Toll || B.State == Boa::EBoss::Shift) { Lift = 69.f + 10.f * FMath::Sin(T * 9.f); Reach = 60.f; Swing = 34.f; Lean = 5.f; }
	else if (B.State == Boa::EBoss::Rest) { const float K = FMath::Sin(FMath::Min(1.f, T / FMath::Max(0.01f, static_cast<float>(B.Rest))) * UE_PI); Lean = -11.f * K; Lift = -9.f - 20.f * K; }
	else if (B.State == Boa::EBoss::Broken) { Lean = -23.f + FMath::Sin(Clock * 20.f); Lift = -50.f; }
	else if (B.State == Boa::EBoss::Reel) { Lean = 13.f + 2.f * FMath::Sin(Clock * 20.f); }
	if (B.Phase == 3 && !bVesna && !bSaint && !bGlut) { Reach *= 0.82f; }

	BossYaw = FMath::Lerp(BossYaw, Swing, Sim.Strike() ? BoaLook::Near(60.f, Dt) : BoaLook::Near(6.f, Dt));
	BossPitch = FMath::Lerp(BossPitch, Lift, BoaLook::Near(26.f, Dt)); BossReach = FMath::Lerp(BossReach, Reach, BoaLook::Near(20.f, Dt)); BossLean = FMath::Lerp(BossLean, Lean, BoaLook::Near(18.f, Dt));
	if (bSaint || bGlut)
	{
		// Standing, the staff stays upright whatever the arm does
		const float Hold = BoaLook::Near(Grip > -999.f ? 22.f : 14.f, Dt);
		Foe->Grip = FMath::Lerp(Foe->Grip, Grip > -999.f ? Grip : (bGlut ? 66.f : 90.f) - BossPitch - BossLean, Hold); Foe->GripRoll = FMath::Lerp(Foe->GripRoll, Roll, Hold); Foe->bBare = Sim.Scythe.bOut;
	}
	if (bGlut)
	{
		// His belly swells with what he has eaten and glows in its color. In his last phase everything is in there
		const bool bFed = B.Eaten != Boa::NoFood, bServing = B.State == Boa::EBoss::String && B.Serving != Boa::NoFood;
		const float Want = !B.bAlive ? 0.f : B.Phase == 3 ? 0.85f + 0.15f * FMath::Sin(Clock * 5.f) : bFed ? 1.f : B.State == Boa::EBoss::Inhale ? 0.5f : 0.12f;
		Foe->Full = FMath::Lerp(Foe->Full, Want, BoaLook::Near(6.f, Dt));
		Foe->SetBlade(bFed ? FoodColor(B.Eaten) : B.Phase == 3 && bServing ? FoodColor(B.Serving) : Tables->BossColor, B.bAlive ? (0.7f + 3.4f * Foe->Full) * (1.f + 0.2f * FMath::Sin(Clock * 6.f)) : 0.1f);
	}
	FVector At = BossAt + FVector(0, 0, 170.f * Air);
	if (B.State == Boa::EBoss::Bury) { At.Z = -400.f * BoaLook::InOut(T / static_cast<float>(Sim.C.T.CorvaneSink)); }
	else if (bSaint && B.State == Boa::EBoss::Rest && T < 0.3f && Clock >= FoundAt && Clock - FoundAt < 0.5f) { At.Z = -400.f * (1.f - BoaLook::Out(T / 0.3f)); }
	if (B.State == Boa::EBoss::Flood) { At.Z = -46.f * BoaLook::InOut(T / 0.7f) + 2.f * FMath::Sin(Clock * 3.f); }	// on his knees, rim to the floor
	float ShownLean = BossLean + BossFlash * 60.f;
	if (!B.bAlive)
	{
		// He topples, then sinks. The burst when he dies is in HandleEvents.
		BossDeadFor += Dt;
		ShownLean = -32.f * FMath::Min(1.f, BossDeadFor / 1.2f);
		At.Z = -FMath::Max(0.f, BossDeadFor - 1.8f) * 240.f;
	}
	const float Face = BoaLook::Deg(B.Face) + Twist;
	const bool bShown = B.bAlive ? B.Alpha > 0.15 && !B.bUnder && Sim.P.Inside < Sim.C.T.FloodCrawl : BossDeadFor < 3.2f;
	Foe->SetActorHiddenInGame(!bShown || FoeCustom != nullptr);
	Foe->Animate(At, Face, BossYaw, BossPitch, ShownLean, 0.f, bVesna ? 60.f : 26.f, Dt, BossReach);
	if (FoeCustom) { FoeCustom->SetActorLocationAndRotation(At, FRotator(0, Face, 0)); FoeCustom->SetActorHiddenInGame(!bShown); }
	BossFlash = FMath::Max(0.f, BossFlash - (Dt > 0.f ? Dt : 0.008f));
	if (BossFlash > 0.f) { Foe->SetTint(bBossFlashHeavy ? BoaLook::Red : FLinearColor::White, 0.8f); }
	Crumble(*Foe, At, B.bAlive ? static_cast<float>(B.HP / FMath::Max(1.0, B.MaxHP)) : 0.f, BossFlash, bVesna ? 32.f : 90.f, bVesna ? 180.f : 260.f, Dt);
	if (BossFlash <= 0.f)
	{
		const bool bCold = B.bAlive && B.Chill > 0.0 && !bWarn;
		if (B.Alpha < 1.0) { Foe->SetTint(Tables->BossColor, 1.f - static_cast<float>(B.Alpha) * 0.6f); }
		else Foe->SetTint(bCold ? Tables->PowerColor(Boa::EPrinciple::Cold) : BoaLook::Ember, bWarn ? 0.3f : bCold ? 0.35f : B.bAlive && B.Phase == 3 ? 0.08f : 0.f);
	}
	if (B.bAlive && Dt > 0.f)
	{
		if (B.Burn > 0.0 && FMath::FRandRange(0.f, 1.f) < Dt * 22.f) { Linger(At + FVector(0, 0, bVesna ? 95 : 140), bVesna ? 50.f : 90.f, 1, BoaLook::Ember, 8.f); }
		if (B.Chill > 0.0 && FMath::FRandRange(0.f, 1.f) < Dt * 14.f) { Linger(At + FVector(0, 0, bVesna ? 90 : 120), bVesna ? 55.f : 100.f, 1, Tables->PowerColor(Boa::EPrinciple::Cold), 5.f); }
	}
}

// Blood and ash close in on Ossric from the walls. The surface is one sheet of facets from the edge out to the room's wall.
void ABoaPawn::ShowFlood()
{
	const Boa::FBoss& B = Sim.B;
	if (B.State != Boa::EBoss::Flood || !B.bAlive) { return; }
	const bool bInside = Sim.P.Inside >= Sim.C.T.FloodCrawl;
	const float T = static_cast<float>(B.T), Scale = static_cast<float>(BoaLook::Scale), Left = static_cast<float>(Sim.C.T.FloodTime) - T;
	if (Clock - FloodHeard > 2.3f || Clock < FloodHeard) { FloodHeard = Clock; Noise(EEvoSound::Flood, bInside ? 0.6f : 1.f, bInside ? 0.7f : 1.f); }
	Shake = FMath::Max(Shake, bInside ? 1.2f : 2.2f);
	if (!bInside)
	{
		// The way in: a warm gap under his rim, and a ring that says how near is near enough
		const float Beat = 0.5f + 0.5f * FMath::Sin(Clock * 7.f), Mouth = static_cast<float>(Sim.C.T.BossRadius + Sim.C.T.BodyRadius + Sim.C.T.FloodMouth) * Scale;
		Ring(BossAt, Mouth, 9.f, BoaLook::Gold, 2.f + 4.f * Beat); Ring(BossAt, Mouth + 40.f * (1.f - FMath::Frac(Clock * 1.4f)), 5.f, BoaLook::Gold, 2.5f);
	}
	const double Edge = Sim.FloodEdge();
	if (Edge < 0.0) { return; }
	const float Near = FMath::Max(static_cast<float>(Edge) * Scale, bInside ? 246.f : 0.f), Drain = FMath::Clamp(Left / 0.9f, 0.f, 1.f), Wall = static_cast<float>(Boa::Room.R) * Scale - 4.f;
	const float Deep = (bInside ? 84.f : 46.f) * Drain;
	constexpr int32 Around = 56, Out = 7;
	const FLinearColor Blood(0.13f, 0.004f, 0.006f), Dark(0.1f, 0.004f, 0.006f), Scum(0.12f, 0.03f, 0.032f), Hot(1.f, 0.05f, 0.02f);
	const auto Point = [&](int32 I, int32 J)
	{
		const float A = static_cast<float>(I % Around) / Around * UE_TWO_PI, CA = FMath::Cos(A), SA = FMath::Sin(A), BX = static_cast<float>(BossAt.X), BY = static_cast<float>(BossAt.Y);
		const float Dot = BX * CA + BY * SA, Far = -Dot + FMath::Sqrt(FMath::Max(0.f, Dot * Dot - BX * BX - BY * BY + Wall * Wall));	// from him to the wall, this way
		const float K = static_cast<float>(J) / Out, R = FMath::Min(Far, Near + (Far - Near) * K * K * (0.4f + 0.6f * K) + 14.f * FMath::Sin(A * 5.f + Clock * 1.7f) * (1.f - K)) ;
		EvoScene::FV3 V; V.X = BX + CA * R; V.Y = BY + SA * R;
		V.Z = Deep * (0.75f + 0.25f * K) + (4.f + 5.f * (1.f - K)) * FMath::Sin(A * 7.f - Clock * 4.f + J * 1.9f) * Drain + 3.f * FMath::Sin(V.X * 0.021f + Clock * 2.3f) * Drain;
		return V;
	};
	EvoScene::FV3 Up; Up.Z = 1.f;
	for (int32 I = 0; I < Around; ++I)
	{
		const EvoScene::FV3 A0 = Point(I, 0), A1 = Point(I + 1, 0);
		if (std::hypot(A0.X - BossAt.X, A0.Y - BossAt.Y) < Near - 40.f) { continue; }	// the wall is nearer than the edge of the flood here
		// The front of it: a low lip that burns where it eats the floor
		EvoScene::FV3 F0 = A0, F1 = A1; F0.Z = F1.Z = 1.f;
		EvoScene::FV3 In; In.X = static_cast<float>(BossAt.X) - A0.X; In.Y = static_cast<float>(BossAt.Y) - A0.Y;
		Fx->Batch(Blood, 0.f).Face({ F0, F1, A1, A0 }, In);
		EvoScene::FV3 E0 = A0, E1 = A1; E0.Z += 2.5f; E1.Z += 2.5f;
		Fx->Batch(Hot, 3.5f).Ribbon(A0, E0, A1, E1);
		for (int32 J = 0; J < Out; ++J)
		{
			const int32 Kind = (I * 7 + J * 5 + (I * J) % 3) % 9;
			const FLinearColor& Color = Kind == 4 ? Scum : Kind % 2 ? Dark : Blood;
			const EvoScene::FV3 P0 = Point(I, J), P1 = Point(I + 1, J), Q0 = Point(I, J + 1), Q1 = Point(I + 1, J + 1);
			Fx->Batch(Color, 0.f).Face({ P0, P1, Q1 }, Up); Fx->Batch(Color, 0.f).Face({ P0, Q1, Q0 }, Up);
		}
	}
	// Ash and embers thrown up along the edge
	for (int32 N = 0; N < 3; ++N)
	{
		const EvoScene::FV3 V = Point(FMath::RoundToInt32(FMath::FRandRange(0.f, Around - 1.f)), 0);
		FRise Bit; Bit.At = FVector(V.X, V.Y, V.Z); Bit.Velocity = FVector(FMath::FRandRange(-30.f, 30.f), FMath::FRandRange(-30.f, 30.f), FMath::FRandRange(40.f, 170.f));
		Bit.Age = 0.f; Bit.Life = FMath::FRandRange(0.5f, 1.1f); Bit.Size = FMath::FRandRange(1.5f, 4.f); const bool bLit = N == 0; Bit.Color = bLit ? BoaLook::Ember : Tables->Palette.Colors[EvoScene::S_Ash]; Bit.Glow = bLit ? 7.f : 0.f;
		Rises.Add(Bit);
	}
	if (Sim.P.Inside <= 0.0) { const double D = FVector2D(HeroAt.X - BossAt.X, HeroAt.Y - BossAt.Y).Size(); if (D > Near) { Dread = FMath::Max(Dread, 0.5f); } }
}

// The flask hidden in this room: a small glass of embers by the wall, with a thread of light over it
void ABoaPawn::ShowFlask()
{
	if (!Sim.bFlask) { return; }
	EvoScene::FV3 At = BoaLook::Scene(BoaLook::At(Sim.FlaskX, Sim.FlaskY)); const float Beat = 0.5f + 0.5f * FMath::Sin(Clock * 3.f);
	EvoScene::FPlace Glass; Glass.At = At; Glass.At.Z = 6.f; Glass.Turn.Yaw = Clock * 40.f;
	Fx->Batch(BoaLook::Ember, 2.5f + 1.5f * Beat).Prism(Glass, 7, 5.f, 5.f, 10.f, 10.f, 9.f); Glass.At.Z = 15.f;
	Fx->Batch(BoaLook::Ember, 2.5f + 1.5f * Beat).Prism(Glass, 7, 10.f, 10.f, 3.5f, 3.5f, 9.f); Glass.At.Z = 24.f;
	Fx->Batch(FLinearColor(0.5f, 0.42f, 0.3f), 0.f).Prism(Glass, 7, 3.5f, 3.5f, 4.5f, 4.5f, 8.f);
	EvoScene::FV3 Thread = At, Thin; Thread.Z = 82.f; Thin.X = Thin.Y = 1.1f; Thin.Z = 42.f + 8.f * Beat;
	Fx->Batch(BoaLook::Gold, 1.5f + Beat).Gem(Thread, Thin, EvoScene::FTurn());
	At.Z = 3.f; Fx->Batch(BoaLook::Gold, 1.2f + Beat).Ring(At, 20.f, 22.5f, 0.f, UE_TWO_PI, 20);
}

// Inside him: a dark bronze dome, a crack to look out of, and the heart he rings with
void ABoaPawn::ShowBell()
{
	const float Face = static_cast<float>(Sim.B.Face), Knock = static_cast<float>(Sim.P.Knock);
	const EvoScene::FV3 At = BoaLook::Scene(BossAt);
	static const float High[] = { 0.f, 26.f, 100.f, 176.f, 240.f, 290.f, 318.f }, Wide[] = { 214.f, 204.f, 190.f, 166.f, 130.f, 74.f, 0.f };
	constexpr int32 Sides = 26;
	const auto Point = [&](int32 I, int32 J)
	{
		const float A = Face + (static_cast<float>(I) / Sides) * UE_TWO_PI;
		EvoScene::FV3 V; V.X = At.X + FMath::Cos(A) * Wide[J]; V.Y = At.Y + FMath::Sin(A) * Wide[J]; V.Z = High[J]; return V;
	};
	const FLinearColor Tones[] = { FLinearColor(0.062f, 0.036f, 0.03f), FLinearColor(0.07f, 0.04f, 0.032f), FLinearColor(0.056f, 0.033f, 0.029f) }, Rim(0.16f, 0.085f, 0.035f);
	const float Pulse = 0.55f + 0.45f * FMath::Pow(FMath::Abs(FMath::Sin(Clock * 2.6f)), 3.f), Struck = FMath::Max(0.f, 1.f - Knock / 0.35f);
	for (int32 J = 0; J < 6; ++J)
	{
		for (int32 I = 0; I < Sides; ++I)
		{
			const int32 Off = FMath::Min(I, Sides - 1 - I);	// the crack he opens toward you, narrowing as it climbs
			if (Off < (J < 2 ? 3 : J == 2 ? 2 : J == 3 ? 1 : 0)) { continue; }
			const EvoScene::FV3 P0 = Point(I, J), P1 = Point(I + 1, J), Q0 = Point(I, J + 1), Q1 = Point(I + 1, J + 1);
			EvoScene::FV3 In; In.X = At.X - (P0.X + P1.X) * 0.5f; In.Y = At.Y - (P0.Y + P1.Y) * 0.5f; In.Z = J > 3 ? -120.f : -20.f;
			const FLinearColor& Color = J == 0 ? Rim : Tones[(I * 5 + J * 7) % 3];
			if (J == 5) { Fx->Batch(Color, 0.f).Face({ P0, P1, Q0 }, In); } else { Fx->Batch(Color, 0.f).Face({ P0, P1, Q1, Q0 }, In); }
			// Every blow he ever rang has left a crack, and the fire shows through
			if ((I * 11 + J * 17) % 13 == 3 && J > 0 && J < 5)
			{
				// Jagged, climbing the panel in four turns
				const auto Along = [&](float U, float V, float Up) { EvoScene::FV3 X = P0 * ((1 - U) * (1 - V)) + P1 * (U * (1 - V)) + Q0 * ((1 - U) * V) + Q1 * (U * V); X.X += (At.X - X.X) * 0.02f; X.Y += (At.Y - X.Y) * 0.02f; X.Z += Up; return X; };
				static const float Zig[] = { 0.5f, 0.28f, 0.62f, 0.36f, 0.7f };
				for (int32 N = 0; N < 4; ++N)
				{
					const float V0 = N * 0.25f, V1 = V0 + 0.25f, W0 = 0.05f * (1.f - V0) , W1 = 0.05f * (1.f - V1);
					Fx->Batch(BoaLook::Ember, 1.2f + 2.f * Pulse + 6.f * Struck).Ribbon(Along(Zig[N] - W0, V0, 0), Along(Zig[N] + W0, V0, 0), Along(Zig[N + 1] - W1, V1, 0), Along(Zig[N + 1] + W1, V1, 0));
				}
			}
		}
	}
	// Cast ribs, and two raised bands
	for (int32 I = 4; I <= Sides - 4; I += 3)
	{
		for (int32 J = 0; J < 5; ++J)
		{
			const auto Rib = [&](int32 K, float Side, float In) { EvoScene::FV3 V = Point(I, K); const float A = Face + static_cast<float>(I) / Sides * UE_TWO_PI; V.X += -FMath::Cos(A) * In - FMath::Sin(A) * Side; V.Y += -FMath::Sin(A) * In + FMath::Cos(A) * Side; return V; };
			EvoScene::FV3 In; In.X = At.X - Point(I, J).X; In.Y = At.Y - Point(I, J).Y; In.Z = -20.f;
			Fx->Batch(FLinearColor(0.1f, 0.055f, 0.036f), 0.f).Face({ Rib(J, -5.f, 8.f), Rib(J, 5.f, 8.f), Rib(J + 1, 4.f, 8.f), Rib(J + 1, -4.f, 8.f) }, In);
		}
	}
	// The heart hangs on a rod and swings when you strike it
	const float Swing = 24.f * FMath::Exp(-2.6f * Knock) * FMath::Sin(Knock * 9.f) + 3.f * FMath::Sin(Clock * 1.3f);
	EvoScene::FPlace Rod; Rod.At = At; Rod.At.Z = 316.f; Rod.Turn.Yaw = BoaLook::Deg(Face); Rod.Turn.Pitch = 180.f + Swing;
	Rod.At.X += FMath::Cos(Face) * 46.f; Rod.At.Y += FMath::Sin(Face) * 46.f;	// ahead of the hero, where it can be reached
	EvoScene::FV3 End; End.Z = 92.f; const EvoScene::FV3 Heart = Rod.Apply(End);
	Fx->Batch(Rim, 0.f).Prism(Rod, 6, 7.f, 7.f, 5.f, 5.f, 84.f);
	EvoScene::FV3 Core; Core.X = Core.Y = 15.f + 3.f * Pulse; Core.Z = 21.f + 3.f * Pulse; EvoScene::FV3 Shell; Shell.X = 24.f; Shell.Y = 4.f; Shell.Z = 29.f;
	EvoScene::FTurn Turn; Turn.Yaw = Clock * 30.f;
	Fx->Batch(Struck > 0.f ? BoaLook::Bright : BoaLook::Ember, 2.4f + 2.4f * Pulse + 5.f * Struck).Gem(Heart, Core, Turn);
	for (int32 I = 0; I < 3; ++I) { EvoScene::FTurn Side; Side.Yaw = I * 60.f + BoaLook::Deg(Face); Fx->Batch(Tones[1], 0.f).Gem(Heart, Shell, Side); }
	LampLight->SetWorldLocation(BossAt + FVector(FMath::Cos(Face) * 70.0, FMath::Sin(Face) * 70.0, 190)); LampLight->SetLightColor(FLinearColor(1.f, 0.36f, 0.12f)); LampLight->SetIntensity(0.5f + 0.3f * Pulse + 1.2f * Struck);
}

// Vesna's lamp lights the room around her, and the room darkens when she puts it out. Corvane's censer glows the same way
void ABoaPawn::ShowLamp(float Dt)
{
	const Boa::FBoss& B = Sim.B;
	EvoScene::FV3 Lamp;
	const bool bLamp = Foe->GetLamp(Lamp);
	Gloom = FMath::Lerp(Gloom, bLamp && B.bAlive ? static_cast<float>(B.Dark) : 0.f, BoaLook::Near(5.f, Dt));
	const bool bHeld = bLamp && !(B.State == Boa::EBoss::Throw && B.Did), bShown = B.bAlive && B.Alpha > 0.5 && !B.bUnder;
	const float Lit = bHeld && bShown ? (1.f - Gloom) * (0.92f + 0.08f * FMath::Sin(Clock * 11.f)) : 0.f;
	LampLight->SetIntensity(Lit * (B.State == Boa::EBoss::Shift || B.State == Boa::EBoss::Relight ? 9.f : 4.f));
	if (!bLamp) { return; }
	LampLight->SetLightColor(Tables->BossColor);
	// The light sits a little outside the glass, or it would burn out her own face
	LampLight->SetWorldLocation(FVector(Lamp.X, Lamp.Y, Lamp.Z + 25.f) + (FVector(Lamp.X, Lamp.Y, 0) - FVector(BossAt.X, BossAt.Y, 0)) * 0.9);
	Foe->SetBlade(Tables->BossColor, 0.05f + 3.2f * Lit);
	if (Lit > 0.1f)
	{
		EvoScene::FV3 Size; Size.X = Size.Y = 3.4f + Lit; Size.Z = 6.f + Lit;
		Fx->Batch(BoaLook::Bright, 5.f).Gem(Lamp, Size, EvoScene::FTurn());
	}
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
	if (Sim.C.Foe == Boa::EFoe::Ossric && (B.State == Boa::EBoss::Toll || B.State == Boa::EBoss::Shift)) { Ring(BossAt, (54.f + FMath::Fmod(static_cast<float>(B.T), 0.9f) * 26.f) * Scale, 12.f, BoaLook::Red, 3.f); }
	ShowFire();
	ShowGrave();
	ShowFlood();
	ShowFlask();
	ShowSoul();
	ShowFeast();
	if (Sim.P.Inside >= Sim.C.T.FloodCrawl) { ShowBell(); }
	if (const Boa::FStrike* S = Sim.Strike()) { ShowTell(B, *S, static_cast<float>(Sim.StrikeWindUp()), BossAt); }
}
void ABoaPawn::ShowTell(const Boa::FBoss& B, const Boa::FStrike& Blow, float Wind, const FVector& Where)
{
	const Boa::FStrike* S = &Blow; const float Scale = static_cast<float>(BoaLook::Scale);
	if (B.T >= Wind) { return; }
	const float K = FMath::Clamp(static_cast<float>(B.T) / Wind, 0.f, 1.f), Face = static_cast<float>(B.Face), Inner = B.Kind >= 0 ? 44.f : 80.f;
	EvoScene::FPart& Edge = Fx->Batch(S->bParryable ? BoaLook::Gold : BoaLook::Red, 0.7f + 2.6f * K);
	EvoScene::FV3 At = BoaLook::Scene(Where); At.Z = 3.f;
	if (S->Shape == Boa::EShape::Arc)
	{
		const float R = static_cast<float>(S->Reach + Sim.C.T.BodyRadius) * Scale, Half = FMath::Min(UE_PI, static_cast<float>(S->Arc)), Slim = 6.f / R;
		Edge.Ring(At, R - 12.f, R, Face - Half, Face + Half, 32);
		Edge.Ring(At, FMath::Max(0.f, R * K - 5.f), R * K, Face - Half, Face + Half, 32);
		if (Half < 3.f) { Edge.Ring(At, Inner, R, Face - Half - Slim, Face - Half + Slim, 1); Edge.Ring(At, Inner, R, Face + Half - Slim, Face + Half + Slim, 1); }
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
	else if (S->Shape == Boa::EShape::Cast) { Edge.Ring(At, 100.f + 40.f * K, 110.f + 40.f * K, 0.f, UE_TWO_PI, 40); }
	else
	{
		EvoScene::FV3 Target = BoaLook::Scene(BoaLook::At(B.TX, B.TY)); Target.Z = 3.f;
		const float R = static_cast<float>(S->Radius) * Scale;
		Edge.Ring(Target, R - 12.f, R, 0.f, UE_TWO_PI, 40); Edge.Ring(Target, FMath::Max(0.f, R * K - 7.f), R * K, 0.f, UE_TWO_PI, 40);
	}
}

// Corvane's bones, grave lights and thrown scythe, and the spot he is about to come up under
void ABoaPawn::ShowGrave()
{
	if (Sim.C.Foe != Boa::EFoe::Corvane && Sim.C.Foe != Boa::EFoe::Oracle) { return; }	// the Oracle borrows the ring of bones for his ice
	const Boa::FBoss& B = Sim.B;
	const Boa::FTuning& N = Sim.C.T;
	const float Scale = static_cast<float>(BoaLook::Scale), T = static_cast<float>(B.T);
	for (const Boa::FBone& Bone : Sim.Bones)
	{
		if (Bone.bUp || Bone.T < 0.0) { continue; }
		const float K = static_cast<float>(Bone.T / Bone.Warn), R = static_cast<float>(Bone.R) * Scale;
		EvoScene::FV3 At = BoaLook::Scene(BoaLook::At(Bone.X, Bone.Y)); At.Z = 3.f;
		EvoScene::FPart& Mark = Fx->Batch(BoaLook::Red, 0.8f + 2.6f * K);
		Mark.Ring(At, R - 7.f, R, 0.f, UE_TWO_PI, 18); Mark.Ring(At, 0.f, R * 0.55f * K, 0.f, UE_TWO_PI, 12);
	}
	for (int32 I = 0; I < static_cast<int32>(Sim.Graves.size()); ++I)
	{
		const Boa::FGrave& Light = Sim.Graves[I];
		if (Light.T < 0.0) { continue; }
		const float Big = FMath::Min(1.f, static_cast<float>(Light.T) / 0.6f), Bob = FMath::Sin(Clock * 4.f + I * 1.7f);
		EvoScene::FV3 At = BoaLook::Scene(BoaLook::At(Light.X, Light.Y)); At.Z = 110.f + 9.f * Bob;
		EvoScene::FV3 Core; Core.X = Core.Y = 8.f * Big; Core.Z = 12.f * Big;
		EvoScene::FTurn Turn; Turn.Yaw = Clock * 160.f + I * 50.f;
		Fx->Batch(BoaLook::Bright, 6.f).Gem(At, Core, Turn);
		for (int32 K = 0; K < 4; ++K)
		{
			const float A = Clock * 3.f + K * 0.5f * UE_PI + I;
			EvoScene::FV3 Wisp = At; Wisp.X += FMath::Cos(A) * 17.f * Big; Wisp.Y += FMath::Sin(A) * 17.f * Big; Wisp.Z += FMath::Sin(A * 2.f) * 9.f;
			EvoScene::FV3 Size; Size.X = Size.Y = 3.f * Big; Size.Z = 9.f * Big;
			Fx->Batch(Tables->BossColor, 9.f).Gem(Wisp, Size, Turn);
		}
		Ring(BoaLook::At(Light.X, Light.Y), 24.f * Big, 5.f, BoaLook::Red, 2.f);
	}
	if (Sim.Scythe.bOut)
	{
		const FVector At = BoaLook::At(Sim.Scythe.X, Sim.Scythe.Y);
		EvoScene::FPlace Place; Place.At = BoaLook::Scene(At); Place.At.Z = 112.f; Place.Turn.Yaw = -static_cast<float>(Sim.Scythe.Side) * Clock * 975.f; Place.Scale = 0.62f;
		// It spins round its own middle, not round the end of the pole
		EvoScene::FV3 Middle; Middle.X = -70.f; Place.At = Place.Apply(Middle);
		EvoScene::FPart Pole, Trim, Blade; EvoScene::AddScythe(Pole, Trim, Blade, Place);
		Fx->Batch(Tables->Palette.Colors[EvoScene::S_Bark], 0.f).Append(Pole); Fx->Batch(Tables->Palette.Colors[EvoScene::S_Gold], 0.f).Append(Trim); Fx->Batch(Tables->BossColor, 1.6f).Append(Blade);
		Ring(At, static_cast<float>(N.CorvaneScytheRadius) * Scale, 9.f, BoaLook::Gold, 3.f);	// gold: it can be parried
	}
	if (B.State == Boa::EBoss::Requiem || B.State == Boa::EBoss::Shift || B.State == Boa::EBoss::Choir) { Ring(BossAt, 90.f + FMath::Fmod(T, 0.6f) * 130.f, 9.f, B.State == Boa::EBoss::Choir ? Tables->BossColor : BoaLook::Red, 3.f); }
	if (B.State == Boa::EBoss::Bury && B.bUnder)
	{
		const float K = T - static_cast<float>(N.CorvaneSink + B.Blinks * N.CorvaneBuryEvery), R = static_cast<float>(N.CorvaneBuryRadius) * Scale;
		const bool bFixed = K >= static_cast<float>(N.CorvaneBuryAim);
		const FVector At = BoaLook::At(B.TX, B.TY);
		Ring(At, R, bFixed ? 14.f : 7.f, bFixed ? BoaLook::Red : Tables->BossColor, bFixed ? 4.f : 1.5f); Ring(At, R * FMath::Clamp(K / static_cast<float>(N.CorvaneBuryRise), 0.f, 1.f), 6.f, BoaLook::Red, 2.f);
		if (FMath::FRandRange(0.f, 1.f) < 0.3f) { Linger(At + FVector(0, 0, 12), R * 0.6f, 1, Tables->Palette.Colors[EvoScene::S_Bone], 0.f); }
	}
}

// What an attack looks like once the Oracle has it, and what it is called
FLinearColor ABoaPawn::FoodColor(int32 Food) const { return Food == Boa::LightFood ? BoaLook::Pale : Food == Boa::HeavyFood ? BoaLook::Gold : Food >= 0 && Food < Boa::Powers ? Tables->PowerColor(static_cast<Boa::EPrinciple>(Food)) : Tables->BossColor; }
FString ABoaPawn::FoodTitle(int32 Food) const { return Food == Boa::LightFood ? Tables->Say(TEXT("YourLight")) : Food == Boa::HeavyFood ? Tables->Say(TEXT("YourHeavy")) : Food >= 0 && Food < Boa::Powers ? Tables->SpellName(static_cast<Boa::EPrinciple>(Food)) : FString(); }
void ABoaPawn::Tell(const TCHAR* TextRow, int32 Food) { MessageText = FString::Printf(TEXT("%s %s"), *Tables->Say(TextRow), *FoodTitle(Food)); MessageAge = 0.f; }

// The Glutted Oracle: the breath that drags you in, the sunshots he throws back, and how much of his meal is left
void ABoaPawn::ShowFeast()
{
	if (Sim.C.Foe != Boa::EFoe::Oracle) { return; }
	const Boa::FBoss& B = Sim.B;
	const float Scale = static_cast<float>(BoaLook::Scale), T = static_cast<float>(B.T);
	const FVector Way(FMath::Cos(B.Face), FMath::Sin(B.Face), 0.0);
	if (B.State == Boa::EBoss::Inhale && T < static_cast<float>(Sim.C.T.OracleInhaleAt))
	{
		const float K = T / static_cast<float>(Sim.C.T.OracleInhaleAt); const FLinearColor Color = FoodColor(B.Smelled == Boa::NoFood ? Boa::LightFood : B.Smelled);
		const FVector Mouth = BossAt + Way * 95.0 + FVector(0, 0, 262);
		// Streams of air, colored like the attack he is about to eat
		for (int32 I = 0; I < 34; ++I)
		{
			const float Q = FMath::Fmod(Clock * 1.25f + I * 0.137f, 1.f), Side = FMath::Sin(I * 2.4f) * (1.f - Q), High = FMath::Cos(I * 1.7f) * (1.f - Q);
			const FVector From = FMath::Lerp(HeroAt + FVector(0, 0, 100), Mouth, Q) + FVector(-Way.Y, Way.X, 0) * (Side * 95.0) + FVector(0, 0, High * 60.0);
			const FVector To = FMath::Lerp(HeroAt + FVector(0, 0, 100), Mouth, FMath::Min(1.f, Q + 0.07f)) + FVector(-Way.Y, Way.X, 0) * (Side * 88.0) + FVector(0, 0, High * 55.0);
			EvoScene::FV3 Up; Up.Z = 2.2f + 2.f * Q;
			Fx->Batch(I % 3 ? Color : BoaLook::Pale, 3.f + 4.f * K).Ribbon(BoaLook::Scene(From) - Up, BoaLook::Scene(From) + Up, BoaLook::Scene(To) - Up, BoaLook::Scene(To) + Up);
		}
		EvoScene::FV3 Size; Size.X = Size.Y = Size.Z = 6.f + 15.f * K; EvoScene::FTurn Turn; Turn.Yaw = Clock * 420.f; Turn.Pitch = Clock * 260.f;
		Fx->Batch(Color, 8.f).Gem(BoaLook::Scene(Mouth), Size, Turn);
		Ring(BossAt, (1.f - K) * 420.f + 90.f, 7.f, Color, 2.5f);
	}
	for (const Boa::FBolt& M : Sim.Bolts)
	{
		const FVector At = BoaLook::At(M.X, M.Y, 105.0), Fly = FVector(M.VX, M.VY, 0) * (1.0 / FMath::Max(1.0, FMath::Sqrt(M.VX * M.VX + M.VY * M.VY)));
		EvoScene::FV3 Size; Size.X = Size.Y = Size.Z = 13.f; EvoScene::FTurn Turn; Turn.Yaw = Clock * 500.f; Turn.Roll = Clock * 340.f;
		const FLinearColor Sun = Tables->PowerColor(Boa::EPrinciple::Heat);
		Fx->Batch(BoaLook::Bright, 9.f).Gem(BoaLook::Scene(At), Size, Turn);
		for (int32 I = 1; I < 6; ++I) { EvoScene::FV3 Tail; Tail.X = Tail.Y = Tail.Z = 12.f - I * 2.f; Fx->Batch(Sun, 7.f).Gem(BoaLook::Scene(At - Fly * (I * 17.0)), Tail, Turn); }
		Ring(BoaLook::At(M.X, M.Y), 26.f, 6.f, BoaLook::Red, 2.f);
	}
	if (B.bAlive && B.Eaten != Boa::NoFood && B.State != Boa::EBoss::Inhale)
	{
		// One spark over his bib for each blow his belly can still take
		const int32 Left = static_cast<int32>(Sim.C.T.OracleBelly) - B.Belly;
		for (int32 I = 0; I < Left; ++I)
		{
			const float A = static_cast<float>(B.Face) + (I - (Left - 1) * 0.5f) * 0.3f; EvoScene::FV3 Size; Size.X = Size.Y = 6.f; Size.Z = 10.f + 2.f * FMath::Sin(Clock * 6.f + I);
			EvoScene::FTurn Turn; Turn.Yaw = Clock * 120.f;
			Fx->Batch(FoodColor(B.Eaten), 7.f).Gem(BoaLook::Scene(BossAt + FVector(FMath::Cos(A) * 125.f, FMath::Sin(A) * 125.f, 150.f)), Size, Turn);
		}
	}
	if (Sim.P.Slowed > 0.0) { Ring(HeroAt, 46.f + 5.f * FMath::Sin(Clock * 5.f), 7.f, BoaLook::Stillness, 3.f); Ring(HeroAt, 46.f * static_cast<float>(Sim.P.Slowed / Sim.C.T.OracleHold), 4.f, BoaLook::Stillness, 2.f); }
	if (B.State == Boa::EBoss::Shift) { Ring(BossAt, 90.f + FMath::Fmod(T, 0.4f) * 160.f * Scale * 0.5f, 10.f, BoaLook::Red, 3.f); }
}

// Vesna's fire: patches on the floor, lamps in the air and where they will land, and the white ring of her bait
void ABoaPawn::ShowFire()
{
	const Boa::FBoss& B = Sim.B;
	const Boa::FTuning& N = Sim.C.T;
	const float Scale = static_cast<float>(BoaLook::Scale);
	if (B.State == Boa::EBoss::Bait)
	{
		const float Left = 1.f - FMath::Clamp(static_cast<float>(B.T / N.VesnaBaitTime), 0.f, 1.f);
		Ring(BossAt, 88.f + 5.f * FMath::Sin(Clock * 12.f), 12.f, BoaLook::Ink, 4.f);
		Ring(BossAt, 40.f + 44.f * Left, 5.f, BoaLook::Ink, 2.5f);
	}
	if (Sim.C.Foe == Boa::EFoe::Vesna && B.State == Boa::EBoss::Shift && !B.Did)
	{
		const int32 Count = B.Phase == 2 ? 6 : 8;
		const double Far = B.Phase == 2 ? N.VesnaFlareSpread2 : N.VesnaFlareSpread3;
		for (int32 I = 0; I < Count; ++I)
		{
			const double Q = static_cast<double>(I) / Count * 6.283;
			Ring(BoaLook::At(B.X + FMath::Cos(Q) * Far, B.Y + FMath::Sin(Q) * Far), static_cast<float>(N.VesnaFlareRadius) * Scale * FMath::Min(1.f, static_cast<float>(B.T) / 0.7f), 8.f, BoaLook::Red, 1.3f);
		}
	}
	EvoScene::FPart Outer, Core;
	for (const Boa::FFire& F : Sim.Fires)
	{
		// It burns down over its last half second
		// What the Oracle serves is only a glow until it catches
		const float Lit = Sim.C.Foe == Boa::EFoe::Oracle ? FMath::Clamp(static_cast<float>((N.OracleFireLife - F.Life) / N.OracleFireWarn), 0.15f, 1.f) : 1.f;
		const float Grown = Lit * FMath::Clamp(static_cast<float>(F.Life) * 2.f, 0.f, 1.f), R = static_cast<float>(F.R) * Scale, Seed = static_cast<float>(F.X + F.Y);
		const FVector At = BoaLook::At(F.X, F.Y);
		Ring(At, R, 8.f, BoaLook::Red, 0.3f + 0.8f * Grown);
		const int32 Flames = FMath::Clamp(static_cast<int32>(R / 13.f), 4, 11);
		for (int32 I = 0; I < Flames; ++I)
		{
			const float A = I * 2.39996f + Seed, D = R * 0.86f * FMath::Sqrt((I + 0.4f) / Flames);
			EvoScene::FV3 Foot = BoaLook::Scene(At + FVector(FMath::Cos(A) * D, FMath::Sin(A) * D, 1.0));
			EvoScene::AddFlame(Outer, Core, Foot, (24.f + 9.f * FMath::Sin(A * 3.f)) * Grown, Clock, Seed + I);
		}
	}
	if (!Outer.Tris.empty()) { Fx->Batch(BoaLook::Ember, 7.6f) = Outer; Fx->Batch(BoaLook::Bright, 9.5f) = Core; }
	for (const Boa::FBomb& M : Sim.Bombs)
	{
		const float K = FMath::Clamp(static_cast<float>(M.T / M.Time), 0.f, 1.f), R = static_cast<float>(N.VesnaBombRadius) * Scale;
		const FVector Target = BoaLook::At(M.TX, M.TY);
		Ring(Target, R, 10.f, BoaLook::Red, 0.7f + 0.9f * K); Ring(Target, R * K, 6.f, BoaLook::Red, 1.2f);
		EvoScene::FV3 Size; Size.X = Size.Y = 8.f; Size.Z = 11.f;
		EvoScene::FTurn Turn; Turn.Pitch = Clock * 420.f; Turn.Yaw = Clock * 90.f;
		for (int32 I = 0; I < 5; ++I)
		{
			// The lamp, and the light it drags behind it
			const float Q = FMath::Max(0.f, K - I * 0.035f), Slim = 1.f - I * 0.19f;
			FVector At = FMath::Lerp(BoaLook::At(M.SX, M.SY), Target, Q); At.Z = 170.f * (1.f - Q) + 4.f * 165.f * Q * (1.f - Q) + 10.f;
			EvoScene::FV3 Half; Half.X = Size.X * Slim; Half.Y = Size.Y * Slim; Half.Z = Size.Z * Slim;
			Fx->Batch(I ? BoaLook::Ember : BoaLook::Bright, I ? 6.4f : 11.f).Gem(BoaLook::Scene(At), Half, Turn);
		}
	}
}

// ---------- Magic: gather, erupt, crack the floor, shatter, linger ----------
void ABoaPawn::ShowMagic(float Dt)
{
	const Boa::FPlayer& P = Sim.P;
	// A fused spell gathers in both colors
	const bool bSign = P.State == Boa::EPlayer::Cast && !P.bShot && P.Art == Boa::EArt::Sign;
	const Boa::EPrinciple Last = bSign ? Sim.Sign().Power : Sim.Parts(P.Art).back(), First = bSign ? Last : Sim.Parts(P.Art).front();
	const FLinearColor Color = P.bShot ? BoaLook::Pale : P.State == Boa::EPlayer::Cast ? Tables->PowerColor(Last) : Magic;
	const FLinearColor Other = P.bShot ? BoaLook::Pale : Tables->PowerColor(First);
	const float At = static_cast<float>(Sim.CastAt());
	float Light = 0.f;
	ShowSigns(Dt);
	if (IsGale())
	{
		EvoScene::AddAura(Fx->Batch(Tables->PowerColor(Boa::EPrinciple::Wind), 6.f), 1, BoaLook::Scene(HeroAt), 16, Clock * 2.f);
		Light = 16.f;
	}
	else if (P.State == Boa::EPlayer::Cast && P.T < At)
	{
		// Slivers of light gather at the tip of the blade, faster and tighter as the cast nears
		const float K = static_cast<float>(P.T) / At;
		EvoScene::FV3 Base, Tip; Hero->GetBlade(Base, Tip);
		for (int32 I = 0; I < 18; ++I)
		{
			const float A = I * 2.4f + Clock * 5.f, H = FMath::Sin(I * 1.7f), R = 75.f * (1.f - K) * (0.5f + 0.5f * FMath::Fmod(I * 0.37f, 1.f)) + 3.f;
			EvoScene::FV3 V; V.X = FMath::Cos(A) * R; V.Y = FMath::Sin(A) * R; V.Z = H * R;
			EvoScene::FV3 Size; Size.X = 1.5f; Size.Y = 1.5f; Size.Z = 3.f + 4.f * K;
			EvoScene::FTurn Turn; Turn.Yaw = A * 57.f; Turn.Pitch = H * 60.f;
			Fx->Batch(I % 2 ? Color : Other, 8.f).Gem(Tip + V, Size, Turn);
		}
		Light = 14.f * K;
	}
	for (const Boa::FShot& S : Sim.Shots)
	{
		EvoScene::FTurn Turn; Turn.Yaw = BoaLook::Deg(FMath::Atan2(S.VY, S.VX)); Turn.Roll = Clock * 900.f;
		const FVector Place = BoaLook::At(S.X, S.Y, 118.0), Way = FVector(S.VX, S.VY, 0.0) * (BoaLook::Scale / Sim.C.T.ShotSpeed);
		const Boa::FSign* Own = S.Sign >= 0 ? &Sim.C.Signs[static_cast<size_t>(S.Sign)] : nullptr;
		const FString Look = Own ? Tables->SpellLook(*Own) : FString();
		const FLinearColor Bolt = Own ? Tables->SpellColor(*Own) : S.bSun ? Tables->PowerColor(Boa::EPrinciple::Heat) : BoaLook::Pale;
		if (Look == TEXT("Bell"))
		{
			EvoScene::FPlace Bell; Bell.At = BoaLook::Scene(Place); Bell.Turn.Yaw = Turn.Yaw; Bell.Turn.Pitch = -Clock * 620.f;
			Fx->Batch(Tables->Palette.Colors[EvoScene::S_Bronze], 0.f).Prism(Bell, 10, 34.f, 34.f, 24.f, 24.f, 14.f); Bell.At = Bell.Apply({ 0, 0, 14.f }); Fx->Batch(Tables->Palette.Colors[EvoScene::S_Bronze], 0.f).Prism(Bell, 10, 24.f, 24.f, 13.f, 13.f, 34.f);
			Linger(Place, 22.f, 1, Bolt, 6.f); Light = 9.f; continue;
		}
		if (Look == TEXT("Sword"))
		{
			EvoScene::FV3 Size; Size.X = 44.f; Size.Y = 1.6f; Size.Z = 5.f; Turn.Roll = 0.f; Fx->Batch(Bolt, 7.f).Gem(BoaLook::Scene(Place), Size, Turn);
			Size.X = 2.5f; Size.Y = 11.f; Size.Z = 2.5f; Fx->Batch(Tables->Palette.Colors[EvoScene::S_Gold], 0.f).Gem(BoaLook::Scene(Place - Way * 34.0), Size, Turn); Linger(Place - Way * 40.0, 5.f, 1, Bolt, 6.f); Light = 9.f; continue;
		}
		if (Look == TEXT("Ghost"))
		{
			EvoScene::FV3 Size; Size.X = Size.Y = 9.f; Size.Z = 13.f; Fx->Batch(BoaLook::Bright, 5.f).Gem(BoaLook::Scene(Place), Size, Turn);
			for (int32 I = 1; I < 5; ++I) { Size.X = Size.Y = 8.f - I * 1.4f; Size.Z = 9.f - I * 1.5f; Fx->Batch(Bolt, 8.f - I).Gem(BoaLook::Scene(Place - Way * (I * 20.0) + FVector(0, 0, 7.f * FMath::Sin(Clock * 11.f + I))), Size, Turn); }
			Light = 9.f; continue;
		}
		const float Big = S.bSun ? 2.3f : Own ? (Look == TEXT("Bullet") ? 0.8f : 0.95f) : 1.f;
		for (int32 I = 0; I < (Own ? 3 : 5); ++I)
		{
			EvoScene::FV3 Size; Size.X = (20.f - I * 3.f) * Big; Size.Y = Size.Z = (5.5f - I) * Big;
			Fx->Batch(Bolt, (S.bSun ? 13.f : 9.f) - I * 1.5f).Gem(BoaLook::Scene(Place - Way * (I * 13.0 * Big)), Size, Turn);
		}
		if (!Own || FMath::FRandRange(0.f, 1.f) < 0.3f) { Linger(Place, 4.f * Big, 1, Bolt, 5.f); }
		Light = S.bSun ? 16.f : 8.f;
	}
	if (!Sim.Cinders.empty())
	{
		EvoScene::FPart Outer, Core;
		for (size_t I = 0; I < Sim.Cinders.size(); ++I)
		{
			const Boa::FCinder& F = Sim.Cinders[I];
			if (F.Sign >= 0)
			{
				// Theirs: something falls, or something comes up
				const Boa::FSign& Own = Sim.C.Signs[static_cast<size_t>(F.Sign)]; const FString Shape = Tables->SpellLook(Own); const FLinearColor Hue = Tables->SpellColor(Own); const FVector Spot = BoaLook::At(F.X, F.Y); const float R = static_cast<float>(F.R) * static_cast<float>(BoaLook::Scale);
				if (F.T < 0.0)
				{
					if (Own.Kind == Boa::EKind::Rain && F.T > -0.45)
					{
						const float K = 1.f + static_cast<float>(F.T) / 0.45f, Big = Shape == TEXT("Sun") ? 34.f : 12.f; Ring(Spot, R * K, 5.f, Hue, 2.f + 3.f * K);
						EvoScene::FV3 Size; Size.X = Size.Y = Big * (Shape == TEXT("Sun") ? 1.f : 0.6f); Size.Z = Big * (Shape == TEXT("Sun") ? 1.f : 1.6f); EvoScene::FTurn Turn; Turn.Yaw = Clock * 300.f; Fx->Batch(Hue, 10.f).Gem(BoaLook::Scene(Spot + FVector(0, 0, 30.f + 620.f * (1.f - K * K))), Size, Turn);
					}
					continue;
				}
				if (F.T < Boa::Step * 2.5 && Dt > 0.f)
				{
					const bool bBone = Shape == TEXT("Bone"); const FLinearColor Made = bBone ? Tables->Palette.Colors[EvoScene::S_Bone] : Shape == TEXT("Bronze") ? Tables->Palette.Colors[EvoScene::S_Bronze] : Hue;
					Eruption(Spot, R * 0.8f, Shape == TEXT("Geyser") ? 7 : 5, bBone ? 130.f : Shape == TEXT("Geyser") ? 150.f : 70.f, Made, bBone ? 0.f : Shape == TEXT("Bronze") ? 1.f : 4.f, false); Shake = FMath::Max(Shake, 4.f);
					Fx->Burst(Spot + FVector(0, 0, 14), FVector(0, 0, 1), 9, 520.f, 0.6f, 5.f, 0.6f, Hue, 7.f);
				}
				if (Own.Power == Boa::EPrinciple::Water || Own.Power == Boa::EPrinciple::Cold) { continue; }
			}
			if (F.T < 0.0) { continue; }
			const float Size = 58.f * FMath::Min(1.f, static_cast<float>(F.Life)) * FMath::Min(1.f, static_cast<float>(F.T) * 7.f);
			for (int32 J = 0; J < 3; ++J)
			{
				const float A = J * 2.094f + static_cast<float>(I);
				EvoScene::AddFlame(Outer, Core, BoaLook::Scene(BoaLook::At(F.X, F.Y, 4.0) + FVector(FMath::Cos(A), FMath::Sin(A), 0) * 34.0), Size * (0.75f + 0.25f * J), Clock, static_cast<float>(I) * 3.f + J);
			}
			if (Dt > 0.f && FMath::FRandRange(0.f, 1.f) < Dt * 5.f) { Linger(BoaLook::At(F.X, F.Y, 20.0), 60.f, 1, BoaLook::Ember, 7.f); }
		}
		Fx->Batch(Tables->PowerColor(Boa::EPrinciple::Fire), 8.5f) = Outer;
		Fx->Batch(FLinearColor(1.f, 0.65f, 0.25f), 14.5f) = Core;
		Light = FMath::Max(Light, 10.f);
	}
	for (const Boa::FWell& W : Sim.Wells)
	{
		// A still pool in the ash, with rings drawn in toward its heart
		const FLinearColor Blue = W.Sign >= 0 ? Tables->SpellColor(Sim.C.Signs[static_cast<size_t>(W.Sign)]) : Tables->PowerColor(Boa::EPrinciple::Water);
		const float R = static_cast<float>(W.R * BoaLook::Scale), Fade = FMath::Clamp(static_cast<float>(W.Life), 0.f, 1.f);
		EvoScene::FV3 Center = BoaLook::Scene(BoaLook::At(W.X, W.Y, 3.0));
		Fx->Batch(Blue * 0.12f, 0.8f).Ring(Center, 0.f, R * Fade, 0.f, UE_TWO_PI, 48);
		Center.Z += 1.f;
		for (int32 I = 0; I < 3; ++I)
		{
			const float K = 1.f - FMath::Fmod(Clock * 0.45f + I / 3.f, 1.f);
			Fx->Batch(Blue, 3.f).Ring(Center, FMath::Max(0.f, R * K * Fade - 4.f), R * K * Fade, 0.f, UE_TWO_PI, 48);
		}
		Fx->Batch(Blue, 5.f).Ring(Center, FMath::Max(0.f, R * Fade - 7.f), R * Fade, 0.f, UE_TWO_PI, 48);
		if (Dt > 0.f && FMath::FRandRange(0.f, 1.f) < Dt * 16.f) { Linger(BoaLook::At(W.X, W.Y, 10.0), R * 0.8f, 1, Blue, 6.f); }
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
	for (int32 I = Pulses.Num() - 1; I >= 0; --I)
	{
		FPulse& P = Pulses[I];
		P.Age += Dt;
		if (P.Age > P.Life) { Pulses.RemoveAt(I); continue; }
		const float K = P.Age / P.Life, R = P.Radius * BoaLook::Out(K);
		Ring(P.At + FVector(0, 0, 2), R, 26.f * (1.f - K) + 2.f, P.Color, P.Glow);
	}
	for (int32 I = Slashes.Num() - 1; I >= 0; --I)
	{
		// One line of light through the air, and the cut it leaves in the floor
		FSlash& Cut = Slashes[I];
		Cut.Age += Dt;
		if (Cut.Age > 1.6f) { Slashes.RemoveAt(I); continue; }
		const FLinearColor Bare = Tables->PowerColor(Boa::EPrinciple::Essentialism);
		const FVector Side(-Cut.Way.Y, Cut.Way.X, 0.0), End = Cut.At + Cut.Way * Cut.Length;
		const float Floor = 9.f * (1.f - Cut.Age / 1.6f), Air = 34.f * FMath::Max(0.f, 1.f - Cut.Age / 0.22f);
		EvoScene::FV3 Up; Up.Z = 1.f;
		const FVector Rise(0, 0, 3), High(0, 0, 112);
		Fx->Batch(BoaLook::Ember, 5.5f).Face({ BoaLook::Scene(Cut.At + Rise), BoaLook::Scene(Cut.At + Cut.Way * (Cut.Length * 0.5f) + Side * Floor + Rise), BoaLook::Scene(End + Rise), BoaLook::Scene(Cut.At + Cut.Way * (Cut.Length * 0.5f) - Side * Floor + Rise) }, Up);
		if (Air > 0.f) { Fx->Batch(Bare, 14.f).Face({ BoaLook::Scene(Cut.At + High), BoaLook::Scene(Cut.At + Cut.Way * (Cut.Length * 0.5f) + Side * Air + High), BoaLook::Scene(End + High), BoaLook::Scene(Cut.At + Cut.Way * (Cut.Length * 0.5f) - Side * Air + High) }, Up); }
	}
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
		const FVector Eyes = LockedAt(); if (!Sim.B.bUnder) { Yaw = BoaLook::TurnTo(Yaw, FMath::Atan2(Eyes.Y - HeroAt.Y, Eyes.X - HeroAt.X), 5.f * Dt); }	// under the floor he is right beneath you
		Pitch = FMath::Lerp(Pitch, 0.34f, BoaLook::Near(2.4f, Dt));
	}
	// Pull in when a wall is behind the camera, and rise to look over the hero
	const float Full = static_cast<float>(Sim.C.T.CameraDistance), Flat = FMath::Cos(Pitch);
	const FVector Back(-FMath::Cos(Yaw), -FMath::Sin(Yaw), 0.0);
	float Room = 0.8f;
	for (float K = 0.8f; K <= Full; K += 0.2f)
	{
		const FVector At = HeroAt + Back * (K * Flat * 100.f);
		if (bBuildArena && !Clear(At)) { break; }
		Room = K;
	}
	CameraDistance = FMath::Lerp(CameraDistance, Room, BoaLook::Near(Room < CameraDistance ? 40.f : 3.7f, Dt));
	FVector WantLook = HeroAt + FVector(0, 0, 140);
	if (Sim.bLock && !Sim.B.bUnder) { WantLook = FMath::Lerp(WantLook, LockedAt() + FVector(0, 0, Sim.LockOn >= 0 ? 130 : Sim.C.Foe == Boa::EFoe::Vesna ? 140 : 230), 0.35); }
	else { WantLook = WantLook - Back * ((Full - CameraDistance) * 120.f); }	// with a wall behind, look ahead and not at the floor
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
	const bool bBell = P.Inside >= Sim.C.T.FloodCrawl;
	if (bBell)
	{
		// From the back of the bell, over the hero's shoulder, out through the crack
		const float Way = static_cast<float>(Sim.B.Face), Drift = Way + 0.62f + 0.06f * FMath::Sin(Clock * 0.6f);
		Yaw = Way; Eye = BossAt + FVector(-FMath::Cos(Drift) * 150.0, -FMath::Sin(Drift) * 150.0, 132.0) + FMath::VRand() * (Shake * 0.25f);
		Toward = BossAt + FVector(FMath::Cos(Way) * 60.0, FMath::Sin(Way) * 60.0, 158.0) - Eye; Toward = Toward / FMath::Max(1.0, Toward.Size()); bCameraPlaced = false;
	}
	const FRotator Look(FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(static_cast<float>(Toward.Z), -1.f, 1.f))), FMath::RadiansToDegrees(FMath::Atan2(Toward.Y, Toward.X)), 0);
	Camera->SetWorldLocationAndRotation(Eye, Look);

	// The browser measures the view top to bottom, Unreal side to side
	const float Want = 55.f + (bBell ? 14.f : 0.f) + (IsGale() ? 9.f : P.State == Boa::EPlayer::Roll ? 6.f : P.bSprint ? 4.f : 0.f) + (Sim.B.bActive && Sim.B.bAlive ? 4.f : 0.f) - (HeroFlash > 0.f ? 2.5f : 0.f) - Zoom;
	FieldOfView = FMath::Lerp(FieldOfView, Want, BoaLook::Near(6.f, Dt));
	Camera->SetFieldOfView(FMath::RadiansToDegrees(2.f * FMath::Atan2(FMath::Sin(FMath::DegreesToRadians(FieldOfView * 0.5f)) * Aspect, FMath::Cos(FMath::DegreesToRadians(FieldOfView * 0.5f)))));

	const EvoScene::FLook& L = Tables->Look;
	const float Health = static_cast<float>(P.HP / Sim.MaxHP());
	Dread = FMath::Lerp(Dread, L.LowHealthShare > 0.f ? FMath::Clamp(1.f - Health / L.LowHealthShare, 0.f, 1.f) : 0.f, BoaLook::Near(4.f, Dt));
	Flash = FMath::Max(0.f, Flash - Dt * 3.5f);
	FPostProcessSettings& Post = Camera->PostProcessSettings;
	Post.BloomIntensity = L.Bloom + Flash * 2.5f;
	Post.VignetteIntensity = L.Vignette + Dread * 0.6f + Calm * 0.35f + Gloom * 0.55f;
	Post.FilmGrainIntensity = L.Grain + Dread * 0.2f;
	Post.SceneFringeIntensity = L.Fringe + Dread * 1.5f + Flash * 3.f;
	const float Color = L.Saturation * (1.f - 0.75f * Dread) * (1.f - 0.5f * Calm);
	Post.ColorSaturation = FVector4(Color, Color, Color, 1.0);
	const float Gain = 1.f - 0.5f * Gloom;
	Post.ColorGain = FVector4(Gain, Gain, 1.f - 0.42f * Gloom, 1.0);
	Post.ColorContrast = FVector4(L.Contrast, L.Contrast, L.Contrast, 1.0);
}

#include "BoaGameRoute.inl"
#include "BoaGameSound.inl"
#include "BoaGameJourney.inl"
// ---------- For Blueprints ----------
FName ABoaPawn::GetHeroState() const
{
	const TCHAR* Names[] = { TEXT("Idle"), TEXT("Block"), TEXT("Roll"), TEXT("Light"), TEXT("Heavy"), TEXT("Cast"), TEXT("Heal"), TEXT("Hurt"), TEXT("GuardBreak"), TEXT("Dead") };
	return FName(Names[static_cast<int32>(Sim.P.State)]);
}
FName ABoaPawn::GetBossState() const
{
	const TCHAR* Names[] = { TEXT("Idle"), TEXT("Strike"), TEXT("Rest"), TEXT("Reel"), TEXT("Broken"), TEXT("Shift"), TEXT("Toll"), TEXT("Dead"), TEXT("Bait"), TEXT("Hop"), TEXT("Throw"), TEXT("Blink"), TEXT("Relight"), TEXT("Await"), TEXT("Requiem"), TEXT("Choir"), TEXT("Bury"), TEXT("Flood") };
	static_assert(UE_ARRAY_COUNT(Names) == static_cast<int32>(Boa::EBoss::Flood) + 1, "A boss state has no name");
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
	const bool bTouch = Pawn->bTouch;
	const float Edge = 60.f + (bTouch ? Pawn->TouchMargin : 0.f);	// clear of a notch
	const float HealthWide = static_cast<float>(Sim.MaxHP()) * 3.6f, StaminaWide = static_cast<float>(Sim.MaxStamina()) * 3.6f;
	Bar(Edge, 50, HealthWide, 18, Share(P.HPShown, Sim.MaxHP()), Pale);
	if (P.Rally > 0.0) { DrawRect(FLinearColor(0.75f, 0.2f, 0.03f), Edge * U, 50 * U, HealthWide * FMath::Min(1.f, Share(P.HP + P.Rally, Sim.MaxHP())) * U, 18 * U); }	// strike back in time and this returns
	DrawRect(Blood, Edge * U, 50 * U, HealthWide * Share(P.HP, Sim.MaxHP()) * U, 18 * U);
	Bar(Edge, 78, StaminaWide, 14, Share(P.Stamina, Sim.MaxStamina()), FLinearColor(0.05f, 0.33f, 0.1f));
	Bar(Edge, 102, static_cast<float>(Sim.MaxFocus()) * 3.3f, 14, Share(P.Focus, Sim.MaxFocus()), FLinearColor(0.03f, 0.12f, 0.55f));
	Text(FString::Printf(TEXT("%s     Flasks %d     Vig %.0f  End %.0f  Str %.0f  Int %.0f"), *Pawn->Tables->FormName(Sim), P.Flasks, Sim.C.Vigor, Sim.C.Endurance, Sim.C.Strength, Sim.C.Intelligence), Edge, 126, 24, BoaLook::Ink);

	{
		// The spell in hand, bright when it can be cast
		const bool bCan = Sim.CanCast(Sim.Held());
		FLinearColor Ready = Pawn->Tables->PowerColor(Sim.Lead()); Ready.A = bCan ? 1.f : 0.4f;
		DrawRect(Ready, Edge * U, 166 * U, 12 * U, 12 * U);
		Text(Pawn->Tables->ArtName(Sim, Sim.Held().Art), Edge + 22.f, 158, 24, bCan ? BoaLook::Ink : Dim);
		if (Sim.C.bBook && !Pawn->bEvolving)
		{
			// The whole book: one square for each spell, in its color, with the key that casts it
			const std::vector<Boa::FSpell> Book = Sim.Book(); const Boa::FSpell Held = Sim.Held();
			for (size_t I = 0; I < Book.size(); ++I)
			{
				const float X = Edge + static_cast<float>(I) * 46.f; const bool bHeld = Book[I].Art == Held.Art && (Held.Art != Boa::EArt::Free || Book[I].Which == Held.Which) && (Held.Art != Boa::EArt::Sign || Book[I].Sign == Held.Sign);
				FLinearColor Mark = Pawn->Tables->PowerColor(Sim.Lead(Book[I])); Mark.A = Sim.CanCast(Book[I]) ? 0.9f : 0.25f;
				if (bHeld) { DrawRect(BoaLook::Ink, (X - 3.f) * U, 193 * U, 44 * U, 44 * U); }
				DrawRect(Navy, X * U, 196 * U, 38 * U, 38 * U); DrawRect(Mark, (X + 3.f) * U, 199 * U, 32 * U, 32 * U);
				if (!bTouch) { Text(FString::Printf(TEXT("%d"), static_cast<int32>(I) + 1), X + 19.f, 201, 22, BoaLook::Ink, true); }
			}
		}
	}
	if (Pawn->bEvolving) { DrawEvolution(*Pawn, Wide); DrawTouch(*Pawn); return; }

	const Boa::FBoss& B = Sim.B;
	if (B.bActive && B.bAlive)
	{
		// The attack buttons need the bottom of a touch screen, so there his bar is at the top
		const float Long = bTouch ? 640.f : 840.f, X = (Wide - Long) * 0.5f;
		const float Top = !bTouch ? 924.f : X > Edge + FMath::Max(HealthWide, StaminaWide) + 30.f ? 36.f : 190.f;
		Text(B.Eaten == Boa::NoFood ? Pawn->Tables->Boss.Title : FString::Printf(TEXT("%s: %s %s"), *Pawn->Tables->Boss.Title, *Pawn->Tables->Say(TEXT("AteShort")), *Pawn->FoodTitle(B.Eaten)), X, Top, 28, BoaLook::Ink);
		Bar(X, Top + 38.f, Long, 16, Share(B.HPShown, B.MaxHP), Pale);
		DrawRect(Blood, X * U, (Top + 38.f) * U, Long * Share(B.HP, B.MaxHP) * U, 16 * U);
		Bar(X, Top + 62.f, Long, 6, B.State == Boa::EBoss::Broken ? 1.f : static_cast<float>(B.Posture) / 100.f, Gold);
	}
	if (Sim.bLock && !B.bUnder)
	{
		const FVector Screen = Project(Pawn->LockedAt() + FVector(0, 0, Pawn->LockedTall()));
		if (Screen.Z > 0.0) { DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.9f), static_cast<float>(Screen.X) - 4.f * U, static_cast<float>(Screen.Y) - 4.f * U, 8 * U, 8 * U); }
	}
	if (Sim.C.Map.bOn) { DrawRoad(*Pawn, Wide); }
	if (Sim.NearLantern() && !bTouch && !Sim.C.Map.bOn) { Text(Pawn->Tables->Say(B.bAlive ? TEXT("Rest") : TEXT("Again")), Wide * 0.5f, 800, 28, Gold, true); if (Pawn->CanSwap()) { Text(Pawn->Tables->Say(TEXT("Swap")), Wide * 0.5f, 834, 28, Gold, true); } }
	if (!Pawn->TesterTitle.IsEmpty())
	{
		Text(FString::Printf(TEXT("%s: %s     Deaths %d"), *Pawn->Tables->Say(TEXT("Watching")), *Pawn->TesterTitle, Pawn->Tester.Deaths), Edge, 196, 24, Gold);
		Text(Pawn->TesterHabit, Edge, 226, 22, BoaLook::Ink);
	}
	if (Pawn->MessageAge >= 0.f && Pawn->MessageAge < 2.8f) { FLinearColor Color = BoaLook::Ink; Color.A = FMath::Clamp((2.8f - Pawn->MessageAge) * 2.f, 0.f, 1.f); Text(Pawn->MessageText, Wide * 0.5f, bTouch ? 690.f : 870.f, 30, Color, true); }
	if (Pawn->BannerAge < 4.f)
	{
		const float Fade = FMath::Clamp(FMath::Min(Pawn->BannerAge * 4.f, (4.f - Pawn->BannerAge) * 1.5f), 0.f, 1.f);
		DrawRect(FLinearColor(0, 0, 0, 0.55f * Fade), 0, 300 * U, Canvas->ClipX, 150 * U);
		FLinearColor Main = Pawn->BannerColor, Sub = BoaLook::Ink; Main.A = Sub.A = Fade;
		Text(Pawn->BannerText, Wide * 0.5f, 316, 72, Main, true); Text(Pawn->BannerSub, Wide * 0.5f, 402, 28, Sub, true);
	}
	if (bTouch) { DrawTouch(*Pawn); return; }
	if (Pawn->bResting || Pawn->StoryPages.Num() > 0) { return; }
	if (!Pawn->bShowHelp) { Text(TEXT("H  Keys"), Wide - 160.f, 50, 22, Dim); return; }
	const FString Magic = Sim.C.bBook ? FString(TEXT("1, 2, 3  Your spells        X  Last spell        R  Shoot")) : Sim.Stage() > 0 ? FString::Printf(TEXT("X  %s     C  %s     R  Shoot"), *Pawn->Tables->ArtName(Sim, Sim.Held().Art), *Pawn->Tables->ArtName(Sim, Sim.Next())) : FString::Printf(TEXT("X  %s        R  Shoot"), *Pawn->Tables->ArtName(Sim, Sim.Held().Art));
	const TCHAR* Lines[] = {
		TEXT("WASD  Move        Mouse  Camera"), TEXT("Left click / J  Attack (three-hit chain)"), TEXT("Right click / K  Strong attack"), TEXT("Shift  Guard. Just in time: parry"),
		TEXT("Space  Dodge. Hold: sprint"), TEXT("Q / middle click  Lock on"), *Magic, TEXT("G  Weapon art      F  Flask"), TEXT("E  Rest, speak, read, ring"), Sim.C.Map.bOn ? TEXT("At an ember: levels, powers, fighters") : TEXT("Lantern:  C Class  V Build  T Evolve  N Boss  M Journey"), TEXT("T  Next spell        C  Cast the next one"), TEXT("P  Watch a playtester"), TEXT(""),
		TEXT("Gold edge: parry it"), TEXT("Red edge: roll through it"), TEXT("White ring: do not attack, wait"), TEXT("H  Hide this") };
	const float Left = Wide - 480.f;
	DrawRect(Navy, Left * U, 40 * U, 430 * U, (UE_ARRAY_COUNT(Lines) * 29 + 24) * U);
	float Y = 52.f;
	for (const TCHAR* Line : Lines) { Text(Line, Left + 20.f, Y, 22, BoaLook::Ink); Y += 29.f; }
}

// ---------- Touch ----------
void ABoaHUD::Disc(float X, float Y, float R, const FLinearColor& Color)
{
	FCanvasNGonItem Item(FVector2D(X * U, Y * U), FVector2D(R * U, R * U), 32, Color);
	Item.BlendMode = SE_BLEND_Translucent;
	Canvas->DrawItem(Item);
}
void ABoaHUD::DrawTouch(const ABoaPawn& Pawn)
{
	static const TCHAR* Names[] = { TEXT("Attack"), TEXT("Strong"), TEXT("Roll"), TEXT("Guard"), TEXT("Magic"), TEXT("Second"), TEXT("Shoot"), TEXT("Flask"), TEXT("Lock"), TEXT("Switch"),
		TEXT("Rest"), TEXT("Class"), TEXT("Build"), TEXT("Evolve"), TEXT("Watch"), TEXT("Take"), TEXT("Vow"), TEXT("Forget"), TEXT("Close"), TEXT("Boss") };
	static_assert(UE_ARRAY_COUNT(Names) == Boa::Touches, "Every touch button needs a name");
	const Boa::FSim& Sim = Pawn.Sim;
	const unsigned Shown = Pawn.TouchButtons();
	for (int32 I = 0; I < Boa::Touches; ++I)
	{
		const Boa::ETouch Which = static_cast<Boa::ETouch>(I);
		if (!(Shown & Boa::Bit(Which))) { continue; }
		const Boa::FTouchSpot At = Boa::FTouchPad::Spot(Which, Pawn.TouchWide, Pawn.TouchMargin);
		const bool bHeld = Pawn.Touch.Held(Which), bLit = Which == Boa::ETouch::Lock && Sim.bLock;
		FLinearColor Rim = Which == Boa::ETouch::Magic ? Pawn.Tables->PowerColor(Sim.Lead()) : bLit ? BoaLook::Gold : BoaLook::Ink;
		Rim.A = bHeld || bLit ? 0.8f : 0.3f;
		const FLinearColor Fill = Which == Boa::ETouch::Light || Which == Boa::ETouch::Heavy ? FLinearColor(0.16f, 0.012f, 0.02f, 0.62f) : FLinearColor(0.01f, 0.008f, 0.02f, 0.62f);
		Disc(At.X, At.Y, At.R, Rim);
		Disc(At.X, At.Y, At.R - 5.f, Fill);
		const FString Name = Which == Boa::ETouch::Flask ? FString::Printf(TEXT("Flask %d"), Sim.P.Flasks) : Which == Boa::ETouch::Watch && !Pawn.TesterTitle.IsEmpty() ? FString(TEXT("Next")) : FString(Names[I]);
		const float Size = At.R > 90.f ? 32.f : 26.f;
		Text(Name, At.X, At.Y - Size * 0.5f, Size, BoaLook::Ink, true);
	}
	if (Pawn.Touch.bStick)
	{
		Disc(Pawn.Touch.StickX, Pawn.Touch.StickY, Boa::FTouchPad::StickReach, FLinearColor(0.85f, 0.82f, 0.75f, 0.12f));
		Disc(Pawn.Touch.KnobX, Pawn.Touch.KnobY, 62.f, FLinearColor(0.85f, 0.82f, 0.75f, 0.35f));
	}
}

// The ring of eight powers. Its lines are as thick as each power would be strong in you.
void ABoaHUD::DrawEvolution(const ABoaPawn& Pawn, float Wide)
{
	const Boa::FSim& Sim = Pawn.Sim;
	const UBoaTables& Tables = *Pawn.Tables;
	const Boa::EPrinciple Pick = Pawn.Picked(), Own = Sim.C.Principle;
	const FLinearColor Color = Tables.PowerColor(Pick), Dim(0.42f, 0.4f, 0.4f), Gold(0.87f, 0.392f, 0.03f);
	const float CX = Wide * 0.3f, CY = 560.f;
	const auto Percent = [](double Share) { return FString::Printf(TEXT("%d%%"), FMath::RoundToInt32(static_cast<float>(Share) * 100.f)); };
	DrawRect(FLinearColor(0.004f, 0.003f, 0.006f, 0.86f), 0, 0, Canvas->ClipX, Canvas->ClipY);
	Text(Tables.Say(Sim.Stage() > 0 ? TEXT("DeepenTitle") : TEXT("EvolveTitle")), Wide * 0.5f, 70, 54, BoaLook::Ink, true);
	const auto Spot = [&](int32 I) { const Boa::FTouchSpot At = Boa::RingSpot(I, static_cast<int32>(Own), Wide); return FVector2D(At.X, At.Y); };
	for (int32 I = 0; I < Boa::Powers; ++I)
	{
		const Boa::EPrinciple Power = static_cast<Boa::EPrinciple>(I);
		const FVector2D At = Spot(I);
		FLinearColor Line = Tables.PowerColor(Power); Line.A = Power == Pick ? 1.f : 0.3f;
		DrawLine(CX * U, CY * U, static_cast<float>(At.X) * U, static_cast<float>(At.Y) * U, Line, (1.f + 7.f * FMath::Min(1.4f, static_cast<float>(Sim.Peek(Power, false)))) * U);
	}
	for (int32 I = 0; I < Boa::Powers; ++I)
	{
		const Boa::EPrinciple Power = static_cast<Boa::EPrinciple>(I);
		const FVector2D At = Spot(I);
		const float X = static_cast<float>(At.X), Y = static_cast<float>(At.Y), Edge = Power == Pick ? 6.f : Sim.Has(Power) ? 4.f : 2.f;
		const bool bShut = Sim.Stage() > 0 && !Sim.Has(Power);
		FLinearColor Frame = Tables.PowerColor(Power); Frame.A = bShut ? 0.25f : 1.f;
		DrawRect(Frame, (X - 78.f - Edge) * U, (Y - 36.f - Edge) * U, (156.f + 2.f * Edge) * U, (72.f + 2.f * Edge) * U);
		DrawRect(FLinearColor(0.011f, 0.008f, 0.009f, 1.f), (X - 78.f) * U, (Y - 36.f) * U, 156.f * U, 72.f * U);
		Text(Tables.PowerInfo(Power).Title, X, Y - 29.f, 25, bShut ? Dim : BoaLook::Ink, true);
		Text(Percent(Sim.Peek(Power, false)), X, Y + 2.f, 25, Frame, true);
	}
	Text(FString::Printf(TEXT("%d / 3"), Sim.Stage()), CX, CY - 18.f, 34, BoaLook::Ink, true);

	const FBoaPowersRow& Info = Tables.PowerInfo(Pick);
	const float X = Wide * 0.55f;
	const int32 Gap = Boa::RingGap(Own, Pick);
	float Y = 230.f;
	const auto Say = [&](const FString& Words, float Size, const FLinearColor& Ink) { Text(Words, X, Y, Size, Ink); Y += Size * 1.55f; };
	Say(Pick == Own ? FString(TEXT("True ")) + *Tables.Hero.Short : Info.Adjective + TEXT(" ") + *Tables.Hero.Short, 46, Color);
	Say(FString::Printf(TEXT("%s: %s"), *Tables.FusionName(Own, Pick), Pick == Own ? *FString::Printf(TEXT("%s at nearly double strength"), *Info.Art) : *FString::Printf(TEXT("%s and %s in one cast"), *Tables.PowerInfo(Own).Art, *Info.Art)), 27, Gold);
	Y += 14.f;
	Say(Info.Art, 30, BoaLook::Ink); Say(Info.Does, 24, BoaLook::Ink);
	Y += 14.f;
	Say(TEXT("Always on"), 30, BoaLook::Ink); Say(Info.AlwaysOn, 24, BoaLook::Ink);
	Y += 14.f;
	Say(Tables.Say(Pick == Own ? TEXT("Pure") : Gap == 4 ? TEXT("Opposite") : Gap == 1 ? TEXT("Close") : TEXT("Far")), 24, Dim);
	if (Sim.bBossGift && Pick == Sim.GiftOf) { Say(Tables.Say(TEXT("Gifted")), 24, Gold); }
	if (Sim.MayVow(Pick)) { Say(Tables.Say(Pawn.bTouch ? TEXT("VowTouch") : TEXT("Vow")), 24, Gold); }
	Say(Sim.Points > 0 ? FString::Printf(TEXT("Evolutions left: %d"), Sim.Points) : Tables.Say(TEXT("NoPoints")), 26, Gold);
	if (!Pawn.bTouch) Text(Tables.Say(TEXT("EvolveKeys")), Wide * 0.5f, 990, 26, Dim, true);
}

ABoaGameMode::ABoaGameMode()
{
	DefaultPawnClass = ABoaPawn::StaticClass();
	HUDClass = ABoaHUD::StaticClass();
}
