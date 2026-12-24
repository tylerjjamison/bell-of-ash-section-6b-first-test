#pragma once

#include "CoreMinimal.h"
#include "BoaRules.h"
#include "EvoTables.h"
#include "BoaTables.generated.h"

// One of the player's swings, or the heavy. Table: DT_BoaMoves
USTRUCT(BlueprintType)
struct BELLOFASHEVOLUTION_API FBoaMovesRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double WindUp = 0.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Active = 0.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Recover = 0.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Stamina = 0.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Reach = 0.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Arc = 0.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Lunge = 0.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Damage = 1.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") bool bBig = false;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") bool bHop = false;
	// Looks only, in radians
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") float SweepStart = 0.f;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") float SweepEnd = 0.f;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") float LiftStart = 0.f;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") float LiftEnd = 0.f;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") float Lean = 0.f;
};

// One of Ossric's blows. Table: DT_BoaStrikes
USTRUCT(BlueprintType)
struct BELLOFASHEVOLUTION_API FBoaStrikesRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Pose;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Shape;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double WindUp = 0.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Active = 0.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Reach = 0.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Arc = 0.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Damage = 0.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Lunge = 0.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") bool bParryable = false;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Side = 1.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Delay = 0.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Recover = 0.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Gap = 0.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Offset = 0.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Radius = 0.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Length = 0.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Width = 0.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double TurnRate = 5.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double AimLock = 0.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") int32 BellPhase = 0;
};

// A chain of blows and how likely it is. Table: DT_BoaStrings
USTRUCT(BlueprintType)
struct BELLOFASHEVOLUTION_API FBoaStringsRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Memory;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Strikes;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Near = 0.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Far = 0.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Behind = 0.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") int32 MinPhase = 1;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") int32 MaxPhase = 3;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") bool bPunishHeal = false;
};

// Table: DT_BoaDifficulty
USTRUCT(BlueprintType)
struct BELLOFASHEVOLUTION_API FBoaDifficultyRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double DamageTaken = 1.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double EnemyHealth = 1.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double ParryWindow = 0.24;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double BossRest = 1.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") int32 Flasks = 4;
};

// Table: DT_BoaClasses
USTRUCT(BlueprintType)
struct BELLOFASHEVOLUTION_API FBoaClassesRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Title;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Line;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Vigor = 10.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Endurance = 10.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Strength = 10.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Lore1;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Lore2;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Lore3;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Lore4;
};

// Table: DT_BoaTuning
USTRUCT(BlueprintType)
struct BELLOFASHEVOLUTION_API FBoaTuningRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Value = 0.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Note;
};

// Table: DT_BoaText
USTRUCT(BlueprintType)
struct BELLOFASHEVOLUTION_API FBoaTextRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Text;
};

/** Adds the 17.3 tables to the shared ones. */
UCLASS()
class BELLOFASHEVOLUTION_API UBoaTables : public UEvoTables
{
	GENERATED_BODY()

public:
	bool LoadFight(FName ClassRow, FName Difficulty);
	FString Say(const TCHAR* TextRow) const;

	Boa::FConfig Fight;
	FBoaClassesRow Hero;
	FBoaMovesRow Moves[4];	// three lights, then the heavy
};
