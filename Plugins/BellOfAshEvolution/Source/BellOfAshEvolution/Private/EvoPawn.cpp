#include "EvoPawn.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"
#include "EvoTables.h"
#include "EvoVisuals.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "ResonanceComponent.h"

namespace EvoLook
{
	static const FLinearColor Shard(0.57f, 0.66f, 0.79f);
	static const FLinearColor Torch(1.0f, 0.145f, 0.012f);
	static const FLinearColor Gold(0.87f, 0.392f, 0.03f);
	static const FLinearColor Cyan(0.159f, 0.807f, 0.578f);
	static FVector At(const Evo::FV2& V, double Z = 0.0) { return FVector(V.X, V.Y, Z); }
	static EvoScene::FV3 Scene(const Evo::FV2& V, float Z = 0.f) { EvoScene::FV3 Out; Out.X = V.X; Out.Y = V.Y; Out.Z = Z; return Out; }
	static float Ease(float K) { K = FMath::Clamp(K, 0.f, 1.f); return K * K * (3.f - 2.f * K); }
}

AEvoPawn::AEvoPawn()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(RootComponent);
	// Fixed exposure, so colors read the same in any project
	Camera->PostProcessSettings.bOverride_AutoExposureMinBrightness = true;
	Camera->PostProcessSettings.bOverride_AutoExposureMaxBrightness = true;
	Camera->PostProcessSettings.AutoExposureMinBrightness = 1.f;
	Camera->PostProcessSettings.AutoExposureMaxBrightness = 1.f;
	Camera->PostProcessSettings.bOverride_BloomIntensity = true;
	Camera->PostProcessSettings.bOverride_VignetteIntensity = true;
	Camera->PostProcessSettings.bOverride_FilmGrainIntensity = true;
	Camera->PostProcessSettings.bOverride_SceneFringeIntensity = true;
	Camera->PostProcessSettings.bOverride_ColorSaturation = true;
	Camera->PostProcessSettings.bOverride_ColorContrast = true;
	Camera->PostProcessSettings.bOverride_MotionBlurAmount = true;
	Camera->PostProcessSettings.MotionBlurAmount = 0.f;
	AuraLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("AuraLight"));
	AuraLight->SetupAttachment(RootComponent);
	// Low, so it lights the floor and the hem of the cloak rather than burning out the hood
	AuraLight->SetRelativeLocation(FVector(0, 0, 28));
	AuraLight->IntensityUnits = ELightUnits::Candelas;
	AuraLight->Intensity = 0.f;
	AuraLight->CastShadows = false;
	AuraLight->VolumetricScatteringIntensity = 4.f;
	Resonance = CreateDefaultSubobject<UResonanceComponent>(TEXT("Resonance"));
	bUseControllerRotationYaw = false;
}

void AEvoPawn::BeginPlay()
{
	Super::BeginPlay();
	Tables = NewObject<UEvoTables>(this);
	bReady = Tables->Load(TEXT("Nameless"));
	for (const FString& Problem : Tables->Problems) { UE_LOG(LogTemp, Error, TEXT("Bell of Ash: %s"), *Problem); }
	if (!bReady) { return; }

	Tables->Apply(Sim.C, Resonance->Core);
	Sim.Res = &Resonance->Core;
	Sim.Start(static_cast<uint32>(FMath::Rand()) + 1u);
	Camera->SetFieldOfView(Sim.C.T.CameraFOV);
	CameraPitch = Sim.C.T.CameraPitch;

	UWorld* World = GetWorld();
	Fx = World->SpawnActor<AEvoFx>();
	BuildArena();
	Body = World->SpawnActor<AEvoFighterVisual>();
	Body->Show(EvoScene::BuildNameless(), Tables->Palette);
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		PC->SetInputMode(FInputModeGameOnly());
		PC->SetShowMouseCursor(false);
	}
}

void AEvoPawn::BuildArena()
{
	if (Arena) { Arena->Destroy(); }
	Arena = GetWorld()->SpawnActor<AEvoArena>();
	Arena->Build(Sim.C.T.ArenaRadius, FVector(Sim.C.T.EmberX, Sim.C.T.EmberY, 0), *Tables);
	AuraLight->SetAttenuationRadius(FMath::Max(50.f, Tables->Look.AuraReach));
}

