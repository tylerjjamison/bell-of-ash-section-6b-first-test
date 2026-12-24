#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EvoVisuals.generated.h"

class UMaterialInstanceDynamic;
class UStaticMesh;
class UStaticMeshComponent;

/** Something built from Unreal's basic shapes. Stand-ins until the real low-poly models go in. */
UCLASS(NotPlaceable)
class BELLOFASHEVOLUTION_API AEvoShapeActor : public AActor
{
	GENERATED_BODY()

public:
	AEvoShapeActor();

	USceneComponent* AddPivot(USceneComponent* Parent, const FVector& Location);
	UStaticMeshComponent* AddShape(USceneComponent* Parent, const TCHAR* Shape, const FVector& Location, const FRotator& Rotation, const FVector& SizeCm, const FLinearColor& Color);
	void SetTint(const FLinearColor& Tint, float Amount);

protected:
	UPROPERTY()
	TObjectPtr<USceneComponent> Root;
	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> Materials;
	TArray<FLinearColor> Colors;
	FLinearColor LastTint = FLinearColor::Black;
	float LastAmount = 0.f;
};

/** A fighter: body, hood and a weapon on a pivot that swings. */
UCLASS(NotPlaceable)
class BELLOFASHEVOLUTION_API AEvoFighterVisual : public AEvoShapeActor
{
	GENERATED_BODY()

public:
	void BuildNameless();
	void BuildHollow();
	/** Yaw swings the blade side to side, Pitch raises it, Lean tips the body, all in degrees. */
	void Pose(const FVector& Location, float YawDegrees, float SwingYaw, float SwingPitch, float Lean, float Spin);
	void SetBlade(const FLinearColor& Color);

private:
	UPROPERTY()
	TObjectPtr<USceneComponent> Body;
	UPROPERTY()
	TObjectPtr<USceneComponent> Arm;
	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> Blade;
};

/** Sparks from a hit, or the pieces of a slain enemy. */
UCLASS(NotPlaceable)
class BELLOFASHEVOLUTION_API AEvoBurst : public AEvoShapeActor
{
	GENERATED_BODY()

public:
	AEvoBurst();
	void Launch(int32 Count, const FVector& Direction, float Speed, float Spread, float PieceSize, float Life, const FLinearColor& Color);
	virtual void Tick(float DeltaSeconds) override;

private:
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Pieces;
	TArray<FVector> Velocities;
	float Age = 0.f;
	float LifeTime = 1.f;
	float Size = 5.f;
};

/** The test arena: floor, broken pillars, ember and lights. */
UCLASS(NotPlaceable)
class BELLOFASHEVOLUTION_API AEvoArena : public AEvoShapeActor
{
	GENERATED_BODY()

public:
	void Build(float Radius, const FVector& Ember);

private:
	void AddLight(const FVector& Location, const FLinearColor& Color, float Candelas, float Radius);
};
