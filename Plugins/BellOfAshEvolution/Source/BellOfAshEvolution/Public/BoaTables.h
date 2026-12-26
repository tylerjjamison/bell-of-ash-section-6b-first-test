#pragma once

#include "CoreMinimal.h"
#include "BoaRules.h"
#include "BoaSound.h"
#include "BoaTesters.h"
#include "EvoMotion.h"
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
	/** How far the body leans into a stab, in cm */
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") float Thrust = 0.f;
};

// One of a boss's blows. Table: DT_BoaStrikes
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
	/** How fast the boss closes in while raising it. 0 uses BossStep */
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Chase = 0.0;
	/** Leaves a ring of fire from this phase on. 0 is never */
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") int32 FirePhase = 0;
	/** The boss vanishes again straight after it */
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") bool bBlinks = false;
	/** For the Cast shape: Bones or Scythe. Empty is none */
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Casts;
	/** A hit gives the boss a little health back */
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") bool bDrains = false;
};

// A chain of blows and how likely it is. Table: DT_BoaStrings
USTRUCT(BlueprintType)
struct BELLOFASHEVOLUTION_API FBoaStringsRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Row of DT_BoaBosses */
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Boss;
	/** The boss avoids choosing the same one twice. Without strikes this says what to do: toll, bait, hop, throw or blink */
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Memory;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Strikes;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Near = 0.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Far = 0.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Behind = 0.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") int32 MinPhase = 1;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") int32 MaxPhase = 3;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") bool bPunishHeal = false;
	/** How much more the boss likes this against the habit. 1 is no change */
	UPROPERTY(EditAnywhere, Category = "Bell of Ash|Habits") double Rush = 1.0;
	/** How much more the boss likes this against the habit. 1 is no change */
	UPROPERTY(EditAnywhere, Category = "Bell of Ash|Habits") double Drinks = 1.0;
	/** How much more the boss likes this against the habit. 1 is no change */
	UPROPERTY(EditAnywhere, Category = "Bell of Ash|Habits") double Close = 1.0;
	/** How much more the boss likes this against the habit. 1 is no change */
	UPROPERTY(EditAnywhere, Category = "Bell of Ash|Habits") double Mid = 1.0;
	/** How much more the boss likes this against the habit. 1 is no change */
	UPROPERTY(EditAnywhere, Category = "Bell of Ash|Habits") double Distant = 1.0;
	/** The same against someone who has been guarding a lot */
	UPROPERTY(EditAnywhere, Category = "Bell of Ash|Habits") double Blocks = 1.0;
};

// Table: DT_BoaBosses
USTRUCT(BlueprintType)
struct BELLOFASHEVOLUTION_API FBoaBossesRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Title;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Line;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Phase2;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Phase3;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Won;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString ColorHex;
	/** The power this boss held. It is easier to grasp after winning */
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Gift;
	/** What the boss is made of: Stone, Wet, Bone, Bronze or Cloth */
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Body;
	/** Numbers of DT_BoaTuning that differ for this boss, such as BossHealth=640 */
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Tuning;
	/** Which recorded weapon sound the boss swings with */
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Sound;
};

// Table: DT_BoaPlaces. One row for each boss: the room they are fought in
USTRUCT(BlueprintType)
struct BELLOFASHEVOLUTION_API FBoaPlacesRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Title;
	/** Bells, Lanterns or Bones */
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Dress;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString GlassHex;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString GlassDeepHex;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString FogHex;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString SunHex;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString SkyHex;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Fog = 0.015;	// browser only. Unreal uses FogDensity in DT_Look
	/** The plain stone. The light and dark stone follow it */
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString StoneHex;
	/** Stone, Wet, Bone, Bronze or Cloth: how a blow sounds against it */
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Walls;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Floor;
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
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Mercy = 0.0;	// how much less each fall makes the next try hurt
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Tricks = 1.0;	// how often a boss holds a blow back to catch an early dodge
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Warn = 1.0;	// how much longer a boss takes to raise a blow
};

// Table: DT_BoaDodges. A row is the fighter's name, then Ahead, Left, Right or Back
USTRUCT(BlueprintType)
struct BELLOFASHEVOLUTION_API FBoaDodgesRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Title;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Time = 0.5;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Fast = 400.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Slow = 110.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double FastTime = 0.34;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double SafeTo = 0.36;	// seconds nothing can touch you
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Cost = 1.0;	// share of RollCost in DT_BoaTuning
};