void AEvoPawn::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bReady) { return; }
	const float Dt = FMath::Min(DeltaSeconds, 0.1f);
	MessageAge += Dt; BannerAge += Dt;

	ReadInput(Dt);
	PlaytestKeys();

	// Fixed steps keep parry and roll timing identical at any frame rate
	constexpr float StepTime = 1.f / 120.f;
	Accumulator += Dt;
	while (Accumulator >= StepTime)
	{
		Accumulator -= StepTime;
		Sim.Step(StepTime, Input);
		const Evo::FInput Held = Input;
		Input = Evo::FInput();
		Input.Move = Held.Move; Input.bSprint = Held.bSprint; Input.bGuard = Held.bGuard;
	}
	HandleEvents();
	Clock += Dt;
	UpdateMood(Dt);
	UpdateBodies(Dt);
	UpdateTrail(Dt);
	UpdateAura(Dt);
	DrawTells();
	Arena->Breathe(*Fx, Tables->Look, Mood, MoodAmount * Tables->Look.MoodShift, Clock);
	Fx->DrawMotes(EvoLook::At(Sim.P.Pos), Tables->Look, FMath::Lerp(EvoLook::Torch, Mood, MoodAmount * Tables->Look.MoodShift), 5.f, Clock);
	Fx->StepSparks(Dt);
	Fx->Commit();
	UpdateCamera(Dt);
}

// ---------- Input ----------
void AEvoPawn::ReadInput(float DeltaSeconds)
{
	const APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC) { return; }
	const auto Down = [PC](const FKey& Key) { return PC->IsInputKeyDown(Key); };
	const auto Pressed = [PC](const FKey& Key) { return PC->WasInputKeyJustPressed(Key); };
	const Evo::FTuning& T = Sim.C.T;

	// Camera: mouse, arrow keys or right stick
	float MouseX = 0.f, MouseY = 0.f;
	PC->GetInputMouseDelta(MouseX, MouseY);
	const float StickX = PC->GetInputAnalogKeyState(EKeys::Gamepad_RightX), StickY = PC->GetInputAnalogKeyState(EKeys::Gamepad_RightY);
	const float KeyX = (Down(EKeys::Right) ? 1.f : 0.f) - (Down(EKeys::Left) ? 1.f : 0.f) + (FMath::Abs(StickX) > 0.2f ? StickX : 0.f);
	const float KeyY = (Down(EKeys::Up) ? 1.f : 0.f) - (Down(EKeys::Down) ? 1.f : 0.f) + (FMath::Abs(StickY) > 0.2f ? StickY : 0.f);
	CameraYaw += MouseX * T.CameraMouseSpeed + KeyX * T.CameraKeySpeed * DeltaSeconds;
	CameraPitch = FMath::Clamp(CameraPitch + MouseY * T.CameraMouseSpeed + KeyY * T.CameraKeySpeed * 0.6f * DeltaSeconds, -65.f, 10.f);

	// Movement, turned to face the way the camera looks
	FVector2D Move((Down(EKeys::W) ? 1 : 0) - (Down(EKeys::S) ? 1 : 0), (Down(EKeys::D) ? 1 : 0) - (Down(EKeys::A) ? 1 : 0));
	const FVector2D Stick(PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftY), PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftX));
	if (Stick.Size() > 0.2) { Move += Stick; }
	if (Move.Size() > 1.0) { Move.Normalize(); }
	const FVector World = FRotator(0, CameraYaw, 0).RotateVector(FVector(Move.X, Move.Y, 0));
	Input.Move.X = static_cast<float>(World.X);
	Input.Move.Y = static_cast<float>(World.Y);
	Input.bSprint = Down(EKeys::LeftShift) || Down(EKeys::RightShift) || Down(EKeys::Gamepad_LeftThumbstick);
	Input.bGuard = Down(EKeys::LeftControl) || Down(EKeys::RightControl) || Down(EKeys::G) || Down(EKeys::Gamepad_LeftShoulder);

	// Presses stay set until a rules step has seen them
	Input.bLight |= Pressed(EKeys::J) || Pressed(EKeys::LeftMouseButton) || Pressed(EKeys::Gamepad_RightShoulder);
	Input.bHeavy |= Pressed(EKeys::K) || Pressed(EKeys::RightMouseButton) || Pressed(EKeys::Gamepad_RightTrigger);
	Input.bRoll |= Pressed(EKeys::SpaceBar) || Pressed(EKeys::Gamepad_FaceButton_Right);
	Input.bParry |= Pressed(EKeys::C) || Pressed(EKeys::Gamepad_LeftTrigger);
	Input.bMagic |= Pressed(EKeys::R) || Pressed(EKeys::Gamepad_FaceButton_Top);
	Input.bHeal |= Pressed(EKeys::F) || Pressed(EKeys::Gamepad_FaceButton_Left);
	Input.bGone |= Pressed(EKeys::V) || Pressed(EKeys::Gamepad_DPad_Right);
	Input.bKindle |= Pressed(EKeys::T) || Pressed(EKeys::Gamepad_DPad_Up);
	Input.bLock |= Pressed(EKeys::Q) || Pressed(EKeys::Tab) || Pressed(EKeys::Gamepad_RightThumbstick);
	Input.bUse |= Pressed(EKeys::E) || Pressed(EKeys::Gamepad_FaceButton_Bottom);
	Input.bSwap |= Pressed(EKeys::X) || Pressed(EKeys::Gamepad_DPad_Down);
}

