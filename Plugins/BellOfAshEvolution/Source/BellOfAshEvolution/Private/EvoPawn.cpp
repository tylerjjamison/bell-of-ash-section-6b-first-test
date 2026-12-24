#include "EvoPawn.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "EvoTables.h"
#include "EvoVisuals.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "ResonanceComponent.h"
#include "Sound/SoundWaveProcedural.h"

namespace EvoLook
{
	static const FLinearColor Shard(0.57f, 0.66f, 0.79f);
	static const FLinearColor Torch(1.0f, 0.145f, 0.012f);
	static const FLinearColor Gold(0.87f, 0.392f, 0.03f);
	static const FLinearColor Cyan(0.159f, 0.807f, 0.578f);
	static FVector At(const Evo::FV2& V, double Z = 0.0) { return FVector(V.X, V.Y, Z); }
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
	Arena = World->SpawnActor<AEvoArena>();
	Arena->Build(Sim.C.T.ArenaRadius, FVector(Sim.C.T.EmberX, Sim.C.T.EmberY, 0));
	Body = World->SpawnActor<AEvoFighterVisual>();
	Body->BuildNameless();
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		PC->SetInputMode(FInputModeGameOnly());
		PC->SetShowMouseCursor(false);
	}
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
	UpdateBodies();
	DrawTells();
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
			ShowMessage(TEXT("Playtest: tables reloaded"));
		}
		else { ShowMessage(TEXT("Playtest: tables have an error, kept the old numbers")); }
		for (const FString& Problem : Fresh->Problems) { UE_LOG(LogTemp, Error, TEXT("Bell of Ash: %s"), *Problem); }
	}
}

// ---------- What happened this frame ----------
void AEvoPawn::ShowMessage(const FString& Text) { MessageText = Text; MessageAge = 0.f; }