// Table: DT_BoaClasses
USTRUCT(BlueprintType)
struct BELLOFASHEVOLUTION_API FBoaClassesRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Title;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Short;	// for forms, such as Cinder Zenks
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Line;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Vigor = 10.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Endurance = 10.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Strength = 10.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Intelligence = 10.0;
	/** Row of DT_BoaWeapons. Its swings are the rows of DT_BoaMoves that start with the same name */
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Weapon;
	/** Stillness or Wind */
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Principle;
	/** The spells only this fighter knows, their own first, with spaces between. Names are rows of DT_BoaPowers */
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Spells;
	/** The spells of their own, with spaces between. Rows of DT_BoaSpells */
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Signs;
	/** What their body does that nobody else's can: Gorge, Blink, Bones, Counter, Undying, Charge, Glass, Blood, Echo or Pack. Empty is nothing */
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Trait;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString TraitDoes;
	/** Who they were before the bell, in the creator's own words */
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Legend;
	/** What opens them in the browser version. Empty is open from the start */
	/** Rarity: D, C, B, A, S or SS. It never changes a number in a fight. D marks a fighter who starts weak, for a challenge */
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Tier;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Gate;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString How;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Lore1;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Lore2;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Lore3;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Lore4;
	/** What this fighter has at stake, and three open questions. The next three lines of lore answer them */
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Stake;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Question1;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Question2;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Question3;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Truth;	// told last of all
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Hails;	// what those who hate this fighter call out, split by |
};

// A spell only one fighter knows. Table: DT_BoaSpells
USTRUCT(BlueprintType)
struct BELLOFASHEVOLUTION_API FBoaSpellsRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Title;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Kind;	// Line, Bolt, Burst, Rain, Dash, Pool, Cut, Ward, Fury or Hook
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Power;	// whose color it wears
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Cost = 0.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Blood = 0.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double CastAt = 0.24;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double CastTime = 0.52;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Reach = 0.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Width = 0.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Speed = 0.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Time = 0.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Count = 1.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Damage = 0.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Posture = 0.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Heal = 0.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Chill = 0.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Burn = 0.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Turn = 0.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Look;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Does;
};

// How each fighter runs, in degrees, by their row in DT_BoaClasses. Table: DT_BoaGaits
USTRUCT(BlueprintType)
struct BELLOFASHEVOLUTION_API FBoaGaitsRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Bell of Ash") float Stride = 30.f;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") float Knee = 60.f;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") float Bob = 3.f;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") float Sway = 4.f;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") float Twist = 7.f;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") float Lean = -8.f;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") float Arm = 24.f;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") float Elbow = 40.f;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") float Cadence = 1.f;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") float Phase = 0.5f;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") float Head = 0.f;
	/** Standing still: how deep the breath is, how fast, how quickly they look about, and how far they stoop */
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") float Breath = 0.7f;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") float Pace = 2.2f;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") float Twitch = 0.f;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") float Stoop = 0.f;
	/** How far above the ground they float, in cm. 0 walks */
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") float Hover = 0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Note;
};

// What a beaten warden leaves you to choose from. Table: DT_BoaMemories
USTRUCT(BlueprintType)
struct BELLOFASHEVOLUTION_API FBoaMemoriesRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Title;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Does;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Gives;	// numbers of DT_BoaTuning it changes, such as LightBase*1.14 or Vigor+1
};

// One of the eight powers: its spell and its always-on gift. Table: DT_BoaPowers
USTRUCT(BlueprintType)
struct BELLOFASHEVOLUTION_API FBoaPowersRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Title;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Adjective;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Art;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString ColorHex;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Does;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString AlwaysOn;
};

// The name of two powers cast as one. Rows are both powers in ring order. Table: DT_BoaFusions
USTRUCT(BlueprintType)
struct BELLOFASHEVOLUTION_API FBoaFusionsRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Title;
};

// Points spent on top of a class. Table: DT_BoaBuilds
USTRUCT(BlueprintType)
struct BELLOFASHEVOLUTION_API FBoaBuildsRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Title;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Line;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Vigor = 0.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Endurance = 0.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Strength = 0.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Intelligence = 0.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Luck = 0.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Faith = 0.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Stillness = 0.0;
};

// The air a fighter carries, out of their own past. Table: DT_BoaAuras
USTRUCT(BlueprintType)
struct BELLOFASHEVOLUTION_API FBoaAurasRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString ColorHex = TEXT("FFFFFF");
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") float Glow = 0.f;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") float Rate = 0.f;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") float Life = 0.f;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") float Size = 0.f;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") float Low = 0.f;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") float High = 0.f;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") float Wide = 0.f;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") float Rise = 0.f;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") float Drift = 0.f;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") float Rim = 0.f;
	/** What it is. Rate is pieces a second, Low to High how far up the body they start, Wide how far out. Rise and Drift are their speed up and ahead */
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Line;
};

// A playtester's personality. Table: DT_BoaTesters
USTRUCT(BlueprintType)
struct BELLOFASHEVOLUTION_API FBoaTestersRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Title;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Habit;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Reaction = 0.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Timing = 0.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Miss = 0.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Learns = 0.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Nerve = 0.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Parry = 0.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Hush = 0.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double HealAt = 0.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Magic = 0.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Shoot = 0.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Heavy = 0.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Chain = 0.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Reserve = 0.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Distance = 0.0;
};