void AEvoPawn::PlaytestKeys()
{
	const APlayerController* PC = Cast<APlayerController>(GetController());
	if (!PC) { return; }
	Evo::FResonance& R = Resonance->Core;
	if (PC->WasInputKeyJustPressed(EKeys::H)) { bShowHelp = !bShowHelp; }
	if (PC->WasInputKeyJustPressed(EKeys::Seven)) { R.SetRank(Evo::Stillness, R.Rank[Evo::Stillness] + 1); }
	if (PC->WasInputKeyJustPressed(EKeys::Eight)) { R.SetRank(Evo::Wind, R.Rank[Evo::Wind] + 1); }
	if (PC->WasInputKeyJustPressed(EKeys::Nine)) { R.SetRank(Evo::Fire, R.Rank[Evo::Fire] + 1); }
	if (PC->WasInputKeyJustPressed(EKeys::Zero)) { R.ResetProgress(); ShowMessage(TEXT("Playtest: ranks reset")); }
	if (PC->WasInputKeyJustPressed(EKeys::L))
	{
		// Load into a fresh object first, so a typo in a table cannot break the running game
		UEvoTables* Fresh = NewObject<UEvoTables>(this);
		if (Fresh->Load(TEXT("Nameless")))
		{
			Tables = Fresh;
			Tables->Apply(Sim.C, R);
			Sim.P.MaxHP = Sim.C.Class.Vitality; Sim.P.MaxStamina = Sim.C.Class.Stamina; Sim.P.MaxMagic = Sim.C.Class.Magic;
			Sim.P.HP = FMath::Min(Sim.P.HP, Sim.P.MaxHP);
			Camera->SetFieldOfView(Sim.C.T.CameraFOV);
			BuildArena();
			ShowMessage(TEXT("Playtest: tables reloaded"));
		}
		else { ShowMessage(TEXT("Playtest: tables have an error, kept the old numbers")); }
		for (const FString& Problem : Fresh->Problems) { UE_LOG(LogTemp, Error, TEXT("Bell of Ash: %s"), *Problem); }
	}
}

// ---------- What happened this frame ----------
void AEvoPawn::ShowMessage(const FString& Text) { MessageText = Text; MessageAge = 0.f; }

void AEvoPawn::Burst(const FVector& Location, const Evo::FV2& Direction, int32 Count, float Speed, float Spread, float Size, float Life, const FLinearColor& Color, float Glow)
{
	Fx->Burst(Location, EvoLook::At(Direction), Count, Speed, Spread, Size, Life, Color, Glow);
}

