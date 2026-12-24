#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "EvoRows.generated.h"

// The eight principles in ring order (section 6B). This test uses Stillness, Wind and Fire.
UENUM(BlueprintType)
enum class EEvoPrinciple : uint8
{
	Stillness,
	Cold,
	Water,
	Wind,
	Anger,
	Heat,
	Fire,
	Essentialism
};

// A playable class and its rank caps. Table: DT_Class
USTRUCT(BlueprintType)
struct BELLOFASHEVOLUTION_API FEvoClassRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	FString DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	float Vitality = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	float Stamina = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	float Power = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	float Magic = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	int32 HealCharges = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	int32 CapStillness = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	int32 CapWind = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	int32 CapFire = 0;

};

// One of the eight principles. Table: DT_Principles
USTRUCT(BlueprintType)
struct BELLOFASHEVOLUTION_API FEvoPrinciplesRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	EEvoPrinciple Principle = EEvoPrinciple::Stillness;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	FString DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	FString Meaning;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	FString RaisedBy;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	float XPPerEvent = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	int32 TechniqueRank = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	FString TechniqueName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	FString TechniqueHint;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	FString ColorHex;

};

// Passive bonuses at one rank. Table: DT_PrincipleRanks
USTRUCT(BlueprintType)
struct BELLOFASHEVOLUTION_API FEvoPrincipleRanksRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	EEvoPrinciple Principle = EEvoPrinciple::Stillness;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	int32 Rank = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	FString RankName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	float TotalXP = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	float TellLead = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	float ParryWindowBonus = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	float CounterBonus = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	float SpeedBonus = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	float ReachBonus = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	float StaminaSave = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	float BurnPerSecond = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	float BurnTime = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	float BurstDamage = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	float BurstRadius = 0.f;

};

// An active technique, unlocked at Chord. Table: DT_Techniques
USTRUCT(BlueprintType)
struct BELLOFASHEVOLUTION_API FEvoTechniquesRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	EEvoPrinciple Principle = EEvoPrinciple::Stillness;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	float StaminaCost = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	float MagicCost = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	float Cooldown = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	float CastTime = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	float Duration = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	float Distance = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	float ChargeTime = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	float KeepTime = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	float DamageMult = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	float BurnMult = 0.f;

};

// Timing, reach and damage of one attack. Table: DT_Attacks
USTRUCT(BlueprintType)
struct BELLOFASHEVOLUTION_API FEvoAttacksRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	float WindUp = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	float Active = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	float Recovery = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	int32 Hits = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	float HitGap = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	float DamageMult = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	float Reach = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	float HalfAngle = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	float StaminaCost = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	float Lunge = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	float Knockback = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	float FreezeFrames = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	float StaggerTime = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	bool bParryable = false;

};

// One enemy type. Table: DT_Enemies
USTRUCT(BlueprintType)
struct BELLOFASHEVOLUTION_API FEvoEnemiesRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	FString DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	float Health = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	float Damage = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	float Speed = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	float Radius = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	float AttackRange = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	float HoldRange = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	float IntentTime = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	float CooldownMin = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	float CooldownMax = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	float OverheadChance = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	float TurnRate = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	float WindUpTurnRate = 0.f;

};

// A single number. Table: DT_Tuning
USTRUCT(BlueprintType)
struct BELLOFASHEVOLUTION_API FEvoTuningRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	float Value = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	FString Note;

};

// A visual setting. Table: DT_Look
USTRUCT(BlueprintType)
struct BELLOFASHEVOLUTION_API FEvoLookRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	float Value = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	FString Note;
};

// A color. Glow above 0 makes it shine. Table: DT_Palette
USTRUCT(BlueprintType)
struct BELLOFASHEVOLUTION_API FEvoPaletteRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	FString ColorHex;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	float Glow = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	FString Note;
};

// A line of on-screen text. Table: DT_Messages
USTRUCT(BlueprintType)
struct BELLOFASHEVOLUTION_API FEvoMessagesRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	FString Text;

};

