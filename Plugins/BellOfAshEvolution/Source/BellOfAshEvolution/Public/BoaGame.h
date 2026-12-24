#pragma once

#include "CoreMinimal.h"
#include "BoaRules.h"
#include "BoaTesters.h"
#include "EvoGameMode.h"
#include "EvoHUD.h"
#include "EvoScene.h"
#include "EvoSound.h"
#include "GameFramework/Pawn.h"
#include "Templates/SubclassOf.h"
#include "BoaGame.generated.h"

class AEvoArena;
class AEvoFighterVisual;
class AEvoFx;
class AEvoModelActor;
class UBoaTables;
class UCameraComponent;
class UPointLightComponent;

/**
 * The 17.3 vertical slice: The Unbroken or the Zenks Pirate against Ossric, the Bellwarden.
 * The fight itself is BoaRules. This class reads the controls and shows the result.
 * To customize it, make a Blueprint from it and set the looks, or react to On Combat Moment.
 */
UCLASS(Blueprintable)
class BELLOFASHEVOLUTION_API ABoaPawn : public APawn
{
	GENERATED_BODY()

public:
	ABoaPawn();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Row of DT_BoaClasses: Unbroken or Zenks */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	FName StartingClass = TEXT("Unbroken");
	/** Row of DT_BoaDifficulty: Easy, Normal or Hard */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	FName Difficulty = TEXT("Normal");
	/** Row of DT_BoaBuilds: Fresh, Blade, Mind or Both. V changes it at the lantern. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	FName Build = TEXT("Fresh");
	/** Row of DT_BoaTesters. Set it to watch that playtester play instead of you. P changes it while playing. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	FName Playtester;
	/** Your own Blueprint for the hero you start as, in place of the built-in model. It is moved and turned for you. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash|Looks")
	TSubclassOf<AActor> HeroLook;
	/** The same for each class by name, such as Zenks */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash|Looks")
	TMap<FName, TSubclassOf<AActor>> ClassLooks;
	/** Your own Blueprint for Ossric */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash|Looks")
	TSubclassOf<AActor> BossLook;
	/** Turn off to use the level you built. The fight stays a circle 8.4 m in radius around the world origin. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash|Looks")
	bool bBuildArena = true;

	/** Hit, HeavyHit, Parry, Block, GuardBreak, Hurt, Roll, Drink, Breath, Gale, Shot, Slam, Toll, PostureBreak, Riposte, Phase, Wake, Died, Respawn, Won */
	UFUNCTION(BlueprintImplementableEvent, Category = "Bell of Ash")
	void OnCombatMoment(FName Moment, FVector Location);

	/** For animation Blueprints: Idle, Block, Roll, Light, Heavy, Cast, Heal, Hurt, GuardBreak or Dead */
	UFUNCTION(BlueprintPure, Category = "Bell of Ash")
	FName GetHeroState() const;
	/** Idle, Strike, Rest, Reel, Broken, Shift, Toll or Dead */
	UFUNCTION(BlueprintPure, Category = "Bell of Ash")
	FName GetBossState() const;
	/** The strike in progress, as named in DT_BoaStrikes */
	UFUNCTION(BlueprintPure, Category = "Bell of Ash")
	FName GetBossStrike() const;
	UFUNCTION(BlueprintPure, Category = "Bell of Ash")
	float GetHeroStateTime() const;
	UFUNCTION(BlueprintPure, Category = "Bell of Ash")
	float GetBossStateTime() const;

	// Read by the HUD
	UPROPERTY()
	TObjectPtr<UBoaTables> Tables;
	Boa::FSim Sim;
	FString MessageText, BannerText, BannerSub;
	FLinearColor BannerColor = FLinearColor::White;
	float MessageAge = 99.f, BannerAge = 99.f;
	bool bReady = false, bShowHelp = true;
	Boa::FTester Tester;
	FString TesterTitle, TesterHabit;	// empty when a person is playing
	bool CanSwap() const { return Sim.NearLantern() && TesterTitle.IsEmpty(); }

private:
	struct FSpike { FVector At; float Yaw, Lean, Height, Width, Age, Life; FLinearColor Color; float Glow; bool bShattered; };
	struct FCrack { FVector At; float Yaw, Length, Age, Life; FLinearColor Color; float Glow; };
	struct FRise { FVector At; FVector Velocity; float Age, Life, Size; FLinearColor Color; float Glow; };
	struct FTrail { EvoScene::FV3 Base, Tip; float Age; };