void AEvoPawn::HandleEvents()
{
	const Evo::FTuning& T = Sim.C.T;
	const TArray<Evo::FEvent> Events(Sim.Events.data(), static_cast<int32>(Sim.Events.size()));
	Sim.Events.clear();
	for (const Evo::FEvent& E : Events)
	{
		const FVector Chest = EvoLook::At(E.Pos, 110.0);
		switch (E.Type)
		{
		case Evo::EEv::Hit:
			Burst(Chest, E.Dir, FMath::RoundToInt32(T.SparksLight), 520.f, 0.6f, 5.f, 0.45f, EvoLook::Gold, 7.f);
			Shake = FMath::Max(Shake, T.ShakeLight);
			PlayTone(EEvoSound::Whack, 0.8f);
			break;
		case Evo::EEv::HeavyHit:
			Burst(Chest, E.Dir, FMath::RoundToInt32(T.SparksHeavy), 760.f, 0.7f, 7.f, 0.55f, EvoLook::Torch, 7.f);
			Shake = FMath::Max(Shake, T.ShakeHeavy);
			PlayTone(EEvoSound::Whack, 1.f);
			break;
		case Evo::EEv::FoeDied:
			++Kills;
			Burst(EvoLook::At(E.Pos, 90.0), E.Dir, FMath::RoundToInt32(T.DeathPieces), 480.f, 0.9f, 20.f, 1.4f, FLinearColor(0.095f, 0.072f, 0.117f), 0.f);
			Burst(EvoLook::At(E.Pos, 100.0), E.Dir, FMath::RoundToInt32(T.DeathPieces), 300.f, 1.2f, 6.f, 1.6f, EvoLook::Torch, 9.f);
			break;
		case Evo::EEv::Parry:
			Burst(Chest, E.Dir, FMath::RoundToInt32(T.SparksHeavy), 640.f, 1.2f, 4.f, 0.4f, FLinearColor::White, 7.f);
			Rings.Add({ EvoLook::At(E.Pos, 3.0), 220.f, FLinearColor::White, 0.f, 0.35f });
			Shake = FMath::Max(Shake, T.ShakeLight);
			PlayTone(EEvoSound::Clang, 1.f);
			break;
		case Evo::EEv::Block:
			Burst(Chest, E.Dir, FMath::RoundToInt32(T.SparksLight * 0.5f), 420.f, 1.f, 4.f, 0.3f, EvoLook::Gold, 7.f);
			PlayTone(EEvoSound::Clang, 0.5f);
			break;
		case Evo::EEv::GuardBreak:
		case Evo::EEv::Hurt:
			Burst(Chest, E.Dir, FMath::RoundToInt32(T.SparksLight), 480.f, 0.7f, 5.f, 0.4f, FLinearColor(0.27f, 0.014f, 0.012f), 7.f);
			Shake = FMath::Max(Shake, T.ShakeHeavy);
			PlayTone(EEvoSound::Whack, 1.f);
			break;
		case Evo::EEv::Burst:
			Rings.Add({ EvoLook::At(E.Pos, 4.0), E.Value, EvoLook::Torch, 0.f, 0.4f });
			Burst(EvoLook::At(E.Pos, 60.0), E.Dir, FMath::RoundToInt32(T.SparksHeavy), 700.f, 1.4f, 9.f, 0.6f, EvoLook::Torch, 7.f);
			break;
		case Evo::EEv::Reave:
			Rings.Add({ EvoLook::At(E.Pos, 4.0), E.Value, EvoLook::Cyan, 0.f, 0.45f });
			break;
		case Evo::EEv::Gone:
			Rings.Add({ EvoLook::At(E.Pos, 4.0), 130.f, FLinearColor(0.27f, 0.87f, 0.53f), 0.f, 0.35f });
			break;
		case Evo::EEv::Kindle:
			Rings.Add({ EvoLook::At(E.Pos, 4.0), 160.f, EvoLook::Torch, 0.f, 0.4f });
			break;
		case Evo::EEv::Heal:
			Rings.Add({ EvoLook::At(E.Pos, 4.0), 110.f, EvoLook::Gold, 0.f, 0.5f });
			break;
		case Evo::EEv::PlayerDied:
			++Deaths;
			BannerText = Tables->Message(TEXT("YouDied")); BannerSub.Reset(); BannerColor = FLinearColor(0.45f, 0.02f, 0.02f); BannerAge = 0.f;
			break;
		case Evo::EEv::RankUp:
			if (const FEvoPrincipleInfo* Info = Tables->FindPrinciple(E.Index))
			{
				const int32 NewRank = FMath::RoundToInt32(E.Value);
				BannerText = FString::Printf(TEXT("%s: %s"), *Info->Row.DisplayName, *Info->RankNames[NewRank]);
				BannerSub = NewRank == Info->Row.TechniqueRank
					? FString::Printf(TEXT("%s (%s)"), *Info->Row.TechniqueName, *Info->Row.TechniqueHint) : Info->Row.Meaning;
				BannerColor = Info->Color; BannerAge = 0.f;
				PlayTone(EEvoSound::Bell, 1.f);
				Resonance->OnRankUp.Broadcast(static_cast<EEvoPrinciple>(E.Index), NewRank);
				UE_LOG(LogTemp, Display, TEXT("Bell of Ash: %s reached rank %d after %.0f s of play"), *Info->Row.DisplayName, NewRank, GetWorld()->GetTimeSeconds());
			}
			break;
		case Evo::EEv::Message:
			ShowMessage(Tables->Message(UTF8_TO_TCHAR(E.Text)));
			break;
		default: break;
		}
	}
}

