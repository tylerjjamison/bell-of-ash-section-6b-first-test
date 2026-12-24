#include "EvoVisuals.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

// Approximate colors from section 12 of the Game Bible
namespace EvoColor
{
	static FLinearColor Hex(const TCHAR* Code) { return FLinearColor(FColor::FromHex(Code)); }
}

AEvoShapeActor::AEvoShapeActor()
{
	PrimaryActorTick.bCanEverTick = false;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Root->SetMobility(EComponentMobility::Movable);
	RootComponent = Root;
}

USceneComponent* AEvoShapeActor::AddPivot(USceneComponent* Parent, const FVector& Location)
{
	USceneComponent* Pivot = NewObject<USceneComponent>(this);
	Pivot->SetMobility(EComponentMobility::Movable);
	Pivot->SetupAttachment(Parent);
	Pivot->SetRelativeLocation(Location);
	Pivot->RegisterComponent();
	return Pivot;
}

UStaticMeshComponent* AEvoShapeActor::AddShape(USceneComponent* Parent, const TCHAR* Shape, const FVector& Location, const FRotator& Rotation, const FVector& SizeCm, const FLinearColor& Color)
{
	UStaticMeshComponent* Mesh = NewObject<UStaticMeshComponent>(this);
	Mesh->SetMobility(EComponentMobility::Movable);
	Mesh->SetupAttachment(Parent);
	Mesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"), Shape, Shape)));
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetRelativeLocationAndRotation(Location, Rotation);
	Mesh->SetRelativeScale3D(SizeCm / 100.0);	// the basic shapes are 100 cm across
	Mesh->RegisterComponent();
	UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(Base, this);
	Material->SetVectorParameterValue(TEXT("Color"), Color);
	Mesh->SetMaterial(0, Material);
	Materials.Add(Material);
	Colors.Add(Color);
	return Mesh;
}

void AEvoShapeActor::SetTint(const FLinearColor& Tint, float Amount)
{
	if (Amount == LastAmount && Tint == LastTint) { return; }
	LastAmount = Amount; LastTint = Tint;
	for (int32 I = 0; I < Materials.Num(); ++I)
	{
		Materials[I]->SetVectorParameterValue(TEXT("Color"), FMath::Lerp(Colors[I], Tint, Amount));
	}
}

// ---------- Fighters ----------
void AEvoFighterVisual::BuildNameless()
{
	const FLinearColor Bone = EvoColor::Hex(TEXT("D8CFBC")), Cloth = EvoColor::Hex(TEXT("A79C88")), Dark = EvoColor::Hex(TEXT("1D1626")), Shard = EvoColor::Hex(TEXT("C6D4E6"));
	Body = AddPivot(Root, FVector::ZeroVector);
	AddShape(Body, TEXT("Cone"), FVector(0, 0, 62), FRotator::ZeroRotator, FVector(78, 70, 125), Cloth);
	AddShape(Body, TEXT("Cylinder"), FVector(0, 0, 105), FRotator::ZeroRotator, FVector(36, 46, 56), Bone);
	AddShape(Body, TEXT("Sphere"), FVector(0, 0, 152), FRotator::ZeroRotator, FVector(40, 38, 46), Bone);
	AddShape(Body, TEXT("Cone"), FVector(-10, 0, 176), FRotator(28, 0, 0), FVector(30, 30, 36), Bone);
	AddShape(Body, TEXT("Sphere"), FVector(11, 0, 150), FRotator::ZeroRotator, FVector(24, 26, 32), Dark);
	// Strips of shredded cloak
	for (int32 I = 0; I < 5; ++I)
	{
		AddShape(Body, TEXT("Cube"), FVector(-24, (I - 2) * 13, 78 - (I % 2) * 12), FRotator(-14, 0, (I - 2) * 4), FVector(4, 11, 105 - (I % 3) * 16), Bone);
	}
	// A sword of floating shards
	Arm = AddPivot(Body, FVector(14, 30, 108));
	AddShape(Arm, TEXT("Cylinder"), FVector(28, 0, 0), FRotator(90, 0, 0), FVector(5, 5, 24), Dark);
	for (int32 I = 0; I < 6; ++I)
	{
		UStaticMeshComponent* Piece = AddShape(Arm, TEXT("Cube"), FVector(50 + I * 19, (I % 2) * 4 - 2, (I % 3) * 3 - 3), FRotator(I * 9 - 20, 0, I * 14), FVector(15, 3, 11 - I), Shard);
		Blade.Add(Cast<UMaterialInstanceDynamic>(Piece->GetMaterial(0)));
	}
}