void AEvoPawn::Burst(const FVector& Location, const Evo::FV2& Direction, int32 Count, float Speed, float Spread, float Size, float Life, const FLinearColor& Color)
{
	if (AEvoBurst* Made = GetWorld()->SpawnActor<AEvoBurst>(Location, FRotator::ZeroRotator))
	{
		Made->Launch(Count, EvoLook::At(Direction), Speed, Spread, Size, Life, Color);
	}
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
			Burst(Chest, E.Dir, FMath::RoundToInt32(T.SparksLight), 520.f, 0.6f, 5.f, 0.45f, EvoLook::Gold);
			Shake = FMath::Max(Shake, T.ShakeLight);
			PlayTone(EEvoSound::Whack, 0.8f);
			break;
		case Evo::EEv::HeavyHit:
			Burst(Chest, E.Dir, FMath::RoundToInt32(T.SparksHeavy), 760.f, 0.7f, 7.f, 0.55f, EvoLook::Torch);
			Shake = FMath::Max(Shake, T.ShakeHeavy);
			PlayTone(EEvoSound::Whack, 1.f);
			break;
		case Evo::EEv::FoeDied:
			++Kills;
			Burst(EvoLook::At(E.Pos, 90.0), E.Dir, FMath::RoundToInt32(T.DeathPieces), 480.f, 0.9f, 20.f, 1.4f, FLinearColor(0.095f, 0.072f, 0.117f));
			break;
		case Evo::EEv::Parry:
			Burst(Chest, E.Dir, FMath::RoundToInt32(T.SparksHeavy), 640.f, 1.2f, 4.f, 0.4f, FLinearColor::White);
			Rings.Add({ EvoLook::At(E.Pos, 3.0), 220.f, FLinearColor::White, 0.f, 0.35f });
			Shake = FMath::Max(Shake, T.ShakeLight);
			PlayTone(EEvoSound::Clang, 1.f);
			break;
		case Evo::EEv::Block:
			Burst(Chest, E.Dir, FMath::RoundToInt32(T.SparksLight * 0.5f), 420.f, 1.f, 4.f, 0.3f, EvoLook::Gold);
			PlayTone(EEvoSound::Clang, 0.5f);
			break;
		case Evo::EEv::GuardBreak:
		case Evo::EEv::Hurt:
			Burst(Chest, E.Dir, FMath::RoundToInt32(T.SparksLight), 480.f, 0.7f, 5.f, 0.4f, FLinearColor(0.27f, 0.014f, 0.012f));
			Shake = FMath::Max(Shake, T.ShakeHeavy);
			PlayTone(EEvoSound::Whack, 1.f);
			break;
		case Evo::EEv::Burst:
			Rings.Add({ EvoLook::At(E.Pos, 4.0), E.Value, EvoLook::Torch, 0.f, 0.4f });
			Burst(EvoLook::At(E.Pos, 60.0), E.Dir, FMath::RoundToInt32(T.SparksHeavy), 700.f, 1.4f, 9.f, 0.6f, EvoLook::Torch);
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
	const float Pitch = 1.f + FMath::FRandRange(-T.WhackPitchVary, T.WhackPitchVary);
	const float Length = Kind == EEvoSound::Whack ? 0.18f : Kind == EEvoSound::Clang ? 0.5f : 2.2f;
	constexpr int32 SampleRate = 32000;
	TArray<int16> Samples;
	Samples.SetNumZeroed(FMath::RoundToInt32(Length * SampleRate));
	for (int32 I = 0; I < Samples.Num(); ++I)
	{
		const float Time = static_cast<float>(I) / SampleRate;
		const auto Partial = [Time, Pitch](float Hz, float Decay) { return FMath::Sin(UE_TWO_PI * Hz * Pitch * Time) * FMath::Exp(-Decay * Time); };
		float Value = 0.f;
		if (Kind == EEvoSound::Whack) { Value = Partial(95.f, 22.f) * 0.8f + FMath::FRandRange(-1.f, 1.f) * FMath::Exp(-55.f * Time) * 0.6f; }
		else if (Kind == EEvoSound::Clang) { Value = Partial(1320.f, 12.f) * 0.35f + Partial(2110.f, 16.f) * 0.25f + Partial(3370.f, 24.f) * 0.2f; }
		else { Value = Partial(110.f, 1.6f) * 0.4f + Partial(220.f, 2.f) * 0.3f + Partial(262.f, 2.6f) * 0.2f + Partial(440.f, 4.f) * 0.12f; }
		const float FadeOut = FMath::Min(1.f, (Length - Time) * 40.f);
		Samples[I] = static_cast<int16>(FMath::Clamp(Value * FadeOut, -1.f, 1.f) * 30000.f);
	}
	USoundWaveProcedural* Wave = NewObject<USoundWaveProcedural>(this);
	Wave->SetSampleRate(SampleRate);
	Wave->NumChannels = 1;
	Wave->Duration = INDEFINITELY_LOOPING_DURATION;
	Wave->bLooping = false;
	Wave->QueueAudio(reinterpret_cast<const uint8*>(Samples.GetData()), Samples.Num() * sizeof(int16));
	if (UAudioComponent* Audio = UGameplayStatics::SpawnSound2D(this, Wave, Volume * T.WhackVolume)) { Audio->StopDelayed(Length + 0.1f); }
}