// Short synthesized sounds, so the test needs no audio files
void AEvoPawn::PlayTone(EEvoSound Kind, float Volume)
{
	const Evo::FTuning& T = Sim.C.T;
	EvoAudio::Play(this, Kind, Volume * T.WhackVolume, 1.f + FMath::FRandRange(-T.WhackPitchVary, T.WhackPitchVary));
}

// ---------- Bodies ----------
void AEvoPawn::UpdateBodies(float DeltaSeconds)
{
	using namespace Evo;
	const FPlayer& Me = Sim.P;
	const FTuning& T = Sim.C.T;
	SetActorLocation(EvoLook::At(Me.Pos));

	float Yaw = 25.f, Pitch = -28.f, Lean = FMath::Min(1.f, Me.Vel.Len() / FMath::Max(1.f, T.SprintSpeed)) * -14.f, Spin = 0.f;
	if (Me.State == EPS::Attack)
	{
		const FAttackNums& A = Me.bHeavy ? Sim.C.Heavy : Sim.C.Light;
		const float Side = static_cast<float>(Me.Side), Wide = Me.bHeavy ? 130.f : 105.f;
		if (Me.T < A.WindUp) { const float K = EvoLook::Ease(Me.T / A.WindUp); Yaw = FMath::Lerp(25.f, -Wide * Side, K); Pitch = FMath::Lerp(-28.f, Me.bHeavy ? 25.f : 5.f, K); Lean = 6.f * K; }
		else
		{
			const int32 Sweep = FMath::Clamp(FMath::FloorToInt32((Me.T - A.WindUp) / FMath::Max(0.01f, A.HitGap)), 0, A.Hits - 1);
			const float K = EvoLook::Ease((Me.T - A.WindUp - Sweep * A.HitGap) / A.Active);
			Yaw = FMath::Lerp(-Wide * Side, Wide * Side, K); Pitch = 0.f; Lean = -14.f;
		}
	}
	else if (Me.State == EPS::Parry) { Yaw = -45.f; Pitch = 55.f; }
	else if (Me.State == EPS::Reave || Me.State == EPS::Kindle) { Yaw = 0.f; Pitch = 80.f; }
	else if (Me.State == EPS::Heal) { Lean = 10.f; Pitch = -60.f; }
	else if (Me.State == EPS::Stagger) { Lean = 16.f; Pitch = -50.f; }
	else if (Me.State == EPS::Dead) { Lean = 85.f * EvoLook::Ease(Me.T / 0.5f); }
	else if (Me.State == EPS::Roll) { Spin = -1.f - 358.f * FMath::Clamp(Me.T / T.RollTime, 0.f, 1.f); }
	else if (Me.State == EPS::Gone) { Lean = -40.f; }
	else if (Me.bGuard) { Yaw = -70.f; Pitch = 40.f; }
	Body->Animate(EvoLook::At(Me.Pos), FMath::RadiansToDegrees(Me.Face), Yaw, Pitch, Lean, Spin, Tables->Look.CloakTrail, Me.Freeze > 0.f ? 0.f : DeltaSeconds);
	if (Me.Flash > 0.f) { Body->SetTint(FLinearColor(0.6f, 0.02f, 0.02f), 0.8f); }
	else if (Me.State == EPS::Gone) { Body->SetTint(FLinearColor(0.27f, 0.87f, 0.53f), 0.85f); }
	else { Body->SetTint(FLinearColor::Black, 0.f); }
	const bool bKindled = Me.KindleT > 0.f;
	TrailColor = bKindled ? EvoLook::Torch : Sim.BreathReady() || Me.bBreathStrike ? FLinearColor::White : FMath::Lerp(EvoLook::Shard, Mood, MoodAmount * 0.8f);
	Body->SetBlade(bKindled ? EvoLook::Torch : EvoLook::Shard, bKindled ? 9.f : Sim.BreathReady() ? 5.f : Tables->Palette.Glow[EvoScene::S_Shard]);
	if (bKindled)
	{
		// Fire crawls along the kindled blade
		EvoScene::FV3 Base, Tip;
		Body->GetBlade(Base, Tip);
		EvoScene::FPart Outer, Core;
		for (int32 I = 0; I < 5; ++I) { EvoScene::AddFlame(Outer, Core, Base + (Tip - Base) * (I / 4.f), 15.f, Clock, I * 2.f); }
		Fx->Batch(EvoLook::Torch, 8.f) = Outer;
	}

	TSet<int32> Alive;
	for (const FFoe& F : Sim.Foes)
	{
		Alive.Add(F.Id);
		TObjectPtr<AEvoFighterVisual>& Foe = FoeBodies.FindOrAdd(F.Id);
		if (!Foe) { Foe = GetWorld()->SpawnActor<AEvoFighterVisual>(); Foe->Show(EvoScene::BuildHollow(), Tables->Palette); }
		const FAttackNums& A = Sim.FoeAttack(F);
		float FoeYaw = 20.f, FoePitch = -35.f, FoeLean = F.State == EFS::Approach ? -5.f : 0.f;
		if (F.State == EFS::WindUp)
		{
			const float K = EvoLook::Ease(F.T / A.WindUp);
			FoeYaw = F.bOverhead ? 0.f : FMath::Lerp(20.f, 125.f, K);
			FoePitch = F.bOverhead ? FMath::Lerp(-35.f, 125.f, K) : FMath::Lerp(-35.f, 5.f, K);
			FoeLean = 9.f * K;
		}
		else if (F.State == EFS::Active || F.State == EFS::Recover)
		{
			const float K = F.State == EFS::Active ? EvoLook::Ease(F.T / A.Active) : 1.f;
			FoeYaw = F.bOverhead ? 0.f : FMath::Lerp(125.f, -90.f, K);
			FoePitch = F.bOverhead ? FMath::Lerp(125.f, -35.f, K) : 0.f;
			FoeLean = -16.f;
		}
		else if (F.State == EFS::Stagger) { FoeLean = 18.f; FoeYaw = 60.f; FoePitch = -60.f; }
		Foe->Animate(EvoLook::At(F.Pos), FMath::RadiansToDegrees(F.Face), FoeYaw, FoePitch, FoeLean, 0.f, Tables->Look.CloakTrail, F.Freeze > 0.f ? 0.f : DeltaSeconds);
		if (F.Flash > 0.f) { Foe->SetTint(FLinearColor::White, 1.f); }
		else if (F.BurnT > 0.f)
		{
			Foe->SetTint(EvoLook::Torch, 0.3f);
			EvoScene::AddAura(Fx->Batch(EvoLook::Torch, 9.f), 2, EvoLook::Scene(F.Pos), 16, Clock + F.Id);
		}
		else { Foe->SetTint(FLinearColor::Black, 0.f); }
	}
	for (auto It = FoeBodies.CreateIterator(); It; ++It)
	{
		if (!Alive.Contains(It.Key()))
		{
			if (It.Value()) { It.Value()->Destroy(); }
			It.RemoveCurrent();
		}
	}
}