	UPROPERTY()
	TObjectPtr<UCameraComponent> Camera;
	UPROPERTY()
	TObjectPtr<UPointLightComponent> MagicLight;
	UPROPERTY()
	TObjectPtr<AEvoArena> Arena;
	UPROPERTY()
	TObjectPtr<AEvoModelActor> BellRoom;
	UPROPERTY()
	TObjectPtr<AEvoFx> Fx;
	UPROPERTY()
	TObjectPtr<AEvoFighterVisual> Hero;
	UPROPERTY()
	TObjectPtr<AEvoFighterVisual> Ossric;
	UPROPERTY()
	TObjectPtr<AActor> HeroCustom;
	UPROPERTY()
	TObjectPtr<AActor> OssricCustom;

	TArray<FSpike> Spikes;
	TArray<FCrack> Cracks;
	TArray<FRise> Rises;
	TArray<FTrail> Trail;
	std::vector<EvoScene::FV3> Fires;
	FVector HeroAt = FVector::ZeroVector, BossAt = FVector::ZeroVector, HeroWas = FVector::ZeroVector, BossWas = FVector::ZeroVector;
	FVector CameraFocus = FVector::ZeroVector, CameraLook = FVector::ZeroVector;
	float Accumulator = 0.f, Clock = 0.f, Shake = 0.f, Kick = 0.f, Zoom = 0.f, Flash = 0.f, Dread = 0.f, Calm = 0.f, FieldOfView = 55.f;
	float Yaw = 0.f, Pitch = 0.36f, CameraDistance = 4.4f, HeroFlash = 0.f, BossFlash = 0.f, BossYaw = 0.f, BossPitch = 0.f, BossLean = 0.f, BossReach = 120.f, HeroYaw = 51.f, HeroPitch = -31.f, HeroLean = 0.f, BossDeadFor = 0.f;
	bool bBossFlashHeavy = false, bCameraPlaced = false, bAutoplay = false, bSwapped = false;
	FLinearColor Magic = FLinearColor::White;
	int32 AutoShots = 0;

	void ReadInput(float DeltaSeconds);
	void Autoplay();
	void SpawnHero();
	void SwapClass();
	void SwapBuild();
	void Restart(FName ClassRow, FName BuildRow);
	void SetPlaytester(FName Row);
	bool IsGale() const { return Sim.P.State == Boa::EPlayer::Cast && !Sim.P.bShot && Sim.C.Principle == Boa::EPrinciple::Wind; }
	void HandleEvents();
	void ShowHero(float DeltaSeconds);
	void ShowBoss(float DeltaSeconds);
	void Crumble(AEvoFighterVisual& Who, const FVector& At, float Health, float Struck, float Wide, float Tall, float Dt);
	void ShowTells();
	void ShowMagic(float DeltaSeconds);
	void ShowGround(float DeltaSeconds);
	void UpdateCamera(float DeltaSeconds);
	void Say(const TCHAR* TextRow);
	void Banner(const FString& Main, const FString& Sub, const FLinearColor& Color);
	void Eruption(const FVector& At, float Radius, int32 Count, float Height, const FLinearColor& Color, float Glow, bool bRing);
	void Linger(const FVector& At, float Radius, int32 Count, const FLinearColor& Color, float Glow);
	void Ring(const FVector& At, float Radius, float Thickness, const FLinearColor& Color, float Glow);
};

UCLASS()
class BELLOFASHEVOLUTION_API ABoaHUD : public AEvoHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;
};

/** Set this, or a Blueprint made from it, as a level's GameMode to play the slice. */
UCLASS(Blueprintable)
class BELLOFASHEVOLUTION_API ABoaGameMode : public AEvoGameMode
{
	GENERATED_BODY()

public:
	ABoaGameMode();
};