void AEvoFighterVisual::BuildHollow()
{
	const FLinearColor Skin = EvoColor::Hex(TEXT("574C60")), Iron = EvoColor::Hex(TEXT("3A3040")), Red = EvoColor::Hex(TEXT("8F1F1C")), Eye = EvoColor::Hex(TEXT("FF6A1C"));
	Body = AddPivot(Root, FVector::ZeroVector);
	AddShape(Body, TEXT("Cylinder"), FVector(0, -13, 40), FRotator::ZeroRotator, FVector(18, 18, 80), Iron);
	AddShape(Body, TEXT("Cylinder"), FVector(0, 13, 40), FRotator::ZeroRotator, FVector(18, 18, 80), Iron);
	AddShape(Body, TEXT("Cube"), FVector(0, 0, 112), FRotator(-8, 0, 0), FVector(34, 56, 66), Skin);
	AddShape(Body, TEXT("Cube"), FVector(18, 0, 82), FRotator::ZeroRotator, FVector(4, 26, 50), Red);
	AddShape(Body, TEXT("Sphere"), FVector(8, 0, 164), FRotator::ZeroRotator, FVector(36, 34, 42), Skin);
	AddShape(Body, TEXT("Cube"), FVector(25, 0, 168), FRotator::ZeroRotator, FVector(5, 22, 5), Eye);
	Arm = AddPivot(Body, FVector(16, 34, 118));
	UStaticMeshComponent* Sword = AddShape(Arm, TEXT("Cube"), FVector(88, 0, 0), FRotator::ZeroRotator, FVector(130, 4, 13), Iron);
	Blade.Add(Cast<UMaterialInstanceDynamic>(Sword->GetMaterial(0)));
}

void AEvoFighterVisual::Pose(const FVector& Location, float YawDegrees, float SwingYaw, float SwingPitch, float Lean, float Spin)
{
	SetActorLocationAndRotation(Location, FRotator(0, YawDegrees, 0));
	const bool bTucked = Spin != 0.f;
	const FRotator Tip(Lean + Spin, 0, 0);
	// A roll is drawn as a half-size tuck turning about its middle, so it never clips the floor
	Body->SetRelativeScale3D(FVector(bTucked ? 0.5 : 1.0));
	Body->SetRelativeLocationAndRotation(bTucked ? FVector(0, 0, 48) - Tip.RotateVector(FVector(0, 0, 48)) : FVector::ZeroVector, Tip);
	Arm->SetRelativeRotation(FRotator(SwingPitch, SwingYaw, 0));
}

void AEvoFighterVisual::SetBlade(const FLinearColor& Color)
{
	for (UMaterialInstanceDynamic* Material : Blade)
	{
		if (Material) { Material->SetVectorParameterValue(TEXT("Color"), Color); }
	}
}

// ---------- Bursts ----------
AEvoBurst::AEvoBurst() { PrimaryActorTick.bCanEverTick = true; }

void AEvoBurst::Launch(int32 Count, const FVector& Direction, float Speed, float Spread, float PieceSize, float Life, const FLinearColor& Color)
{
	Size = PieceSize; LifeTime = Life;
	for (int32 I = 0; I < Count; ++I)
	{
		const FVector Start = FMath::VRand() * PieceSize;
		UStaticMeshComponent* Piece = AddShape(Root, TEXT("Cube"), Start, FRotator(FMath::FRandRange(0.f, 360.f), FMath::FRandRange(0.f, 360.f), 0), FVector(PieceSize), Color);
		Piece->SetCastShadow(false);
		Pieces.Add(Piece);
		Velocities.Add((Direction + FMath::VRand() * Spread + FVector(0, 0, 0.35)) * Speed * FMath::FRandRange(0.4f, 1.2f));
	}
}

void AEvoBurst::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;
	if (Age >= LifeTime) { Destroy(); return; }
	const double Floor = Size * 0.5 - GetActorLocation().Z;
	for (int32 I = 0; I < Pieces.Num(); ++I)
	{
		Velocities[I].Z -= 1400.0 * DeltaSeconds;
		FVector At = Pieces[I]->GetRelativeLocation() + Velocities[I] * DeltaSeconds;
		if (At.Z < Floor) { At.Z = Floor; Velocities[I] *= FVector(0.6, 0.6, -0.35); }
		Pieces[I]->SetRelativeLocation(At);
		Pieces[I]->SetRelativeScale3D(FVector(Size / 100.0 * (1.0 - Age / LifeTime)));
	}
}