// ---------- Living light ----------
void AEvoPawn::UpdateMood(float DeltaSeconds)
{
	const Evo::FResonance& R = Resonance->Core;
	const FEvoPrincipleInfo* Info = Tables->FindPrinciple(R.Home);
	const float Blend = 1.f - FMath::Exp(-1.5f * DeltaSeconds);
	if (Info) { Mood = MoodAmount < 0.01f ? Info->Color : FMath::Lerp(Mood, Info->Color, Blend); }
	MoodAmount = FMath::Lerp(MoodAmount, Info ? R.Rank[R.Home] / 3.f : 0.f, Blend);

	// The world drains of color as you near death
	const EvoScene::FLook& Look = Tables->Look;
	const float Health = Sim.P.HP / FMath::Max(1.f, Sim.P.MaxHP);
	const float Want = Look.LowHealthShare > 0.f ? FMath::Clamp(1.f - Health / Look.LowHealthShare, 0.f, 1.f) : 0.f;
	Dread = FMath::Lerp(Dread, Want, 1.f - FMath::Exp(-4.f * DeltaSeconds));
	const float Beat = Dread * 0.15f * FMath::Sin(Clock * 6.f);
	FPostProcessSettings& Post = Camera->PostProcessSettings;
	Post.BloomIntensity = Look.Bloom;
	Post.VignetteIntensity = Look.Vignette + Dread * 0.6f + Beat;
	Post.FilmGrainIntensity = Look.Grain + Dread * 0.2f;
	Post.SceneFringeIntensity = Look.Fringe + Dread * 1.5f;
	const float Saturation = Look.Saturation * (1.f - 0.75f * Dread);
	Post.ColorSaturation = FVector4(Saturation, Saturation, Saturation, 1.0);
	Post.ColorContrast = FVector4(Look.Contrast, Look.Contrast, Look.Contrast, 1.0);
}

