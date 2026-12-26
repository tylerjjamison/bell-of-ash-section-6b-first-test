#pragma once

#include "CoreMinimal.h"
#include "BoaRules.h"
#include "BoaTesters.h"
#include "BoaTouch.h"
#include "EvoGameMode.h"
#include "EvoHUD.h"
#include "EvoMotion.h"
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
 * The 17.3 vertical slice: The Unbroken, the Zenks Pirate, the Religious Shrimp or the Curseborn against Ossric, the Bellwarden, or Vesna, the Lamplighter.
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

	/** Row of DT_BoaClasses: Unbroken, Zenks, Shrimp or Curseborn */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	FName StartingClass = TEXT("Unbroken");
	/** Row of DT_BoaBosses: Ossric or Vesna. N changes it at the lantern. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	FName StartingBoss = TEXT("Ossric");
	/** Row of DT_BoaDifficulty: Easy, Normal or Hard */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	FName Difficulty = TEXT("Normal");
	/** Row of DT_BoaBuilds: Fresh, Blade, Mind or Both. V changes it at the lantern. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	FName Build = TEXT("Fresh");
	/** Evolutions waiting at the lantern when a class starts, 0 to 3. The test gives all three. With 0 you earn them by beating bosses, as in 17.3. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash", meta = (ClampMin = "0", ClampMax = "3"))
	int32 StartingEvolutions = 3;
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
	/** The same for each boss by name, such as Vesna */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash|Looks")
	TMap<FName, TSubclassOf<AActor>> BossLooks;
	/** Start on the road from the first ember to the Jailer. Off starts with a single boss fight. M changes it where you rest */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash")
	bool bJourney = true;
	/** Turn off to use the level you built. The fight stays a circle 8.4 m in radius around the world origin. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bell of Ash|Looks")
	bool bBuildArena = true;

	/** Hit, HeavyHit, Parry, Block, GuardBreak, Hurt, Roll, Drink, Breath, Gale, Cinder, Sunshot, RedToll, Tidewell, Rime, OneCut, Fused, Slip, Evolved, Shot, Slam, Toll, PostureBreak, Riposte, Phase, Wake, Died, Respawn, Won. Vesna adds Baited, Burned, Flare, Lob, Bomb, Vanish, Appear, Dark and Relit */
	UFUNCTION(BlueprintImplementableEvent, Category = "Bell of Ash")
	void OnCombatMoment(FName Moment, FVector Location);

	/** For animation Blueprints: Idle, Block, Roll, Light, Heavy, Cast, Heal, Hurt, GuardBreak or Dead */
	UFUNCTION(BlueprintPure, Category = "Bell of Ash")
	FName GetHeroState() const;
	/** Idle, Strike, Rest, Reel, Broken, Shift, Toll, Dead, Bait, Hop, Throw, Blink, Relight, Await, Requiem, Choir, Bury or Flood */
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
	bool bEvolving = false;	// the evolution ring is open
	int32 EvoPick = 0;
	Boa::FTouchPad Touch;
	bool bTouch = false;	// a touch screen is in use, so its buttons are drawn
	float TouchWide = 1920.f, TouchMargin = 0.f;
	unsigned TouchButtons() const;	// the ones on the screen now, a Boa::Bit for each
	Boa::EPrinciple Picked() const { return static_cast<Boa::EPrinciple>(EvoPick); }
	bool CanSwap() const { return Sim.NearLantern() && TesterTitle.IsEmpty(); }
	// The journey: what is being said, and the menu where you rest
	struct FStoryPage { TArray<FString> Lines; FString First, Other; int32 FirstDoes = 0, OtherDoes = 0; };
	static constexpr int32 EndHim = 100;	// an answer the rules do not need to know about
	TArray<FStoryPage> StoryPages;
	int32 StoryPick = 0, RestPick = 0;
	bool bResting = false, bRoad = false;