// ---------- Bodies ----------
void AEvoPawn::UpdateBodies()
{
	using namespace Evo;
	const FPlayer& Me = Sim.P;
	const FTuning& T = Sim.C.T;
	SetActorLocation(EvoLook::At(Me.Pos));

	float Yaw = 25.f, Pitch = -28.f, Lean = FMath::Min(1.f, Me.Vel.Len() / FMath::Max(1.f, T.SprintSpeed)) * -9.f, Spin = 0.f;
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
	Body->Pose(EvoLook::At(Me.Pos), FMath::RadiansToDegrees(Me.Face), Yaw, Pitch, Lean, Spin);
	if (Me.Flash > 0.f) { Body->SetTint(FLinearColor(0.6f, 0.02f, 0.02f), 0.8f); }
	else if (Me.State == EPS::Gone) { Body->SetTint(FLinearColor(0.27f, 0.87f, 0.53f), 0.85f); }
	else { Body->SetTint(FLinearColor::Black, 0.f); }
	Body->SetBlade(Me.KindleT > 0.f ? EvoLook::Torch : Sim.BreathReady() ? FLinearColor::White : EvoLook::Shard);

	TSet<int32> Alive;
	for (const FFoe& F : Sim.Foes)
	{
		Alive.Add(F.Id);
		TObjectPtr<AEvoFighterVisual>& Foe = FoeBodies.FindOrAdd(F.Id);
		if (!Foe) { Foe = GetWorld()->SpawnActor<AEvoFighterVisual>(); Foe->BuildHollow(); }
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
		Foe->Pose(EvoLook::At(F.Pos), FMath::RadiansToDegrees(F.Face), FoeYaw, FoePitch, FoeLean, 0.f);
		if (F.Flash > 0.f) { Foe->SetTint(FLinearColor::White, 1.f); }
		else if (F.BurnT > 0.f) { Foe->SetTint(EvoLook::Torch, 0.45f); }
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

// ---------- Ground markings (section 5: yellow arcs for swings, orange for wind-ups, cyan for magic) ----------
void AEvoPawn::DrawArc(const Evo::FV2& Center, float Face, float HalfAngleDegrees, float Radius, const FColor& Color, float Thickness, bool bSides) const
{
	const FVector Middle = EvoLook::At(Center, 4.0);
	const float Half = FMath::DegreesToRadians(HalfAngleDegrees);
	constexpr int32 Segments = 20;
	FVector Previous = FVector::ZeroVector;
	for (int32 I = 0; I <= Segments; ++I)
	{
		const float A = Face - Half + 2.f * Half * I / Segments;
		const FVector Point = Middle + FVector(FMath::Cos(A) * Radius, FMath::Sin(A) * Radius, 0);
		if (I > 0) { DrawDebugLine(GetWorld(), Previous, Point, Color, false, -1.f, 0, Thickness); }
		if (bSides && (I == 0 || I == Segments)) { DrawDebugLine(GetWorld(), Middle, Point, Color, false, -1.f, 0, Thickness); }
		Previous = Point;
	}
}

void AEvoPawn::DrawRing(const FVector& Center, float Radius, const FColor& Color, float Thickness) const
{
	DrawDebugCircle(GetWorld(), Center, Radius, 48, Color, false, -1.f, 0, Thickness, FVector(1, 0, 0), FVector(0, 1, 0), false);
}

void AEvoPawn::DrawTells()
{
	const FColor Yellow(255, 214, 70), Orange(255, 120, 30), Early(191, 216, 255);
	for (const Evo::FFoe& F : Sim.Foes)
	{
		if (F.Id == Sim.P.LockId) { DrawRing(EvoLook::At(F.Pos, 3.0), F.Radius + 22.f, FColor(240, 168, 48), 2.f); }
		if (F.bParried) { DrawRing(EvoLook::At(F.Pos, 3.0), F.Radius + 40.f, FColor::White, 5.f); }
		if (!Sim.TellVisible(F)) { continue; }
		const Evo::FAttackNums& A = Sim.FoeAttack(F);
		const FColor Color = F.State == Evo::EFS::Intent ? Early : F.bOverhead ? Orange : Yellow;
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
		DrawRing(Ring.Center, Ring.Radius * FMath::Sqrt(K), Ring.Color.ToFColor(true), 10.f * (1.f - K) + 1.f);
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
	Eye.Z = FMath::Max(Eye.Z, 25.0);
	Eye += FMath::VRand() * (Shake * T.ShakeScale);
	Camera->SetWorldLocationAndRotation(Eye, Look);
}