void AEvoPawn::UpdateTrail(float DeltaSeconds)
{
	const float Lasts = FMath::Max(0.01f, Tables->Look.TrailTime);
	for (int32 I = Trail.Num() - 1; I >= 0; --I)
	{
		Trail[I].Age += DeltaSeconds;
		if (Trail[I].Age > Lasts) { Trail.RemoveAt(I); }
	}
	const Evo::FAttackNums& A = Sim.P.bHeavy ? Sim.C.Heavy : Sim.C.Light;
	const bool bSwinging = Sim.P.State == Evo::EPS::Attack && Sim.P.T >= A.WindUp && Sim.P.T < A.Length() - A.Recovery * 0.7f;
	if (!bSwinging) { if (Sim.P.State != Evo::EPS::Attack) { Trail.Reset(); } }
	else
	{
		FEvoTrailPoint Point;
		Body->GetBlade(Point.Base, Point.Tip);
		Trail.Add(Point);
	}
	EvoScene::FPart& Part = Fx->Batch(TrailColor, Sim.P.bHeavy ? 6.f : 3.5f);
	for (int32 I = 1; I < Trail.Num(); ++I)
	{
		// The trail thins toward its tail, from the hilt side out
		const float K0 = Trail[I - 1].Age / Lasts, K1 = Trail[I].Age / Lasts;
		Part.Ribbon(Trail[I - 1].Base + (Trail[I - 1].Tip - Trail[I - 1].Base) * (0.35f + 0.65f * K0), Trail[I - 1].Tip,
			Trail[I].Base + (Trail[I].Tip - Trail[I].Base) * (0.35f + 0.65f * K1), Trail[I].Tip);
	}
}

void AEvoPawn::UpdateAura(float DeltaSeconds)
{
	const Evo::FResonance& R = Resonance->Core;
	const EvoScene::FLook& Look = Tables->Look;
	const bool bAlive = Sim.P.State != Evo::EPS::Dead;
	for (const FEvoPrincipleInfo& Info : Tables->Principles)
	{
		if (!bAlive || !R.IsActive(Info.Index)) { continue; }
		const int32 Style = Info.Index == Evo::Stillness ? 0 : Info.Index == Evo::Wind ? 1 : 2;
		const float Share = Info.Index == R.Home ? 1.f : 0.5f;	// the equipped principle shows more quietly
		EvoScene::AddAura(Fx->Batch(Info.Color, 5.f), Style, EvoLook::Scene(Sim.P.Pos), FMath::RoundToInt32(Look.AuraPieces * R.Rank[Info.Index] * Look.AuraScale * Share), Clock);
	}
	const float Want = bAlive ? Look.AuraLight * Look.AuraScale * MoodAmount * (1.f + 0.2f * FMath::Sin(Clock * 2.6f)) : 0.f;
	AuraLight->SetIntensity(FMath::Lerp(AuraLight->Intensity, Want, 1.f - FMath::Exp(-6.f * DeltaSeconds)));
	AuraLight->SetLightColor(Mood);
}

// ---------- Ground markings (section 5: yellow arcs for swings, orange for wind-ups, cyan for magic) ----------
void AEvoPawn::DrawArc(const Evo::FV2& Center, float Face, float HalfAngleDegrees, float Radius, const FLinearColor& Color, float Thickness, bool bSides) const
{
	EvoScene::FPart& Part = Fx->Batch(Color, 2.5f);
	const float Half = FMath::DegreesToRadians(HalfAngleDegrees);
	const EvoScene::FV3 Middle = EvoLook::Scene(Center, 2.5f);
	Part.Ring(Middle, FMath::Max(0.f, Radius - Thickness), Radius, Face - Half, Face + Half, 20);
	if (!bSides) { return; }
	const float Width = Thickness * 0.5f / FMath::Max(1.f, Radius);
	Part.Ring(Middle, Radius * 0.25f, Radius, Face - Half - Width, Face - Half + Width, 1);
	Part.Ring(Middle, Radius * 0.25f, Radius, Face + Half - Width, Face + Half + Width, 1);
}