private:
	struct FSpike { FVector At; float Yaw, Lean, Height, Width, Age, Life; FLinearColor Color; float Glow; bool bShattered; };
	struct FCrack { FVector At; float Yaw, Length, Age, Life; FLinearColor Color; float Glow; };
	struct FRise { FVector At; FVector Velocity; float Age, Life, Size; FLinearColor Color; float Glow; };
	struct FPulse { FVector At; float Radius, Age, Life; FLinearColor Color; float Glow; };
	struct FSlash { FVector At, Way; float Length, Age; };
	struct FTrail { EvoScene::FV3 Base, Tip; float Age; };
	struct FCut { FVector At, Way; float Length = 0.f, Rise = 0.f, Age = 0.f; FLinearColor Color; };	// one blow of a weapon art, left in the air
	struct FBody { int32 Foe = -1, Kind = 0; FVector At = FVector::ZeroVector; float Yaw = 40.f, Pitch = -40.f, Lean = 0.f, Flash = 0.f, Down = 0.f; bool bHeavy = false, bPlaced = false; EvoScene::FStance Stand; };	// how one enemy holds themself
	struct FArtPose { float Yaw = 51.f, Pitch = -31.f, Lean = 0.f, Rate = 40.f, Air = 0.f, Turn = 0.f, Lunge = 0.f, Twist = 0.f, Pull = 0.f, Crouch = 0.f, OffPitch = 0.f, OffRoll = 14.f, OffShare = 0.f; };

	UPROPERTY()
	TObjectPtr<UCameraComponent> Camera;
	UPROPERTY()
	TObjectPtr<UPointLightComponent> MagicLight;
	UPROPERTY()
	TObjectPtr<UPointLightComponent> LampLight;
	UPROPERTY()
	TObjectPtr<AEvoArena> Arena;
	UPROPERTY()
	TObjectPtr<AEvoModelActor> BellRoom;
	UPROPERTY()
	TObjectPtr<AEvoFx> Fx;
	UPROPERTY()
	TObjectPtr<AEvoFighterVisual> Hero;
	UPROPERTY()
	TObjectPtr<AEvoFighterVisual> Foe;
	UPROPERTY()
	TArray<TObjectPtr<AEvoFighterVisual>> Crowd;	// bodies for the enemies nearest to you
	UPROPERTY()
	TObjectPtr<AEvoModelActor> Land;	// the road from the first ember to the warden
	UPROPERTY()
	TArray<TObjectPtr<UPointLightComponent>> RoadLights;	// they follow you from torch to torch
	UPROPERTY()
	TObjectPtr<AActor> HeroCustom;
	UPROPERTY()
	TObjectPtr<AActor> FoeCustom;

	TArray<FSpike> Spikes;
	TArray<FCrack> Cracks;
	TArray<FRise> Rises;
	TArray<FTrail> Trail;
	TArray<FPulse> Pulses;
	TArray<FSlash> Slashes;
	std::vector<EvoScene::FV3> Fires;
	FVector HeroAt = FVector::ZeroVector, BossAt = FVector::ZeroVector, HeroWas = FVector::ZeroVector, BossWas = FVector::ZeroVector;
	FVector CameraFocus = FVector::ZeroVector, CameraLook = FVector::ZeroVector;
	float Accumulator = 0.f, Clock = 0.f, Shake = 0.f, Kick = 0.f, Zoom = 0.f, Flash = 0.f, Dread = 0.f, Calm = 0.f, Gloom = 0.f, FieldOfView = 55.f;
	float Yaw = 0.f, Pitch = 0.2f, CameraDistance = 4.4f, HeroFlash = 0.f, BossFlash = 0.f, BossYaw = 0.f, BossPitch = 0.f, BossLean = 0.f, BossReach = 120.f, BoneHeard = 0.f, FloodHeard = -9.f, FoundAt = -9.f, HeroYaw = 51.f, HeroPitch = -31.f, HeroLean = 0.f, StillFor = 0.f, BossDeadFor = 0.f, Aspect = 1.7778f;
	bool bBossFlashHeavy = false, bCameraPlaced = false, bAutoplay = false, bSwapped = false, bFingers = false, bFingerWasDown = false;
	FLinearColor Magic = FLinearColor::White;
	EvoScene::FStance Stand;	// how the fighter holds themself now, eased toward what they are doing
	TArray<FBody> Bodies;
	FBody Warden;	// how the Jailer holds himself
	TArray<FCut> Cuts;
	std::vector<EvoScene::FV3> Torches;	// along the road
	EvoScene::FPose LandPose;	// the iron gate and the great bell
	float BellFor = 99.f, GateFor = 0.f, AreaAge = 99.f;
	FString AreaTitle;
	float LowerArms = 0.f, HookFor = 0.f;	// Fourswarm's second pair, and how long a hook stays drawn
	bool bAnswered = false, bSwung = false;	// a recording speaks for this event; this swing has been heard
	float SwungAt = 0.f;
	int32 AutoShots = 0;
	float StoryAge = 0.f, RestAge = 0.f, TaleWait = 0.f;
	int32 DeedsSeen = 0;
	FVector RoadFrom = FVector::ZeroVector;
	bool bSaveSoon = false, bEndSeen = false, bRebuild = false, bAutoRoad = false;

	void ReadInput(float DeltaSeconds);
	void ReadTouch(const APlayerController& PC);
	void Autoplay();
	void SpawnHero();
	void SwapClass();
	void SwapBuild();
	void SwapBoss();
	void SpawnBoss();
	void SpawnArena();
	void OpenEvolution();
	void EvolutionInput();
	void TakeEvolution(bool bVow);
	void RefreshMagic();
	void ClearEffects();
	void ShedAsh(const FVector& At, const FVector& Way, int32 Count, float Speed);
	void DodgeTrail(float K, float Was, float Dt);
	void Pulse(const FVector& At, float Radius, const FLinearColor& Color, float Glow, float Life = 0.45f);
	void Restart(FName ClassRow, FName BuildRow, FName BossRow);
	void SetOut();
	void SpawnRoad();
	void ShowRoadLights(float DeltaSeconds);
	void SwapRoad();
	void SaveJourney();
	bool LoadJourney();
	void AddPage(const FString& Lines, const TCHAR* First, int32 FirstDoes, const TCHAR* Other = TEXT(""), int32 OtherDoes = 0);
	void UseHere();
	bool StoryInput();
	bool RestInput();
	void WatchTales(float DeltaSeconds);
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	void SetPlaytester(FName Row);
	bool IsGale() const { return Sim.Casting(Boa::EPrinciple::Wind) && (Sim.P.T < Sim.C.T.GaleDash || Sim.Parts(Sim.P.Art).size() == 1); }
	void ShowSpell(const Boa::FSign& Sign, const FVector& Where, const FVector& Way);
	FVector FoeAt(int32 Foe) const;
	FVector LockedAt() const;
	float LockedTall() const;
	int32 BodyNear(const FVector& Where, float Most) const;
	bool Clear(const FVector& At) const;
	void ShowFigure(FBody& U, AEvoFighterVisual& V, const Boa::FBoss& B, const Boa::FStrike* S, float Wind, const FVector& Where, const FName& Model, float DeltaSeconds);
	void ShowFoes(float DeltaSeconds);
	static EvoScene::FGait FoeGait(int32 Kind);
	void ShowWorld(float DeltaSeconds);
	void ShowTell(const Boa::FBoss& B, const Boa::FStrike& S, float Wind, const FVector& Where);
	static const char* FoeModel(int32 Kind) { static const char* const Names[] = { "Digger", "Crawler", "Watch", "Lantern", "Captain", "Rival", "Elder", "Oru" }; return Names[Kind]; }
	bool IsArt() const;
	bool ArtCuts() const;	// while the blade leaves a trail
	FArtPose ArtPose() const;
	void ShowBeat(const FVector& Where, const FVector& Way, bool bBig);
	bool Cue(const std::string& Key, float Volume, const FVector& At);	// a recording from DT_BoaSounds; false when there is none
	void Noise(EEvoSound Kind, float Volume, float Tone);	// a sound made in code, unless a recording answered already
	bool HearEvent(const Boa::FEvent& E, const FVector& Where);
	void HearSwing(bool bHeavyBlow);
	void HearStep(const AEvoFighterVisual& Who, const FVector& At, const std::string& Class, float Weight);
	void HearAll();
	void PlayFile(const std::string& File, float Volume, float Pitch, float Range, const FVector& At);
	void PlaySong(int32 Layer, const std::string& File, float Volume, const std::string& Next);
	void ShowSigns(float DeltaSeconds);
	void ShowSoul();
	void HandleEvents();
	void StandUp(float DeltaSeconds);
	void ShowHero(float DeltaSeconds);
	void ShowBoss(float DeltaSeconds);
	void Crumble(AEvoFighterVisual& Who, const FVector& At, float Health, float Struck, float Wide, float Tall, float Dt);
	void ShowTells();
	void ShowLamp(float DeltaSeconds);
	void ShowFire();
	void ShowGrave();
	void ShowFlood();
	void ShowFlask();
	void ShowBell();
	void Contact(Boa::ESurface What, float Volume, bool bBig);
	void Chip(const FVector& At, const FVector& Way, bool bBig);
	void ShowFeast();
	void Tell(const TCHAR* TextRow, int32 Food);
	FLinearColor FoodColor(int32 Food) const;
	friend class ABoaHUD;	// the HUD shows what he has eaten
	FString FoodTitle(int32 Food) const;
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
private:
	void DrawEvolution(const ABoaPawn& Pawn, float Wide);
	void DrawTouch(const ABoaPawn& Pawn);
	void DrawRoad(const ABoaPawn& Pawn, float Wide);
	int32 TextWrapped(const FString& Line, float X, float Y, float Most, float Size, const FLinearColor& Color);
	void Disc(float X, float Y, float R, const FLinearColor& Color);
};

/** Set this, or a Blueprint made from it, as a level's GameMode to play the slice. */
UCLASS(Blueprintable)
class BELLOFASHEVOLUTION_API ABoaGameMode : public AEvoGameMode
{
	GENERATED_BODY()

public:
	ABoaGameMode();
};