// ---------- Arena ----------
void AEvoArena::AddLight(const FVector& Location, const FLinearColor& Color, float Candelas, float Radius)
{
	UPointLightComponent* Light = NewObject<UPointLightComponent>(this);
	Light->SetMobility(EComponentMobility::Movable);
	Light->SetupAttachment(Root);
	Light->SetRelativeLocation(Location);
	Light->IntensityUnits = ELightUnits::Candelas;
	Light->Intensity = Candelas;
	Light->AttenuationRadius = Radius;
	Light->LightColor = Color.ToFColor(true);
	Light->CastShadows = false;
	Light->RegisterComponent();
}

void AEvoArena::Build(float Radius, const FVector& Ember)
{
	const FLinearColor Stone = EvoColor::Hex(TEXT("574C60")), Shadow = EvoColor::Hex(TEXT("1D1626")), Gold = EvoColor::Hex(TEXT("F0A830")), Torch = EvoColor::Hex(TEXT("FF6A1C"));
	const double R = Radius;
	AddShape(Root, TEXT("Cylinder"), FVector(0, 0, -60), FRotator::ZeroRotator, FVector(R * 8, R * 8, 100), Shadow);
	AddShape(Root, TEXT("Cylinder"), FVector(0, 0, -25), FRotator::ZeroRotator, FVector(R * 2 + 160, R * 2 + 160, 50), Stone);
	// Gold lines set into the floor
	for (int32 I = 0; I < 4; ++I)
	{
		AddShape(Root, TEXT("Cube"), FVector(0, 0, 0), FRotator(0, I * 45, 0), FVector(R * 2, 6, 2), Gold);
	}
	const int32 Pillars = 16;
	for (int32 I = 0; I < Pillars; ++I)
	{
		const double A = UE_DOUBLE_TWO_PI * I / Pillars;
		const FVector At(FMath::Cos(A) * (R + 40), FMath::Sin(A) * (R + 40), 0);
		const double Height = 170 + (I * 7 % 5) * 70;
		const FRotator Turn(0, FMath::RadiansToDegrees(A), 0);
		AddShape(Root, TEXT("Cube"), At + FVector(0, 0, Height / 2), Turn, FVector(70, 70, Height), Stone);
		AddShape(Root, TEXT("Cube"), At + FVector(0, 0, Height + 8), Turn, FVector(86, 86, 16), Gold);
		if (I % 4 == 2)
		{
			const FVector Flame = FVector(FMath::Cos(A) * (R - 40), FMath::Sin(A) * (R - 40), 150);
			AddShape(Root, TEXT("Cylinder"), Flame - FVector(0, 0, 75), FRotator::ZeroRotator, FVector(10, 10, 150), Shadow);
			AddShape(Root, TEXT("Cone"), Flame + FVector(0, 0, 14), FRotator::ZeroRotator, FVector(24, 24, 40), Torch);
			AddLight(Flame + FVector(0, 0, 60), Torch, 60.f, 1600.f);
		}
	}
	AddShape(Root, TEXT("Cylinder"), Ember + FVector(0, 0, 8), FRotator::ZeroRotator, FVector(110, 110, 16), Shadow);
	AddShape(Root, TEXT("Cone"), Ember + FVector(0, 0, 42), FRotator::ZeroRotator, FVector(44, 44, 64), Torch);
	AddLight(Ember + FVector(0, 0, 110), Gold, 50.f, 1100.f);
	// Dim fill so shapes stay readable away from the torches
	AddLight(FVector(0, 0, 1200), EvoColor::Hex(TEXT("8D86C8")), 180.f, 6000.f);

	UDirectionalLightComponent* Dusk = NewObject<UDirectionalLightComponent>(this);
	Dusk->SetMobility(EComponentMobility::Movable);
	Dusk->SetupAttachment(Root);
	Dusk->SetRelativeRotation(FRotator(-28, 35, 0));
	Dusk->Intensity = 2.5f;
	Dusk->LightColor = EvoColor::Hex(TEXT("FFC38A")).ToFColor(true);
	Dusk->RegisterComponent();

	UExponentialHeightFogComponent* Fog = NewObject<UExponentialHeightFogComponent>(this);
	Fog->SetMobility(EComponentMobility::Movable);
	Fog->SetupAttachment(Root);
	Fog->RegisterComponent();
	Fog->SetFogDensity(0.03f);
}
