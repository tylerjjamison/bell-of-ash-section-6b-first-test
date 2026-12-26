#pragma once

#include "CoreMinimal.h"
#include "EvoMotion.h"
#include "EvoTables.h"
#include "GameFramework/Actor.h"
#include "EvoVisuals.generated.h"

class UDirectionalLightComponent;
class UDirectionalLightComponent;
class USkyLightComponent;
class UExponentialHeightFogComponent;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class UProceduralMeshComponent;

/** Shows a low-poly model from EvoScene: one mesh per moving piece, one section per color. */
UCLASS(NotPlaceable)
class BELLOFASHEVOLUTION_API AEvoModelActor : public AActor
{
	GENERATED_BODY()

public:
	AEvoModelActor();
	/** Detail is how fine the ash is sculpted, in cm. */
	void Show(const EvoScene::FModel& InModel, const UEvoTables& Tables, float Detail);
	void ApplyPose(const EvoScene::FPose& Pose);
	void SetTint(const FLinearColor& Tint, float Amount);
	/** How strongly fire shows through the cracks in the ash */
	void SetHeat(float Heat);

	static UMaterialInstanceDynamic* MakeMaterial(UObject* Owner, bool bGlow, bool bAsh = false);
	static void Paint(UMaterialInstanceDynamic* Material, const FLinearColor& Color, float Glow);
	static void Upload(UProceduralMeshComponent* Mesh, int32 Section, const EvoScene::FPart& Part);

protected:
	UPROPERTY()
	TObjectPtr<USceneComponent> Root;
	UPROPERTY()
	TArray<TObjectPtr<UProceduralMeshComponent>> Pieces;
	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> SlotMaterials;	// one per color, null when unused
	UPROPERTY()
	TObjectPtr<UMaterialInterface> Plain;	// only here so a packaged game includes it

	EvoScene::FModel Model;
	EvoScene::FPose LastPose;
	FEvoPalette Colors;
	FLinearColor LastTint = FLinearColor::Black;
	float LastAmount = 0.f, LastHeat = -1.f, AshAmount = 0.f;
};

/** A fighter. Works out its own stride and cloth motion from how it moves. */
UCLASS(NotPlaceable)
class BELLOFASHEVOLUTION_API AEvoFighterVisual : public AEvoModelActor
{
	GENERATED_BODY()

public:
	/** SwingYaw turns the weapon side to side, SwingPitch raises it, Lean tips the body. All in degrees. */
	void Animate(const FVector& Location, float YawDegrees, float SwingYaw, float SwingPitch, float Lean, float Spin, float CloakTrail, float DeltaSeconds, float Reach = 0.f, float Gust = 0.f);
	/** What a jointed fighter performs. Set it before Animate. Other fighters ignore it. */
	/** Set while they dodge. The whole body follows it instead of the walk */
	EvoScene::FDodgeCue Dodge;
	EvoScene::FActCue Act;
	EvoScene::FCue Cue;
	/** How they run, from DT_BoaGaits, and how they stand to fight. Fly is how far a sword nobody holds has left its owner */
	EvoScene::FGait Gait;
	EvoScene::FStance Stance;
	float Fly = 0.f;
	bool IsJointed() const { return Model.bJointed; }
	/** The foot that came down in this frame: 0 left, 1 right, 2 both feet after a dodge, -1 for none */
	int32 Planted = -1;
	float Pace() const { return Speed; }
	/** How a long weapon sits in the hand, in degrees, and whether the hand is empty. Set them before Animate. */
	float Grip = 0.f, GripRoll = 0.f;
	bool bBare = false;
	/** How swollen the Glutted Oracle's belly is, from 0 to 1. */
	float Full = 0.f;
	void SetBlade(const FLinearColor& Color, float Glow);
	/** World positions of the two ends of the blade, for the trail. */
	/** Where the glass of a carried lamp is. False when this fighter has none */
	bool GetLamp(EvoScene::FV3& At) const;
	void GetBlade(EvoScene::FV3& Base, EvoScene::FV3& Tip) const;

private:
	FVector LastLocation = FVector::ZeroVector;
	bool bPlaced = false;
	float Speed = 0.f, Phase = 0.f, Clock = 0.f, FacingYaw = 0.f, SinceStep = 1.f;
	int32 Standing = 0;	// the foot that carries the weight
	bool bAir = false;
	EvoScene::FMover Mover;
};

/** Everything that changes shape every frame: ground marks, flames, trails, auras, sparks and drifting embers. */
UCLASS(NotPlaceable)
class BELLOFASHEVOLUTION_API AEvoFx : public AActor
{
	GENERATED_BODY()

public:
	AEvoFx();
	EvoScene::FPart& Batch(const FLinearColor& Color, float Glow);
	void Burst(const FVector& Location, const FVector& Direction, int32 Count, float Speed, float Spread, float Size, float Life, const FLinearColor& Color, float Glow);
	void StepSparks(float DeltaSeconds);
	void DrawMotes(const FVector& Around, const EvoScene::FLook& Look, const FLinearColor& Color, float Glow, float Time);
	/** Sends this frame's shapes to the screen and starts the next frame empty. */
	void Commit();

private:
	struct FBatch
	{
		FLinearColor Color = FLinearColor::White;
		float Glow = 0.f;
		EvoScene::FPart Part;
	};
	struct FSpark
	{
		EvoScene::FV3 At, Velocity;
		float Age = 0.f, Life = 1.f, Size = 5.f, Glow = 0.f, Turn = 0.f;
		FLinearColor Color = FLinearColor::White;
	};

	UPROPERTY()
	TObjectPtr<UProceduralMeshComponent> Mesh;
	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> Lit;
	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> Glowing;
	TArray<FBatch> Batches;
	TArray<FSpark> Sparks;
	int32 Used = 0, LastSections = 0;
};

/** The arena, its sky, its fog and its fires. */
UCLASS(NotPlaceable)
class BELLOFASHEVOLUTION_API AEvoArena : public AEvoModelActor
{
	GENERATED_BODY()

public:
	void Build(float Radius, const FVector& Ember, const UEvoTables& Tables, EvoScene::EDress Dress = EvoScene::EDress::Bells, bool bWayIn = false);	// bWayIn leaves the passage open for the road
	/** The colors of one place, from DT_BoaPlaces */
	void Tone(const FLinearColor& Glass, const FLinearColor& GlassDeep, const FLinearColor& FogColor, const FLinearColor& SunColor, const FLinearColor& SkyColor, const FLinearColor& Stone);
	void Breathe(AEvoFx& Fx, const EvoScene::FLook& Look, const FLinearColor& Mood, float MoodAmount, float Time);

private:
	UPROPERTY()
	TArray<TObjectPtr<UPointLightComponent>> TorchLights;
	UPROPERTY()
	TObjectPtr<UPointLightComponent> EmberLight;
	UPROPERTY()
	TObjectPtr<UDirectionalLightComponent> SunLight;
	UPROPERTY()
	TObjectPtr<USkyLightComponent> SkyLight;
	UPROPERTY()
	TObjectPtr<UExponentialHeightFogComponent> FogPart;
	std::vector<EvoScene::FV3> Torches;
	EvoScene::FV3 EmberAt;

	UPointLightComponent* AddLight(const FVector& Location, const FLinearColor& Color, float Candela, float Reach, bool bShadows);
};