void AEvoPawn::DrawRing(const FVector& Center, float Radius, const FLinearColor& Color, float Thickness) const
{
	Evo::FV2 At;
	At.X = static_cast<float>(Center.X); At.Y = static_cast<float>(Center.Y);
	Fx->Batch(Color, 2.5f).Ring(EvoLook::Scene(At, 3.f), FMath::Max(0.f, Radius - Thickness), Radius, 0.f, UE_TWO_PI, 48);
}

void AEvoPawn::DrawTells()
{
	const FLinearColor Yellow(1.f, 0.67f, 0.06f), Orange(1.f, 0.19f, 0.013f), Early(0.52f, 0.69f, 1.f);
	for (const Evo::FFoe& F : Sim.Foes)
	{
		if (F.Id == Sim.P.LockId) { DrawRing(EvoLook::At(F.Pos, 3.0), F.Radius + 22.f, EvoLook::Gold, 2.5f); }
		if (F.bParried) { DrawRing(EvoLook::At(F.Pos, 3.0), F.Radius + 40.f, FLinearColor::White, 5.f); }
		if (!Sim.TellVisible(F)) { continue; }
		const Evo::FAttackNums& A = Sim.FoeAttack(F);
		const FLinearColor Color = F.State == Evo::EFS::Intent ? Early : F.bOverhead ? Orange : Yellow;
		DrawArc(F.Pos, F.Face, A.HalfAngle, A.Reach, Color, F.State == Evo::EFS::Active ? 9.f : 4.f, true);
		const float Fill = Sim.TellFill(F);
		if (Fill > 0.f) { DrawArc(F.Pos, F.Face, A.HalfAngle, A.Reach * Fill, Color, 5.f, false); }
		if (F.bOverhead) { DrawRing(EvoLook::At(F.Pos, 3.0), F.Radius + 30.f, Color, 5.f); }
	}
	if (Sim.BreathReady()) { DrawRing(EvoLook::At(Sim.P.Pos, 3.0), 62.f, Early, 4.f); }
	const float Dt = GetWorld()->GetDeltaSeconds();
	for (int32 I = Rings.Num() - 1; I >= 0; --I)
	{
		FEvoRing& Ring = Rings[I];
		Ring.Age += Dt;
		if (Ring.Age >= Ring.Life) { Rings.RemoveAt(I); continue; }
		const float K = Ring.Age / Ring.Life;
		DrawRing(Ring.Center, Ring.Radius * FMath::Sqrt(K), Ring.Color, 16.f * (1.f - K) + 1.f);
	}
}

// ---------- Camera ----------
void AEvoPawn::UpdateCamera(float DeltaSeconds)
{
	const Evo::FTuning& T = Sim.C.T;
	const FVector Focus = EvoLook::At(Sim.P.Pos, T.CameraHeight);
	if (const Evo::FFoe* Target = Sim.FindFoe(Sim.P.LockId))
	{
		const float Want = FMath::RadiansToDegrees((Target->Pos - Sim.P.Pos).Angle());
		CameraYaw += FMath::FindDeltaAngleDegrees(CameraYaw, Want) * (1.f - FMath::Exp(-T.CameraLockSpeed * DeltaSeconds));
	}
	Shake *= FMath::Exp(-T.ShakeDecay * DeltaSeconds);
	const FRotator Look(CameraPitch, CameraYaw, 0);
	FVector Eye = Focus - Look.Vector() * T.CameraDistance;
	// Stay inside the arches, so stone never blocks the view
	const double Limit = Tables->Look.CameraLimit;
	for (int32 I = 0; I < 12 && FVector2D(Eye.X, Eye.Y).Size() > Limit; ++I) { Eye = FMath::Lerp(Eye, Focus, 0.12); }
	Eye.Z = FMath::Max(Eye.Z, 25.0);
	Eye += FMath::VRand() * (Shake * T.ShakeScale);
	Camera->SetWorldLocationAndRotation(Eye, Look);
}
