#pragma once

#include "CoreMinimal.h"
#include "EvoRules.h"
#include "EvoScene.h"
#include "EvoSound.h"
#include "GameFramework/Pawn.h"
#include "EvoPawn.generated.h"

class AEvoArena;
class AEvoFighterVisual;
class AEvoFx;
class UCameraComponent;
class UEvoTables;
class UPointLightComponent;
class UResonanceComponent;

struct FEvoRing
{
	FVector Center;
	float Radius;
	FLinearColor Color;
	float Age;
	float Life;
};

struct FEvoTrailPoint
{
	EvoScene::FV3 Base, Tip;
	float Age = 0.f;
};


/** Nameless in the evolution test. Reads input, runs the combat rules and shows the result. */
UCLASS()
class BELLOFASHEVOLUTION_API AEvoPawn : public APawn
{
	GENERATED_BODY()

public:
	AEvoPawn();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	TObjectPtr<UResonanceComponent> Resonance;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	TObjectPtr<UCameraComponent> Camera;

	// Read by the HUD
	UPROPERTY()
	TObjectPtr<UEvoTables> Tables;
	Evo::FSim Sim;
	bool bReady = false;
	bool bShowHelp = true;
	FString MessageText;
	float MessageAge = 99.f;
	FString BannerText, BannerSub;
	FLinearColor BannerColor = FLinearColor::White;
	float BannerAge = 99.f;
	int32 Kills = 0, Deaths = 0;

private:
	UPROPERTY()
	TObjectPtr<AEvoArena> Arena;
	UPROPERTY()
	TObjectPtr<AEvoFx> Fx;
	UPROPERTY()
	TObjectPtr<UPointLightComponent> AuraLight;
	UPROPERTY()
	TObjectPtr<AEvoFighterVisual> Body;
	UPROPERTY()
	TMap<int32, TObjectPtr<AEvoFighterVisual>> FoeBodies;

	Evo::FInput Input;
	TArray<FEvoRing> Rings;
	TArray<FEvoTrailPoint> Trail;
	FLinearColor Mood = FLinearColor::White, TrailColor = FLinearColor::White;
	float MoodAmount = 0.f, Clock = 0.f, Dread = 0.f;
	float Accumulator = 0.f, CameraYaw = 0.f, CameraPitch = 0.f, Shake = 0.f;

	void ReadInput(float DeltaSeconds);
	void PlaytestKeys();
	void HandleEvents();
	void UpdateBodies(float DeltaSeconds);
	void UpdateTrail(float DeltaSeconds);
	void UpdateAura(float DeltaSeconds);
	void UpdateMood(float DeltaSeconds);
	void BuildArena();
	void UpdateCamera(float DeltaSeconds);
	void DrawTells();
	void DrawArc(const Evo::FV2& Center, float Face, float HalfAngleDegrees, float Radius, const FLinearColor& Color, float Thickness, bool bSides) const;
	void DrawRing(const FVector& Center, float Radius, const FLinearColor& Color, float Thickness) const;
	void Burst(const FVector& Location, const Evo::FV2& Direction, int32 Count, float Speed, float Spread, float Size, float Life, const FLinearColor& Color, float Glow);
	void PlayTone(EEvoSound Kind, float Volume);
	void ShowMessage(const FString& Text);
};
