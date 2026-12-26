#include "EvoVisuals.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/Engine.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"
#include "ProceduralMeshComponent.h"
#include "UObject/ConstructorHelpers.h"

static FVector ToWorld(const EvoScene::FV3& V) { return FVector(V.X, V.Y, V.Z); }
static EvoScene::FV3 FromWorld(const FVector& V)
{
	EvoScene::FV3 Out;
	Out.X = static_cast<float>(V.X); Out.Y = static_cast<float>(V.Y); Out.Z = static_cast<float>(V.Z);
	return Out;
}
static FRotator ToRotator(const EvoScene::FTurn& T) { return FRotator(T.Pitch, T.Yaw, T.Roll); }

// ---------- Models ----------
AEvoModelActor::AEvoModelActor()
{
	PrimaryActorTick.bCanEverTick = false;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Root->SetMobility(EComponentMobility::Movable);
	RootComponent = Root;
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Found(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	Plain = Found.Object;
}

UMaterialInstanceDynamic* AEvoModelActor::MakeMaterial(UObject* Owner, bool bGlow, bool bAsh)
{
	// Two materials that ship with every Unreal install: a plain lit one, and the unlit one used for arrows
	UMaterialInterface* Base = nullptr;
	if (bGlow && GEngine) { Base = GEngine->ArrowMaterial; }
	// The ash material is made by Scripts/boa_setup.py. Until then ash is a plain color with no cracks.
	if (bAsh && !bGlow && FPackageName::DoesPackageExist(TEXT("/Game/BellOfAsh/M_Ash")))
	{
		Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/BellOfAsh/M_Ash.M_Ash"));
	}
	if (!Base) { Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")); }
	return UMaterialInstanceDynamic::Create(Base, Owner);
}

void AEvoModelActor::Paint(UMaterialInstanceDynamic* Material, const FLinearColor& Color, float Glow)
{
	if (!Material) { return; }
	const float Strength = Glow > 0.f ? Glow : 1.f;
	const FLinearColor Final(Color.R * Strength, Color.G * Strength, Color.B * Strength, 1.f);
	Material->SetVectorParameterValue(TEXT("Color"), Final);
	Material->SetVectorParameterValue(TEXT("GizmoColor"), Final);
}

void AEvoModelActor::Upload(UProceduralMeshComponent* Mesh, int32 Section, const EvoScene::FPart& Part)
{
	const int32 Count = static_cast<int32>(Part.Pos.size());
	TArray<FVector> Vertices, Normals;
	TArray<FVector2D> UVs;
	TArray<int32> Triangles;
	TArray<FLinearColor> Ash;
	Vertices.Reserve(Count); Normals.Reserve(Count); UVs.Reserve(Count); Ash.Reserve(static_cast<int32>(Part.Ash.size()));
	for (const EvoScene::FV3& A : Part.Ash) { Ash.Add(FLinearColor(A.X, A.Y, A.Z, 1.f)); }
	for (int32 I = 0; I < Count; ++I)
	{
		Vertices.Add(ToWorld(Part.Pos[I]));
		Normals.Add(ToWorld(Part.Normal[I]));
		UVs.Add(FVector2D(Part.Pos[I].X * 0.01, Part.Pos[I].Y * 0.01));
	}
	Triangles.Reserve(static_cast<int32>(Part.Tris.size()));
	for (const int Index : Part.Tris) { Triangles.Add(Index); }
	Mesh->CreateMeshSection_LinearColor(Section, Vertices, Triangles, Normals, UVs, Ash, TArray<FProcMeshTangent>(), false);
}

void AEvoModelActor::Show(const EvoScene::FModel& InModel, const UEvoTables& Tables, float Detail)
{
	Model = InModel;
	EvoScene::Sculpt(Model, Tables.Look, Detail);
	const FEvoPalette& Palette = Tables.Palette;
	Colors = Palette;
	AshAmount = Tables.Look.AshAmount;
	SlotMaterials.SetNum(EvoScene::NumSlots);
	for (const EvoScene::FNode& Node : Model.Nodes)
	{
		UProceduralMeshComponent* Mesh = NewObject<UProceduralMeshComponent>(this);
		Mesh->SetMobility(EComponentMobility::Movable);
		USceneComponent* Parent = Root;
		if (Node.Parent >= 0) { Parent = Pieces[Node.Parent]; }
		Mesh->SetupAttachment(Parent);
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Mesh->RegisterComponent();
		int32 Section = 0;
		for (int32 Slot = 0; Slot < EvoScene::NumSlots; ++Slot)
		{
			if (Node.Parts[Slot].Tris.empty()) { continue; }
			if (!SlotMaterials[Slot])
			{
				SlotMaterials[Slot] = MakeMaterial(this, Palette.Glow[Slot] > 0.f, true);
				SlotMaterials[Slot]->SetVectorParameterValue(TEXT("AshColor"), Palette.Colors[EvoScene::S_Ash]);
				SlotMaterials[Slot]->SetVectorParameterValue(TEXT("FireColor"), Palette.Colors[EvoScene::S_AshFire]);
				Paint(SlotMaterials[Slot], Palette.Colors[Slot], Palette.Glow[Slot]);
			}
			Upload(Mesh, Section, Node.Parts[Slot]);
			Mesh->SetMaterial(Section, SlotMaterials[Slot]);
			++Section;
		}
		Pieces.Add(Mesh);
	}
	SetHeat(Tables.Look.CrackRest);
	ApplyPose(EvoScene::FPose());
}

void AEvoModelActor::ApplyPose(const EvoScene::FPose& Pose)
{
	LastPose = Pose;
	for (int32 I = 0; I < Pieces.Num(); ++I)
	{
		const EvoScene::FPlace Place = EvoScene::PoseNode(Model.Nodes[I], Pose);
		Pieces[I]->SetRelativeLocationAndRotation(ToWorld(Place.At), ToRotator(Place.Turn));
		if (Model.Nodes[I].Parent < 0 || Model.Nodes[I].Kind == EvoScene::ENode::Grip || Model.Nodes[I].Kind == EvoScene::ENode::Belly) { Pieces[I]->SetRelativeScale3D(FVector(Place.Scale)); }
	}
}

void AEvoModelActor::SetTint(const FLinearColor& Tint, float Amount)
{
	if (Amount == LastAmount && Tint == LastTint) { return; }
	LastAmount = Amount; LastTint = Tint;
	for (int32 I = 0; I < SlotMaterials.Num(); ++I)
	{
		if (SlotMaterials[I]) { Paint(SlotMaterials[I], FMath::Lerp(Colors.Colors[I], Tint, Amount), Colors.Glow[I]); SlotMaterials[I]->SetVectorParameterValue(TEXT("AshColor"), FMath::Lerp(Colors.Colors[EvoScene::S_Ash], Tint, Amount)); }
	}
}

void AEvoModelActor::SetHeat(float Heat)
{
	if (FMath::Abs(Heat - LastHeat) < 0.02f) { return; }
	LastHeat = Heat;
	for (UMaterialInstanceDynamic* Material : SlotMaterials) { if (Material) { Material->SetScalarParameterValue(TEXT("Heat"), Heat); } }
}

// ---------- Fighters ----------
void AEvoFighterVisual::Animate(const FVector& Location, float YawDegrees, float SwingYaw, float SwingPitch, float Lean, float Spin, float CloakTrail, float DeltaSeconds, float Reach, float Gust)
{
	if (DeltaSeconds > 0.f)
	{
		const float Now = bPlaced ? static_cast<float>((Location - LastLocation).Size()) / DeltaSeconds : 0.f;
		Speed = FMath::Lerp(Speed, FMath::Min(Now, 1000.f), 1.f - FMath::Exp(-12.f * DeltaSeconds));
	}
	bPlaced = true;
	LastLocation = Location;
	FacingYaw = YawDegrees;
	Clock += DeltaSeconds;
	Phase = FMath::Fmod(Phase + Speed * (Stance.bOn ? EvoScene::StepRate(Gait, Speed) : 0.03f) * DeltaSeconds, UE_TWO_PI);

	EvoScene::FPose Pose;
	Pose.SwingYaw = SwingYaw; Pose.SwingPitch = SwingPitch; Pose.Lean = Lean; Pose.Spin = Spin; Pose.Reach = Reach;
	Pose.Grip = Grip; Pose.GripRoll = GripRoll; Pose.bBare = bBare; Pose.Full = Full;
	Pose.Run = FMath::Clamp(Speed / 450.f, 0.f, 1.f);
	Pose.Phase = Phase; Pose.Time = Clock;
	Pose.Trail = Gust + CloakTrail * FMath::Clamp(Speed / 700.f, 0.f, 1.f);
	Act.Share = FMath::Clamp(Act.Share + DeltaSeconds * (Act.bOn ? 14.f : -8.f), 0.f, 1.f);
	if (Model.bJointed) { EvoScene::FBody Made; const bool bMade = Act.bOn && EvoScene::ActBody(Act, Made, Pose); Mover.Step(Pose, Cue, DeltaSeconds, bMade ? &Made : nullptr); }
	else if (Stance.bOn) { Pose.Run = FMath::Clamp(Speed / 340.f, 0.f, 1.35f); EvoScene::GaitPose(Gait, Stance, Pose); }
	Pose.Tall = Model.Tall; Pose.Fly = Fly;
	// A step is heard when the weight moves to the other foot, never from a timer. The low foot is the one on the ground
	Planted = -1; SinceStep += DeltaSeconds;
	if (Model.bJointed) { for (int32 I = 0; I < 2; ++I) { Pose.Feet[I] = Pose.Bones[I ? EvoScene::B_ShinR : EvoScene::B_ShinL].Apply({ 0, 0, -EvoScene::KneeDrop }).Z; } }
	const bool bWalks = Model.bJointed || Stance.bOn;
	if (Dodge.bOn) { bAir = true; }
	else if (bAir) { bAir = false; if (bWalks && DeltaSeconds > 0.f) { Planted = 2; SinceStep = 0.f; } }
	else if (bWalks && DeltaSeconds > 0.f && FMath::Abs(Pose.Feet[0] - Pose.Feet[1]) > 0.6f)
	{
		const int32 Low = Pose.Feet[1] < Pose.Feet[0] ? 1 : 0;
		if (Low != Standing && SinceStep > 0.12f) { Standing = Low; if (Speed > 45.f) { Planted = Low; SinceStep = 0.f; } }
	}
	if (Gait.Hover > 0.f) { Planted = -1; }	// someone who floats has no footsteps
	if (Dodge.bOn) { Pose.bAct = false; EvoScene::DodgePose(Dodge, Model.bJointed, Pose); if (Gait.Hover > 0.f && Dodge.Way < 4) { Pose.Body.At.Z += Gait.Hover; } }
	else if (!Model.bJointed && Act.Share > 0.f) { EvoScene::ActPose(Act, Pose); }
	SetActorLocationAndRotation(Location, FRotator(0, YawDegrees, 0));
	ApplyPose(Pose);
}

void AEvoFighterVisual::SetBlade(const FLinearColor& Color, float Glow)
{
	Paint(SlotMaterials[EvoScene::S_Shard], Color, Glow);
}

bool AEvoFighterVisual::GetLamp(EvoScene::FV3& At) const
{
	for (const EvoScene::FNode& Node : Model.Nodes)
	{
		if (Node.Kind != EvoScene::ENode::Arm || Node.Index != 2) { continue; }
		const EvoScene::FNode& Arm = Model.Nodes[Node.Parent];
		EvoScene::FPlace World;
		World.At = FromWorld(LastLocation);
		World.Turn.Yaw = FacingYaw;
		At = World.Apply(EvoScene::PoseNode(Model.Nodes[Arm.Parent], LastPose).Apply(EvoScene::PoseNode(Arm, LastPose).Apply(EvoScene::PoseNode(Node, LastPose).Apply(Model.Glass))));
		return true;
	}
	return false;
}

void AEvoFighterVisual::GetBlade(EvoScene::FV3& Base, EvoScene::FV3& Tip) const
{
	EvoScene::FPlace World;
	World.At = FromWorld(LastLocation);
	World.Turn.Yaw = FacingYaw;
	if (Model.bJointed)	// the dart, and a point a little way back along its rope
	{
		const EvoScene::FPlace Body = EvoScene::PoseNode(Model.Nodes[0], LastPose);
		const EvoScene::FV3 Hand = LastPose.Bones[EvoScene::B_Rope].At, Dart = LastPose.Bones[EvoScene::B_Dart].At;
		Base = World.Apply(Body.Apply(Hand + (Dart - Hand) * 0.86f));
		Tip = World.Apply(Body.Apply(Dart));
		return;
	}
	for (const EvoScene::FNode& Node : Model.Nodes)
	{
		if (Node.Kind != EvoScene::ENode::Arm && Node.Kind != EvoScene::ENode::Fly) { continue; }
		const EvoScene::FPlace Arm = EvoScene::PoseNode(Node, LastPose), Body = EvoScene::PoseNode(Model.Nodes[Node.Parent], LastPose);
		EvoScene::FV3 Near, Far;
		Near.X = Model.BladeLength * 0.42f; Far.X = Model.BladeLength;
		Base = World.Apply(Body.Apply(Arm.Apply(Near)));
		Tip = World.Apply(Body.Apply(Arm.Apply(Far)));
	}
}

// ---------- Effects ----------
AEvoFx::AEvoFx()
{
	PrimaryActorTick.bCanEverTick = false;
	Mesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Mesh"));
	Mesh->SetMobility(EComponentMobility::Movable);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetCastShadow(false);
	RootComponent = Mesh;
}

EvoScene::FPart& AEvoFx::Batch(const FLinearColor& Color, float Glow)
{
	for (int32 I = 0; I < Used; ++I)
	{
		if (Batches[I].Color == Color && Batches[I].Glow == Glow) { return Batches[I].Part; }
	}
	if (Used == Batches.Num()) { Batches.Add(FBatch()); }
	FBatch& New = Batches[Used++];
	New.Color = Color; New.Glow = Glow;
	New.Part.Clear();
	return New.Part;
}

void AEvoFx::Burst(const FVector& Location, const FVector& Direction, int32 Count, float Speed, float Spread, float Size, float Life, const FLinearColor& Color, float Glow)
{
	for (int32 I = 0; I < Count; ++I)
	{
		FSpark Spark;
		Spark.At = FromWorld(Location + FMath::VRand() * Size);
		Spark.Velocity = FromWorld((Direction + FMath::VRand() * Spread + FVector(0, 0, 0.35)) * (Speed * FMath::FRandRange(0.4f, 1.2f)));
		Spark.Life = Life * FMath::FRandRange(0.6f, 1.f);
		Spark.Size = Size * FMath::FRandRange(0.6f, 1.2f);
		Spark.Glow = Glow; Spark.Color = Color;
		Spark.Turn = FMath::FRandRange(0.f, 360.f);
		Sparks.Add(Spark);
	}
}

void AEvoFx::StepSparks(float DeltaSeconds)
{
	for (int32 I = Sparks.Num() - 1; I >= 0; --I)
	{
		FSpark& Spark = Sparks[I];
		Spark.Age += DeltaSeconds;
		if (Spark.Age >= Spark.Life) { Sparks.RemoveAt(I); continue; }
		Spark.Velocity.Z -= 1400.f * DeltaSeconds;
		Spark.At = Spark.At + Spark.Velocity * DeltaSeconds;
		if (Spark.At.Z < Spark.Size * 0.5f)
		{
			Spark.At.Z = Spark.Size * 0.5f;
			Spark.Velocity.X *= 0.6f; Spark.Velocity.Y *= 0.6f; Spark.Velocity.Z *= -0.35f;
		}
		const float Half = Spark.Size * 0.5f * (1.f - Spark.Age / Spark.Life);
		// Glowing sparks stretch along their path. Solid pieces tumble.
		const float Flat = FMath::Sqrt(Spark.Velocity.X * Spark.Velocity.X + Spark.Velocity.Y * Spark.Velocity.Y);
		EvoScene::FV3 Shape; Shape.X = Half; Shape.Y = Half; Shape.Z = Half;
		EvoScene::FTurn Turn;
		if (Spark.Glow > 0.f)
		{
			Shape.X = Half * (1.f + Flat * 0.006f); Shape.Y = Shape.Z = Half * 0.6f;
			Turn.Yaw = FMath::RadiansToDegrees(FMath::Atan2(Spark.Velocity.Y, Spark.Velocity.X));
			Turn.Pitch = FMath::RadiansToDegrees(FMath::Atan2(Spark.Velocity.Z, FMath::Max(Flat, 1.f)));
		}
		else { Turn.Yaw = Spark.Turn + Spark.Age * 300.f; Turn.Pitch = Spark.Turn * 2.f + Spark.Age * 420.f; }
		Batch(Spark.Color, Spark.Glow).Gem(Spark.At, Shape, Turn);
	}
}

void AEvoFx::DrawMotes(const FVector& Around, const EvoScene::FLook& Look, const FLinearColor& Color, float Glow, float Time)
{
	EvoScene::FPart& Part = Batch(Color, Glow);
	const float Range = FMath::Max(100.f, Look.MoteRange), Tall = Range * 0.6f;
	const FRandomStream Fixed(4711);
	for (int32 I = 0; I < FMath::RoundToInt32(Look.MoteCount); ++I)
	{
		const float A = Fixed.FRand(), B = Fixed.FRand(), C = Fixed.FRand(), D = Fixed.FRand();
		// Each ember has a fixed path in the world, wrapped so there are always some near the player
		const auto Wrap = [](float Value, float Center, float Half) { return Center - Half + FMath::Fmod(FMath::Fmod(Value - Center + Half, 2.f * Half) + 2.f * Half, 2.f * Half); };
		EvoScene::FV3 At;
		At.X = Wrap(A * 2.f * Range + Time * (20.f + 25.f * D) + 30.f * FMath::Sin(Time * 0.7f + D * 20.f), static_cast<float>(Around.X), Range);
		At.Y = Wrap(B * 2.f * Range + 40.f * FMath::Sin(Time * 0.5f + A * 20.f), static_cast<float>(Around.Y), Range);
		At.Z = FMath::Fmod(C * Tall + Time * Look.MoteRise * (0.6f + 0.8f * D), Tall);
		const float Fade = FMath::Clamp(FMath::Min(At.Z / 60.f, (Tall - At.Z) / 150.f), 0.f, 1.f);
		const float Half = Look.MoteSize * 0.5f * (0.6f + 0.8f * B) * Fade * (0.7f + 0.3f * FMath::Sin(Time * 5.f + A * 40.f));
		if (Half < 0.05f) { continue; }
		EvoScene::FV3 Shape; Shape.X = Half; Shape.Y = Half; Shape.Z = Half * 1.4f;
		EvoScene::FTurn Turn; Turn.Yaw = Time * 60.f + A * 360.f;
		Part.Gem(At, Shape, Turn);
	}
}

void AEvoFx::Commit()
{
	int32 Section = 0;
	for (int32 I = 0; I < Used; ++I)
	{
		const FBatch& From = Batches[I];
		if (From.Part.Tris.empty()) { continue; }
		TArray<TObjectPtr<UMaterialInstanceDynamic>>& Pool = From.Glow > 0.f ? Glowing : Lit;
		while (Pool.Num() <= Section) { Pool.Add(AEvoModelActor::MakeMaterial(this, From.Glow > 0.f)); }
		AEvoModelActor::Paint(Pool[Section], From.Color, From.Glow);
		AEvoModelActor::Upload(Mesh, Section, From.Part);
		Mesh->SetMaterial(Section, Pool[Section]);
		++Section;
	}
	for (int32 I = Section; I < LastSections; ++I) { Mesh->ClearMeshSection(I); }
	LastSections = Section;
	Used = 0;
}

// ---------- Arena ----------
UPointLightComponent* AEvoArena::AddLight(const FVector& Location, const FLinearColor& Color, float Candela, float Reach, bool bShadows)
{
	UPointLightComponent* Light = NewObject<UPointLightComponent>(this);
	Light->SetMobility(EComponentMobility::Movable);
	Light->SetupAttachment(Root);
	Light->SetRelativeLocation(Location);
	Light->IntensityUnits = ELightUnits::Candelas;
	Light->Intensity = Candela;
	Light->AttenuationRadius = Reach;
	Light->LightColor = Color.ToFColor(true);
	Light->CastShadows = bShadows;
	Light->VolumetricScatteringIntensity = 2.f;
	Light->RegisterComponent();
	return Light;
}

void AEvoArena::Build(float Radius, const FVector& Ember, const UEvoTables& Tables, EvoScene::EDress Dress, bool bWayIn)
{
	const EvoScene::FLook& Look = Tables.Look;
	const EvoScene::FArena Made = EvoScene::BuildArena(Radius, FromWorld(Ember), Look, Dress, bWayIn);
	Show(Made.Model, Tables, 75.f);
	Torches = Made.Torches;
	EmberAt = Made.Ember;

	const FLinearColor Fire = Tables.Palette.Colors[EvoScene::S_Flame];
	for (const EvoScene::FV3& Torch : Torches)
	{
		// Slightly inward and up, so the light falls on the pillar and the floor
		TorchLights.Add(AddLight(ToWorld(Torch) * FVector(0.97, 0.97, 1.0) + FVector(0, 0, 45), Fire, Look.TorchLight, Look.TorchReach, false));
	}
	EmberLight = AddLight(Ember + FVector(0, 0, 105), Fire, Look.EmberLight, Look.TorchReach, true);

	USkyAtmosphereComponent* Sky = NewObject<USkyAtmosphereComponent>(this);
	Sky->SetupAttachment(Root);
	Sky->RegisterComponent();

	UDirectionalLightComponent* Dusk = NewObject<UDirectionalLightComponent>(this);
	Dusk->SetMobility(EComponentMobility::Movable);
	Dusk->SetupAttachment(Root);
	Dusk->SetRelativeRotation(ToRotator(EvoScene::SunTurn(Look)));
	Dusk->Intensity = Look.SunIntensity;
	Dusk->LightColor = FColor(255, 196, 150);
	Dusk->bAtmosphereSunLight = true;
	Dusk->VolumetricScatteringIntensity = 1.5f;
	Dusk->RegisterComponent();
	SunLight = Dusk;

	USkyLightComponent* Ambient = NewObject<USkyLightComponent>(this);
	Ambient->SetMobility(EComponentMobility::Movable);
	Ambient->SetupAttachment(Root);
	Ambient->bRealTimeCapture = true;
	Ambient->Intensity = Look.SkyIntensity;
	Ambient->LightColor = FColor(190, 180, 255);
	Ambient->RegisterComponent();
	SkyLight = Ambient;

	UExponentialHeightFogComponent* Fog = NewObject<UExponentialHeightFogComponent>(this);
	Fog->SetMobility(EComponentMobility::Movable);
	Fog->SetupAttachment(Root);
	Fog->RegisterComponent();
	Fog->SetFogDensity(Look.FogDensity);
	Fog->SetFogHeightFalloff(Look.FogFalloff);
	Fog->SetFogCutoffDistance(Look.EclipseDistance * 0.9f);	// keeps the eclipse sharp
	Fog->SetVolumetricFog(Look.VolumetricFog > 0.f);
	Fog->SetVolumetricFogExtinctionScale(Look.FogThickness);
	FogPart = Fog;
}

void AEvoArena::Tone(const FLinearColor& Glass, const FLinearColor& GlassDeep, const FLinearColor& FogColor, const FLinearColor& SunColor, const FLinearColor& SkyColor, const FLinearColor& Stone)
{
	const auto Tint = [this](int32 Slot, const FLinearColor& Color)
	{
		if (SlotMaterials.IsValidIndex(Slot) && SlotMaterials[Slot]) { Colors.Colors[Slot] = Color; Paint(SlotMaterials[Slot], Color, Colors.Glow[Slot]); }
	};
	Tint(EvoScene::S_Glass, Glass);
	Tint(EvoScene::S_StoneLight, Stone * 1.6f);
	Tint(EvoScene::S_StoneDark, Stone * 0.45f);
	Tint(EvoScene::S_Stone, Stone);
	Tint(EvoScene::S_GlassDeep, GlassDeep);
	if (SunLight) { SunLight->SetLightColor(SunColor); }
	if (SkyLight) { SkyLight->SetLightColor(SkyColor); }
	if (FogPart) { FogPart->SetFogInscatteringColor(FogColor); }
}

void AEvoArena::Breathe(AEvoFx& Fx, const EvoScene::FLook& Look, const FLinearColor& Mood, float MoodAmount, float Time)
{
	EvoScene::FPose Pose;
	Pose.Time = Time; Pose.Trail = Look.BannerSway;
	ApplyPose(Pose);

	const FLinearColor Fire = FMath::Lerp(Colors.Colors[EvoScene::S_Flame], Mood, MoodAmount);
	// Copies, because asking for a second batch can move the first
	EvoScene::FPart Outer, Core;
	for (int32 I = 0; I < TorchLights.Num(); ++I)
	{
		const float Seed = I * 3.f;
		EvoScene::AddFlame(Outer, Core, Torches[I], 34.f, Time, Seed);
		const float Waver = 1.f + Look.TorchFlicker * (0.6f * FMath::Sin(Time * 9.f + Seed) + 0.4f * FMath::Sin(Time * 23.f + Seed * 2.f));
		TorchLights[I]->SetIntensity(Look.TorchLight * Waver);
		TorchLights[I]->SetLightColor(Fire);
	}
	EvoScene::FV3 Base = EmberAt;
	Base.Z += 8.f;
	EvoScene::AddFlame(Outer, Core, Base, 62.f, Time, 9.f);
	EmberLight->SetIntensity(Look.EmberLight * (1.f + Look.TorchFlicker * 0.7f * FMath::Sin(Time * 6.f)));
	Fx.Batch(Fire, Colors.Glow[EvoScene::S_Flame]) = Outer;
	Fx.Batch(Colors.Colors[EvoScene::S_FlameCore], Colors.Glow[EvoScene::S_FlameCore]) = Core;
}