// Table: DT_BoaWeapons
USTRUCT(BlueprintType)
struct BELLOFASHEVOLUTION_API FBoaWeaponsRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Title;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Damage = 1.0;
	/** How much each stat adds to this weapon: S, A, B, C, D, E, or nothing */
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Strength;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Intelligence;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Faith;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Luck;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Posture = 1.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Riposte = 2.6;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Behind = 1.0;
	/** How much it rings against something hard, 0 to 1 */
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Metal = 1.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Tone = 1.0;
	// Looks only, in degrees: how the weapon is held at rest
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") float RestYaw = 51.f;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") float RestPitch = -31.f;
	/** Row of DT_BoaArts: what this weapon can do that no other can. Empty is nothing */
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Art;
	/** Which recorded weapon sound it swings with */
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Sound;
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

// An enemy of the road. Table: DT_BoaFoes
USTRUCT(BlueprintType)
struct BELLOFASHEVOLUTION_API FBoaFoesRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Title;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Model;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Tall = 1.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Health = 60.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Radius = 11.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Speed = 70.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double TurnRate = 4.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Sees = 260.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Near = 70.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Poise = 1.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Wait = 1.0;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") int32 Essence = 10;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Manner;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Body;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Note;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Sound;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") double Rises = 0.0;
};

// A place, a thing or a person on the road. Table: DT_BoaMap. The numbers are text because many cells are empty
USTRUCT(BlueprintType)
struct BELLOFASHEVOLUTION_API FBoaMapRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Kind;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Title;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString X;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Y;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString X1;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Y1;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Face;
	UPROPERTY(EditAnywhere, Category = "Bell of Ash") FString Text;
};

/** Adds the 17.3 tables to the shared ones. */
UCLASS()
class BELLOFASHEVOLUTION_API UBoaTables : public UEvoTables
{
	GENERATED_BODY()

public:
	bool LoadFight(FName ClassRow, FName Difficulty, FName BuildRow = TEXT("Fresh"), FName InBossRow = TEXT("Ossric"), bool bRoad = false);	// bRoad loads the way there as well as the fight
	bool LoadRoad();
	void Teach(const FString& Who, std::vector<Boa::FCombo>& To);
	FString MapTitle(const std::string& Name) const { const FBoaMapRow* R = Places.Find(FString(UTF8_TO_TCHAR(Name.c_str()))); return R ? R->Title : FString(UTF8_TO_TCHAR(Name.c_str())); }
	FString MapText(const std::string& Name) const { const FBoaMapRow* R = Places.Find(FString(UTF8_TO_TCHAR(Name.c_str()))); return R ? R->Text : FString(); }
	TMap<FString, FBoaMapRow> Places;
	Boa::FSoundBank Bank;	// recordings, off until they are imported. The sounds made in code play instead
	std::string WeaponSound, BossSound;
	std::vector<std::string> FoeSounds;
	FString Say(const TCHAR* TextRow) const;
	TArray<FName> RowNames(const TCHAR* Table) const;
	FBoaPowersRow Powers[Boa::Powers];
	FLinearColor PowerColors[Boa::Powers];
	const FBoaPowersRow& PowerInfo(Boa::EPrinciple Power) const { return Powers[static_cast<int32>(Power)]; }
	const FLinearColor& PowerColor(Boa::EPrinciple Power) const { return PowerColors[static_cast<int32>(Power)]; }
	FString FusionName(Boa::EPrinciple A, Boa::EPrinciple B) const;
	FString FormName(const Boa::FSim& Sim) const;	// such as Cinder Zenks
	FString ArtName(const Boa::FSim& Sim, Boa::EArt Art) const;
	FString SpellName(Boa::EPrinciple Power) const { return PowerInfo(Power).Art; }
	Boa::FPersona Persona(FName TesterRow);
	const FLinearColor& SpellColor(const Boa::FSign& Sign) const { return PowerColor(Sign.Power); }
	FString SpellLook(const Boa::FSign& Sign) const { return SpellRow(Sign).Look; }
	const FBoaSpellsRow& SpellRow(const Boa::FSign& Sign) const;
	FBoaTestersRow TesterInfo(FName TesterRow) { return Row<FBoaTestersRow>(TEXT("BoaTesters"), TesterRow); }

	Boa::FConfig Fight;
	FBoaClassesRow Hero;
	EvoScene::FGait Gait;
	FBoaAurasRow Aura;
	FLinearColor AuraColor = FLinearColor::White;
	TArray<FBoaSpellsRow> Signs;	// in the order of Fight.Signs
	FBoaWeaponsRow Weapon;
	FBoaBuildsRow Build;
	FName HeroRow;
	FBoaBossesRow Boss;
	FBoaPlacesRow Place;
	FName BossRow;
	FLinearColor BossColor = FLinearColor::White;
	FBoaMovesRow Moves[4];	// three lights, then the heavy
};
