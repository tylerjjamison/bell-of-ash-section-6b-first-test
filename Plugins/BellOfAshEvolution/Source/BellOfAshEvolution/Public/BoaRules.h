#pragma once
// Bell of Ash 17.3, ported from the browser build: twenty fighters against Ossric, the Bellwarden, Vesna, the Lamplighter, Corvane, the Ossuary Saint, or the Glutted Oracle,
// with all eight powers and their evolutions. Dodging is kinder than in 17.3: see RingOnce to SlipFocus in DT_BoaTuning.
// Plain C++ with no Unreal types, so Tests/boa_parity can run it beside the original JavaScript.
// Units are the browser build's: pixels (1 is 2 cm), seconds and radians. Every number comes from a DT_Boa table.
// The step is fixed at 1/60 s because the original's knockback fades once per frame.
#include <algorithm>
#include <string>
#include <utility>
#include <vector>

#define BOA_TUNING(X) \
		X(LuckChance) X(LuckMost) X(LuckDamage) X(LuckEssence) X(FaithFlask) X(FaithParry) X(FaithArt) X(StillnessParry) X(StillnessParryMost) X(StillnessPosture) X(ArtStamina) X(ArtPerStrength) X(JailerReads) X(JailerBrace) X(WardenEssence) X(FoeHealth) X(FoeDamage) X(FoeTokens) X(FoeLeash) \
	X(HealthBase) X(HealthPerVigor) X(StaminaBase) X(StaminaPerEndurance) X(LightBase) X(LightPerStrength) \
	X(HeavyBase) X(HeavyPerStrength) X(ArtPerIntelligence) X(FocusPerIntelligence) X(BreathPerIntelligence) X(BreathPower) X(BodyRadius) X(WalkSpeed) X(SprintScale) X(SprintStamina) \
	X(SprintDelay) X(TurnRate) X(SwingTurnRate) X(RollCost) X(RollTime) X(RollFast) X(RollSlow) X(RollFastTime) \
	X(RollSafeFrom) X(RollSafeTo) X(StaminaDelay) X(StaminaRegen) X(StaminaRegenBusy) X(BufferTime) X(RollCancel) \
	X(ChainCancel) X(RecoilSpeed) X(RecoilLight) X(RecoilHeavy) X(GuardSpeed) X(GuardTurnRate) X(GuardMinimum) \
	X(GuardStamina) X(GuardDelay) X(GuardChip) X(GuardBreakShare) X(GuardBreakPush) X(GuardBreakTime) X(GuardPush) \
	X(GuardPushTime) X(FrontAngle) X(MashTime) X(ParryStillness) X(ParryPosture) X(ParryStop) X(RiposteTime) \
	X(HurtPush) X(HurtTime) X(HurtStop) X(HealTime) X(HealAt) X(HealFlat) X(HealShare) X(HealSpeed) \
	X(DeadTime) X(FocusMax) X(FocusStart) X(FocusLight) X(FocusHeavy) X(CastAt) X(CastTime) X(BreathCost) \
	X(BreathTime) X(BreathSlow) X(GaleCost) X(GaleTime) \
	X(GaleDash) X(GaleSafe) X(GaleSpeed) X(GaleReach) X(GaleDamage) X(GalePosture) X(WindWalk) X(WindRoll) X(ShotCost) X(ShotAt) X(ShotTime) X(ShotDamage) X(ShotSpeed) X(ShotLife) \
	X(ShotPosture) X(ShotReach) X(StopLight) X(StopHeavy) X(BossHealth) X(BossRadius) X(BossSpeed) X(BossSpeed2) \
	X(BossSpeed3) X(BossTempo2) X(BossTempo3) X(BossTurnRate) X(BossFirstWait) X(BossNear) X(BossElbowReach) \
	X(BossStep) X(BossWaitBase) X(BossWaitExtra) X(BossStringRest) X(BossDelayChance) X(BossDelayPerRoll) \
	X(BossDelayMost) X(BossPunish) X(BossPunishEvery) X(PostureDecay) X(PostureLight) X(PostureHeavy) X(PostureHush) \
	X(PostureRestScale) X(BrokenTime) X(BrokenRiposte) X(BrokenDamage) X(ReelTime) X(Phase2At) X(Phase3At) \
	X(Phase2Floor) X(Phase3Floor) X(WaveDamage) X(WaveSpeed) X(WaveWidth) X(WaveQuiet) X(EchoDamage) X(EchoWait) \
	X(EchoSpeed) X(EchoReach) X(TollRest) X(Toll1A) X(Toll2A) X(Toll2B) X(Toll2C) X(Toll3A) X(Toll3B) X(Toll3C) \
	X(Toll3D) X(CameraDistance) X(CameraPadSpeed) X(StartX) X(WakeX) \
	X(CinderCost) X(CinderCount) X(CinderFirst) X(CinderGap) X(CinderRadius) X(CinderLife) X(CinderDamage) X(CinderStagger) \
	X(SunCost) X(SunDamage) X(SunPosture) X(SunSpeed) X(SunLife) X(RageCost) X(RageFloor) X(RageReach) \
	X(RageDamage) X(RageNearDeath) X(RagePosture) X(TideCost) X(TideRadius) X(TideLife) X(TideHeal) X(TideDrag) \
	X(RimeCost) X(RimeReach) X(RimeDamage) X(RimePosture) X(RimeChill) X(RimeChillMost) X(ChillSlow) X(CutCost) \
	X(CutAt) X(CutTime) X(CutReach) X(CutWidth) X(CutDamage) X(CutPosture) X(CutStep) X(BreathMost) \
	X(FireBurn) X(FireBurnTime) X(HeatHarder) X(AngerHarder) X(WaterFlask) X(ColdPosture) X(EssenceFocus) X(PowerGap1) \
	X(PowerGap2) X(PowerGap3) X(PowerGap4) X(PowerGift) X(PowerDeepen) X(FusedPower) X(PurePower) X(FusedCost) \
	X(PureCost) X(FusedCostMost) X(RingOnce) X(SlipTime) X(SlipDamage) X(SlipPosture) X(SlipFocus) X(SlipStamina) \
	X(Brain) X(Offbeat2) X(Offbeat3) X(OffbeatPerRoll) X(OffbeatMost) X(RushSpeed) X(RushCut) X(RushEvery) X(HabitFade) \
	X(VesnaCircle) X(VesnaClose) X(VesnaBaitTime) X(VesnaBaitBack) X(VesnaBaitRest) X(VesnaBaitPush) X(VesnaBaitStop) X(VesnaHopSpeed) X(VesnaHopTime) \
	X(VesnaThrowAt) X(VesnaThrowTime) X(VesnaBombTime) X(VesnaBombStagger) X(VesnaBombSpread) X(VesnaBombLead) X(VesnaBombDamage) \
	X(VesnaBombRadius) X(VesnaBombLife) X(VesnaFireDamage) X(VesnaFireEvery) X(VesnaWhirlRadius) X(VesnaWhirlSpread) X(VesnaWhirlLife) \
	X(VesnaFlareRadius) X(VesnaFlareSpread2) X(VesnaFlareSpread3) X(VesnaFlareLife) X(VesnaBlinkOut) X(VesnaBlinkIn) X(VesnaBlinkBehind) \
	X(VesnaDarkAfter) X(VesnaRelightAfter) X(VesnaRelightAt) X(VesnaRelightTime) X(VesnaGuardHabit) \
	X(CorvaneCircle) X(CorvaneClose) X(CorvaneBoneDamage) X(CorvaneBoneRadius) X(CorvaneBoneWarn) X(CorvaneBoneFirst) \
	X(CorvaneBoneGap) X(CorvaneBoneCount) X(CorvaneBoneStagger) X(CorvaneBoneSpread) X(CorvaneRingRadius) X(CorvaneRingWarn) \
	X(CorvaneRingEvery) X(CorvaneRing1) X(CorvaneRing2) X(CorvaneRingMid) X(CorvaneRingFar) X(CorvaneRequiemAt) \
	X(CorvaneRequiemTime) X(CorvaneRequiemRest) X(CorvaneShiftAt) X(CorvaneShiftTime) X(CorvaneScytheDamage) X(CorvaneScytheReach) \
	X(CorvaneScytheOut) X(CorvaneScytheTime) X(CorvaneScytheRadius) X(CorvaneScytheCurve) X(CorvaneCatchRest) X(CorvaneDrain) \
	X(CorvaneChoirAt) X(CorvaneChoirTime) X(CorvaneChoirRest) X(CorvaneChoirCount2) X(CorvaneChoirCount3) X(CorvaneGraveWait) \
	X(CorvaneGraveSpeed) X(CorvaneGraveTurn) X(CorvaneGraveLife) X(CorvaneGraveDamage) X(CorvaneGraveFocus) X(CorvaneSink) \
	X(CorvaneBuryEvery) X(CorvaneBuryAim) X(CorvaneBuryRise) X(CorvaneBuryCount) X(CorvaneBuryDamage) X(CorvaneBuryRadius) \
	X(CorvaneBuryRest) \
	X(SpellRegen) X(SpellFloor) X(MercyMost) X(QuickDodge) X(DodgeWays) X(DodgeCancel) X(DodgeWindUp) X(DodgeHurt) \
	X(FloodOpen) X(FloodFrom) X(FloodFull) X(FloodTime) X(FloodReach) X(FloodMouth) X(FloodCrawl) X(FloodDamage) X(FloodEvery) \
	X(FloodHeart) X(FloodHeartEvery) X(FloodRest) \
	X(FlaskFind) X(FlaskFindMost) X(FlaskStronger) X(FlaskBrews) \
	X(GorgeShare) X(GorgeMost) X(BlinkDamage) X(BlinkRadius) X(BlinkLife) X(BonesDamage) X(BonesCount) X(BonesScythe) \
	X(CounterTime) X(CounterMore) X(CounterFirst) X(UndyingShare) X(UndyingSafe) X(BorrowedBack) X(BorrowedLeast) X(BorrowedSafe) X(OruTold) X(WorldHealth) X(WorldDamage) X(OruPrice) X(TalePaid) X(ChargeTime) X(ChargeMore) X(ChargePosture) \
	X(GlassGiven) X(GlassTaken) X(BloodShare) X(EchoAfter) X(EchoShare) X(PackEach) X(PackMost) X(PackTime) \
	X(RallyShare) X(RallyTime) X(RallyEach) X(PerfectAt) X(PerfectTime) X(PerfectSlow) \
	X(OracleClose) X(OracleInhaleAt) X(OracleInhaleTime) X(OraclePull) X(OraclePullStop) X(OracleHungry1) \
	X(OracleHungry2) X(OracleBelly) X(OracleBellyArc) X(OracleSpitPosture) X(OracleFullFor) X(OracleResist) \
	X(OracleChokeAfter) X(OracleFizz) X(OracleFizzAt) X(OracleFizzTime) X(OracleFizzCost) X(OracleShiftAt) \
	X(OracleShiftTime) X(OracleFireCount) X(OracleFireFirst) X(OracleFireGap) X(OracleFireSpread) X(OracleFireRadius) \
	X(OracleFireLife) X(OracleFireWarn) X(OracleSunCount) X(OracleSunSpread) X(OracleSunSpeed) X(OracleSunLife) \
	X(OracleSunDamage) X(OracleRageDamage) X(OracleRageGap) X(OracleDrink) X(OracleTideDamage) X(OracleTideSpeed) \
	X(OracleTideReach) X(OracleRime1) X(OracleRime2) X(OracleRime3) X(OracleRimeGap) X(OracleHold) \
	X(OracleHoldSlow)

namespace Boa
{
	constexpr double Step = 1.0 / 60.0;

	struct FTuning
	{
#define X(Name) double Name = 0;
		BOA_TUNING(X)
#undef X
		bool Set(const std::string& Key, double Value);
		static std::vector<std::string> Names();
	};
	struct FMove { double WindUp = 0, Active = 0, Recover = 0, Stamina = 0, Reach = 0, Arc = 0, Lunge = 0, Damage = 1; bool bBig = false, bHop = false; };
	// A weapon's character. Behind multiplies blows to the back.
	struct FWeapon { double Damage = 1, Posture = 1, Riposte = 2.6, Behind = 1;
		double Metal = 1, Tone = 1; double Strength = 1, Intelligence = 0, Faith = 0, Luck = 0; };	// how much it rings against something hard, and how high
	// How much a point of a stat adds to a weapon, from its letter in DT_BoaWeapons
	inline double Grade(char Letter) { switch (Letter) { case 'S': return 1.4; case 'A': return 1.2; case 'B': return 1; case 'C': return .8; case 'D': return .55; case 'E': return .3; default: return 0; } }
	// What a wall, a floor or a boss is made of. It decides how a blow sounds, and nothing else.
	enum class ESurface { Stone, Wet, Bone, Bronze, Cloth };
	bool FindSurface(const std::string& Name, ESurface& Out);
	// The eight powers, in their order around the ring. Each one is a spell and an always-on gift.
	enum class EPrinciple { Fire, Heat, Anger, Wind, Water, Cold, Stillness, Essentialism };
	constexpr int Powers = 8;
	const char* PowerName(EPrinciple Power);
	bool FindPower(const std::string& Name, EPrinciple& Out);
	std::vector<EPrinciple> FindPowers(const std::string& Names);	// with spaces between
	bool SetAll(struct FTuning& T, const std::string& Pairs);	// one boss's own numbers, such as "BossHealth=640 BossRadius=17"
	// What a memory taken after a fight changes, such as "LightBase*1.14 HealthBase+20 Vigor+1"
	bool Remember(struct FConfig& C, const std::string& Changes);
	int RingGap(EPrinciple A, EPrinciple B);	// 0 to 4 steps
	// One evolution. The first one picks a second power, the next two deepen one of the pair.
	struct FEvolution { EPrinciple Power; bool bVow = false, bGift = false; };
	enum class EArt { Own, Second, Fused, Free, Sign };	// Free is any spell of the eight powers, Sign one that a single fighter knows
	struct FSpell { EArt Art = EArt::Own; EPrinciple Which = EPrinciple::Stillness; int Sign = 0; };
	// A spell only one fighter knows, a row of DT_BoaSpells. Line and Rain burn the ground, ahead or under the boss. Ward turns blows aside,
	// Fury makes the weapon hit harder, and Hook drags you to the boss.
	enum class EKind { Line, Bolt, Burst, Rain, Dash, Pool, Cut, Ward, Fury, Hook, Leap, Spin, Flurry, Stance, Behind };
	struct FSign { std::string Name; EKind Kind = EKind::Burst; EPrinciple Power = EPrinciple::Fire;
		double Cost = 0, Blood = 0, CastAt = .2, CastTime = .5, Reach = 0, Width = 0, Speed = 0, Time = 0, Count = 1, Damage = 0, Posture = 0, Heal = 0, Chill = 0, Burn = 0, Turn = 0; };
	bool FindKind(const std::string& Name, EKind& Out);
	// What a fighter's body does that nobody else's can
	enum class ETrait { None, Gorge, Blink, Bones, Counter, Undying, Charge, Glass, Blood, Echo, Pack, Borrowed };
	bool FindTrait(const std::string& Name, ETrait& Out);	// empty is None
	enum class EShape { Arc, Circle, Leap, Dash, Cast };
	enum class ESpell { None, Bones, Scythe, Course };	// what a Cast sets off
	struct FStrike
	{
		std::string Name, Pose;
		EShape Shape = EShape::Arc;
		double WindUp = 0, Active = 0, Reach = 0, Arc = 0, Damage = 0, Lunge = 0, Side = 1, Delay = 0, Recover = 0, Gap = 0;
		double Offset = 0, Radius = 0, Length = 0, Width = 0, TurnRate = 5, AimLock = 0;
		int BellPhase = 0;	// rings the bell afterward from this phase on. 0 is never
		bool bParryable = false;
		double Chase = 0;	// how fast the boss closes in while raising it. 0 is BossStep
		int FirePhase = 0;	// leaves a ring of fire behind from this phase on. 0 is never
		bool bBlinks = false;	// vanishes again straight after
		ESpell Casts = ESpell::None;
		bool bDrains = false;	// a hit heals the boss a little
	};
	enum class EFoe { Ossric, Vesna, Corvane, Jailer, Oracle };
	// How an ordinary enemy behaves. Walks comes straight at you, Lies plays dead, Shield must be got around, Lantern keeps back and wakes the rest
	enum class EManner { Walks, Lies, Shield, Lantern, Waits };	// Waits: stands there until spoken to, or struck
	bool FindManner(const std::string& Name, EManner& Out);
	// What the Oracle can eat: a power by its number, or one of these
	constexpr int NoFood = -1, LightFood = Powers, HeavyFood = Powers + 1, Foods = Powers + 2;
	const char* FoodName(int Food);
	enum class EBoss { Idle, String, Rest, Reel, Broken, Shift, Toll, Dead, Bait, Hop, Throw, Blink, Relight, Await, Requiem, Choir, Bury, Flood, Inhale, Fizz, Serve };
	struct FCombo { std::string Memory; std::vector<int> Strikes; double Near = 0, Far = 0, Behind = 0; int MinPhase = 1, MaxPhase = 3; bool bPunishHeal = false;
		double Rush = 1, Drinks = 1, Close = 1, MidRange = 1, Distant = 1, Blocks = 1;	// how much more the boss likes it against each habit
		EBoss Does = EBoss::String; };	// anything else has no strikes, such as Toll
	bool FindDeed(const std::string& Memory, EBoss& Out);	// what a row of DT_BoaStrings without strikes does
	bool FindSpell(const std::string& Name, ESpell& Out);	// empty is None
	bool FindFoe(const std::string& Name, EFoe& Out);		// by its row in DT_BoaBosses
	struct FFoeKind { std::string Name, Model; double Health = 60, Radius = 11, Speed = 70, TurnRate = 4, Sees = 260, Near = 70, Poise = 1, Wait = 1; int Essence = 10; double Rises = 0; EManner Manner = EManner::Walks; ESurface Body = ESurface::Cloth; std::vector<FCombo> Strings; };	// a row of DT_BoaFoes
	// ---------- The world, from DT_BoaMap ----------
	struct FArea { std::string Name; double X0 = 0, Y0 = 0, X1 = 0, Y1 = 0; std::string Look; };	// Look: Earth, Yard, Street, Square, Bridge, Parapet, or Hall where the warden's own hall runs on
	struct FSpot { std::string Name; double X = 0, Y = 0, R = 0; };
	struct FSpawn { int Kind = 0; double X = 0, Y = 0, Face = 0; bool bBell = false; };	// bBell: only once the bell has rung
	// A way out of this place and into another. You arrive beside the door that leads back
	struct FDoor { std::string Name; double X = 0, Y = 0, Face = 0; int To = 0, Needs = 0; };	// Face is the way you look as you come in through it
	struct FMap
	{
		int Zone = 0;					// which place this is: 0 the keep, 1 the Crossing, and then the regions
		std::vector<FDoor> Doors;
		std::vector<FArea> Areas;		// where you can walk. They overlap where one leads into the next
		std::vector<FSpot> Blocks, Embers, Notes, Souls, Flasks, Tales, Lamps;	// Tales: three contracts, then the buried box
		std::vector<FSpawn> Spawns;
		FSpot Bell; double GateX = 0;	// the iron gate stands across the shortcut here until the bell rings
		double EndX = 2500;				// the silver gate
		bool bOn = false;
	};
	// What is remembered from one death to the next
	struct FJourney { int Ember = 0, Essence = 0, Up[7] = {}; bool bBell = false, bWon = false, bEnd = false; int Deeds = 0; int Zone = 0;	// Ember and Zone: the bell you rested at last
		 int Level() const { int N = 1; for (int U : Up) N += U; return N; } int Cost() const { return 60 * Level(); } };
	enum class EUse { None, Ember, Bell, Note, Tale, Lamp };
	// The people of the road, and what has passed between you. One bit each, in FJourney::Deeds
	enum EDeed { D_Met = 1, D_Paper1 = 2, D_Paper2 = 4, D_Paper3 = 8, D_Papers = 14, D_OruDone = 16, D_OruSpared = 32, D_RivalDone = 64, D_ElderDone = 128,
		D_Open = 256,				// the Jailer has fallen, or has thrown you out: the world past the keep is yours
		D_Vesna = 512, D_Corvane = 1024, D_Glutton = 2048, D_Ossric = 4096, D_Wardens = 3584,	// who has been beaten, besides the Jailer
		D_Lamp1 = 8192, D_Lamp2 = 16384, D_Lamp3 = 32768, D_Lamps = 57344 };	// one lamp for each person inside
	// What there is to be told, and what can be answered
	enum class ETale { None, Oru, Paper1, Paper2, Paper3, Box, Elder, Betrayal };
	enum class EAnswer { Met = 1, FightElder, LeaveElder, OpenBox, FightOru, PayOru, SpareOru };
	struct FDifficulty { double DamageTaken = 1, EnemyHealth = 1, ParryWindow = 0, BossRest = 1; int Flasks = 0; double Mercy = 0;
		double Tricks = 1, Warn = 1; };	// how often a boss holds a blow back, and how much longer it takes to raise one
	// Four dodges for each fighter, by where you go compared with where you look
	enum class EWay { Ahead, Left, Right, Back };
	struct FDodge { double Time = .5, Fast = 400, Slow = 110, FastTime = .34, SafeTo = .36, Cost = 1; };
	struct FConfig
	{
		FTuning T;
		FMove Light[3], Heavy;
		FDodge Dodges[4];
		FWeapon Weapon;
		EPrinciple Principle = EPrinciple::Stillness;
		std::vector<FStrike> Strikes;
		std::vector<FCombo> Strings;
		FDifficulty Level;
		double Vigor = 10, Endurance = 10, Strength = 10, Intelligence = 10;
		double Luck = 10, Faith = 10, Still = 10;	// these only help, so nothing changes until they are raised
		std::vector<FEvolution> Path;
		bool bBook = false;						// knows spells from the start
		bool bTide = false;						// of the people who speak without a voice
		std::vector<EPrinciple> Spells;			// which ones, their own first. No two fighters share a spell. Empty is all eight
		std::vector<FSign> Signs;				// the spells only this fighter knows
		int WeaponArt = -1;						// which of them is the weapon's own art. It is not in the book
		std::vector<FFoeKind> Foes;
		FMap Map;
		ETrait Trait = ETrait::None;
		EFoe Foe = EFoe::Ossric;
		ESurface Walls = ESurface::Stone, Floor = ESurface::Stone, Body = ESurface::Bronze;
		EPrinciple Gift = EPrinciple::Anger;	// the power this boss held
		int FindStrike(const std::string& Name) const;
	};

	enum class EPlayer { Idle, Block, Roll, Light, Heavy, Cast, Heal, Hurt, GuardBreak, Dead };
	enum class EAct { None, Roll, Light, Heavy, Magic, Magic2, Shot, Flask, Art };
	enum class EEvent { Swing, Land, Hit, Parry, Block, GuardBreak, Hurt, Roll, Drink, Heal, Cast, Breath, Shot, ShotGone, BossSwing, Slam, Toll, PostureBreak, Riposte, Hush, Phase, Wake, Died, Respawn, Won, NoFocus, NoFlask, Gale, Backstab,
		Cinder, Sun, Rage, Tide, Rime, Cut, Fused, NoLife, OneArt, Slip, Evolved,
		Baited, Burned, Flare, Lob, Bomb, Vanish, Appear, Dark, Relit,
		Plant, Bone, Hurl, Catch, Requiem, Choir, GraveOut, Sink, Emerge, Drained,
		Flood, CrawlIn, CrawlOut, Heart, Wall, BossWall, FlaskFound,
		Sign, Ward, Undying, Echo, Charge, Found, Gorged, Perfect, Rally, Essence,
		NoArt, ArtBeat, Stance, Braced, Deflected, Shielded, FoeWake, FoeDown, Alarm, Bell, Lit, Level, End,
		Inhale, Ate, Serve, Course, SpitUp, Misfire, Choke, Rewound };
	struct FEvent { EEvent Kind; double X = 0, Y = 0, Angle = 0; bool bBig = false; };

	struct FPlayer
	{
		double X = 0, Y = 0, Face = 0, VX = 0, VY = 0, KX = 0, KY = 0, HP = 0, HPShown = 0, Stamina = 0, StaminaWait = 0, Focus = 0;
		double T = 0, RollDir = 0, GuardPush = 0, Recoil = 0, Riposte = 0, Breath = 0, Slip = 0, Spent = 0, Share = 1, Slowed = 0;
		int Flasks = 0, Chain = 0, Dodged = 0;
		EWay Way = EWay::Ahead;
		EPlayer State = EPlayer::Idle;
		EArt Art = EArt::Own;
		bool bSafe = false, bHitBoss = false, bHealed = false, bCastDone = false, bShot = false, bMoving = false, bSprint = false, bLanded = false, bRefunded = false, bClinked = false;
		int Sign = 0, Wards = 0, Pack = 0, Beat = 0; unsigned Act = 0;	// Beat counts a weapon art's blows, Act every blow there is
		double Ward = 0, Fury = 0, FuryMore = 0, FuryHeal = 0, Gorge = 0, Counter = 0, Charge = 0, Echo = 0, EchoDamage = 0, PackT = 0, Safe = 0, Rally = 0, RallyT = 0, Perfect = 0;	// see ETrait and EKind
		bool bRefused = false, bPulling = false;	// refused death already since the last rest
		double Inside = 0, InX = 0, InY = 0, Knock = 9;	// seconds since you crawled inside Ossric, where from, and since you last struck his heart. 0 is outside
	};
	// Where the last few seconds went, for the one fighter who can have them back
	struct FPast { static constexpr int Most = 60; double X[Most] = {}, Y[Most] = {}, HP[Most] = {}; int Next = 0, Count = 0; double Wait = 0; };
	struct FBoss
	{
		double X = 0, Y = 0, Face = 0, HP = 0, MaxHP = 0, HPShown = 0, T = 0, Wait = 0, Posture = 0, Held = 0, Rest = 0;
		double TX = 0, TY = 0, SX = 0, SY = 0, PunishAfter = 0, RushAfter = 0, FightTime = 0, Chill = 0, Burn = 0, BurnDamage = 0;
		int Phase = 1, Index = 0, Did = 0, HitsTaken = 0, Parries = 0, FlasksUsed = 0;
		EBoss State = EBoss::Idle;
		std::vector<int> String;
		std::vector<std::string> Last;
		bool bActive = false, bAlive = true, bHit = false, bSwung = false, bEnded = false, bPending = false, bSawHeal = false;
		double Alpha = 1, Dark = 0, Dir = 1;	// Vesna: how solid, how dark the room is, and which way around you
		int Used = 0, Blinks = 0;				// strings since the light last changed, and blinks still to come
		int Kind = -1, Was = -1, Same = 0;		// below 0 is the warden. Was and Same: the last blow you used on him, and how often in a row
		unsigned HitBy = 0;						// the blow that hit them last, so that one swing hits each of them once
		double Radius = 0, HomeX = 0, HomeY = 0, HomeFace = 0, Braced = 0, Called = 0;
		int BracedTo = -1, Spawn = 0; bool bRose = false;
		bool bUnder = false;					// Corvane: beneath the floor, where nothing can touch him
		int Eaten = NoFood, Serving = NoFood, Smelled = NoFood;	// the Oracle: what he holds, what he is serving, and the last thing you used
		int Belly = 0, Served = 0, Moves = 0;	// blows to his belly, stolen moves in a row, moves since his last meal
		unsigned Menu = 0;						// everything you have used on him, a bit for each food
		double FullUntil = 0;
	};
	struct FBolt { double X, Y, VX, VY, Life; };	// your sunshot, thrown back at you
	struct FWave { double X, Y, R, Damage, Speed, Wait, Most; bool bHit; };
	struct FShot { double X, Y, VX, VY, Life; bool bHit; bool bSun = false; double Damage = 0; int Sign = -1; double Turn = 0; };
	struct FCinder { double X, Y, R, Life, T, Damage; int Sign = -1; bool bHit = false; };	// Sign -2 is what a trait leaves
	struct FWell { double X, Y, R, Life, Heal; double Damage = 0; int Sign = -1; };
	struct FBomb { double SX, SY, TX, TY, T, Time; };	// a lamp in the air
	struct FFire { double X, Y, R, Life, Tick; };
	struct FBone { double X, Y, T, Warn, R; int Group; bool bUp, bSpent; };	// T is below 0 until it shows. A group hits you once
	struct FGrave { double X, Y, VX, VY, T; };	// a light that drifts after you. Cut it down
	struct FScythe { bool bOut = false; double X = 0, Y = 0, Way = 0, T = 0, Side = 1, FarX = 0, FarY = 0; int Leg = 0; };

	// What the boss has noticed about you, from v18
	struct FHabits { double Rolls = 0, Drinks = 0, Rush = 0, Blocks = 0, LastDistance = -1; EPlayer Was = EPlayer::Idle; bool bClose = false, bMid = false, bFar = false; };

	class FSim
	{
	public:
		FConfig C;
		FPlayer P;
		FPast Past;
		FBoss B;
		std::vector<FWave> Waves;
		// ---------- The world ----------
		std::vector<FBoss> Foes;		// ordinary enemies, each a small boss with its own strikes
		FJourney J;
		int LockOn = -1;				// which of them you are locked on to. Below 0 is the warden
		const FBoss& Locked() const { return LockOn >= 0 && size_t(LockOn) < Foes.size() ? Foes[size_t(LockOn)] : B; }
		ETale TaleNow() const;			// who or what of the story is in reach
		bool Answer(EAnswer To);		// what you said to it
		bool Met(const char* Name) const { for (const FBoss& F : Foes) if (F.Kind >= 0 && F.bAlive && C.Foes[size_t(F.Kind)].Name == Name) return true; return false; }
		const FFoeKind& KindOf(const FBoss& F) const { return C.Foes[size_t(F.Kind)]; }
		double StrikeWindUp(const FBoss& F) const { return C.Level.Warn * C.Strikes[F.String[F.Index]].WindUp + F.Held; }	// of an ordinary enemy
		int EmberNear() const;			// or -1
		int NoteNear() const;
		bool BellNear() const { return C.Map.bOn && !J.bBell && Len2(P.X - C.Map.Bell.X, P.Y - C.Map.Bell.Y) < 95 * 95; }
		EUse Use();						// rest, ring or read, whichever is in reach
		bool LevelUp(int Stat);			// 0 Vigor, 1 Endurance, 2 Strength, 3 Intelligence, 4 Luck, 5 Faith, 6 Stillness. At an ember
		// ---------- From place to place ----------
		int GoTo = -1; bool bGoRest = false;	// a door has been taken, or a bell far away calls you back. The caller loads that place
		bool Opened() const { return J.bWon || (J.Deeds & D_Open); }
		int DeedOf() const;				// what beating the warden of this place is called
		bool Beaten() const { return C.Map.bOn && (C.Map.Zone == 0 ? J.bWon : C.Map.Zone == 1 || (J.Deeds & DeedOf())); }
		int WardensDown() const { return ((J.Deeds & D_Vesna) != 0) + ((J.Deeds & D_Corvane) != 0) + ((J.Deeds & D_Glutton) != 0); }
		bool Leads(const FDoor& O) const;	// the door can be walked through
		int DoorNear(double Reach) const;	// even one that is shut
		int LampNear() const;
		bool Kept(const FSpot& Ember) const { return Ember.Name.rfind("Won", 0) != 0 || Beaten(); }	// the bell in a warden's hall is yours once he is not
		std::vector<int> CrowdNow() const;	// which kind each body is made for in this place, at most 16
		void Arrive(int From);				// walks in through the door that leads back there
		void Owed();					// the road gives three powers: on waking, at the bell and at the last ember
		void Resume(const FJourney& From);	// a saved journey
		const FArea* AreaNow() const;
		bool Open(double X, double Y, double R) const;
		std::vector<FShot> Shots;
		std::vector<FCinder> Cinders;
		std::vector<FWell> Wells;
		std::vector<FBomb> Bombs;
		std::vector<FFire> Fires;
		std::vector<FBone> Bones;
		std::vector<FGrave> Graves;
		FScythe Scythe;
		std::vector<FBolt> Bolts;
		const char* Cause = "";			// what is hurting you when it is not one of the boss's strikes, for the playtesters
		FHabits Habits;
		std::vector<FEvent> Events;
		double MoveX = 0, MoveY = 0;	// where the player pushes, already turned to the world
		double Now = 0, Stop = 0, RollHabit = 0;
		bool bLock = false;
		EArt Chosen = EArt::Own;		// what Magic casts. Magic2 casts the next one
		EPrinciple Free = EPrinciple::Stillness;	// the spell Chosen means when it is EArt::Free
		int Signed = 0;					// and when it is EArt::Sign
		int Falls = 0;					// deaths to this boss. Each makes the next try a little gentler
		int Points = 0;					// evolutions waiting at the lantern
		bool bBossGift = false;			// a boss fell, so the power they held is easier to grasp
		EPrinciple GiftOf = EPrinciple::Anger;

		void Reset(unsigned Seed);
		void Press(EAct Act) { if (Act == EAct::Roll) { WantX = MoveX; WantY = MoveY; } Want = Act; WantAt = Now; }
		void Guard(bool bOn);
		void Dodge(bool bOn);		// tap to dodge, hold to sprint
		void ToggleLock();
		void ReleaseAll() { Guard(false); bDodge = bDodgeWait = bWinded = false; }
		bool Rest();				// at the lantern. Also wakes the boss again after a win
		bool NearLantern() const;
		void Tick();				// one fixed step
		// The flood of blood and ash. Everything farther than this from Ossric is under it. Below 0 there is none
		double FloodEdge() const;

		double MaxHP() const { return C.T.HealthBase + (C.Vigor - 10) * C.T.HealthPerVigor; }
		// ---------- Powers and evolutions ----------
		int Stage() const { return int(C.Path.size()); }
		EPrinciple Second() const { for (const FEvolution& V : C.Path) if (V.Power != C.Principle) return V.Power; return C.Principle; }	// the first new one. It fuses with your own
		bool Has(EPrinciple Power) const { if (Power == C.Principle) return true; for (const FEvolution& V : C.Path) if (V.Power == Power) return true; return false; }
		double Power(EPrinciple Which) const;			// 1 is full strength
		double Gift(EPrinciple Which) const { return Has(Which) ? Power(Which) : 0; }
		double Peek(EPrinciple Which, bool bVow) const;	// its strength after one more evolution
		bool MayEvolve(EPrinciple) const { return Points > 0 && Stage() < 3; }	// any of the eight, three times
		bool MayVow(EPrinciple Which) const { return MayEvolve(Which) && !Has(Which) && Peek(Which, false) < 1 && MaxFlasks() > 1; }
		bool Evolve(EPrinciple Which, bool bVow);		// at the lantern
		void Forget();									// back to the power you were born with
		int MaxFlasks() const;							// each vow costs one, each one found adds one
		int FlasksFound = 0, Brew = 0;					// kept from boss to boss. Each boss beaten makes every flask stronger
		bool bFlask = false; double FlaskX = 0, FlaskY = 0;	// one lies hidden at the edge of each room
		static double Over(double Stat) { return std::max(0.0, Stat - 10); }
		double FlaskHeal() const { return (1 + C.T.FaithFlask * Over(C.Faith)) * std::max(C.T.HealFlat, MaxHP() * C.T.HealShare) * (1 + C.T.WaterFlask * Gift(EPrinciple::Water)) * (1 + C.T.FlaskStronger * std::min(double(Brew), C.T.FlaskBrews)); }
		// Essence dropped where you last fell. Reach it to have it back
		int Dropped = 0; double DropX = 0, DropY = 0; int DropZone = 0;
		bool bSoul = false; double SoulX = 0, SoulY = 0;	// a fighter's memory, hidden in the room. Whoever is hiding is up to the caller
		std::vector<EArt> Arts() const;
		EArt Next() const;								// the art Magic2 casts
		// ---------- The spell book ----------
		std::vector<FSpell> Book() const;				// the fighter's own spells, then the fused art if you have one
		FSpell Held() const { return bTaken ? Taken : FSpell{ Chosen, Free, Signed }; }
		void Pick(FSpell Spell);						// waits for a cast in progress to finish
		void PickNext();
		double Cost(FSpell Spell) const { return Spell.Art == EArt::Sign ? C.Signs[size_t(Spell.Sign)].Cost : Spell.Art == EArt::Free ? PowerCost(Spell.Which) : ArtCost(Spell.Art); }
		bool CanCast(FSpell Spell) const { return P.Focus >= Cost(Spell) && (Spell.Art != EArt::Sign || C.Signs[size_t(Spell.Sign)].Blood <= 0 || P.HP > C.Signs[size_t(Spell.Sign)].Blood + 1) && (P.HP > C.T.RageFloor || !(Spell.Art == EArt::Free ? Spell.Which == EPrinciple::Anger : Uses(Spell.Art, EPrinciple::Anger))); }
		EPrinciple Lead(FSpell Spell) const { return Spell.Art == EArt::Sign ? C.Signs[size_t(Spell.Sign)].Power : Spell.Art == EArt::Free ? Spell.Which : Spell.Art == EArt::Own ? C.Principle : Second(); }	// whose color it wears
		EPrinciple Lead() const { return Lead(Held()); }
		double Mercy() const { return 1 - C.Level.Mercy * std::min(double(Falls), C.T.MercyMost); }
		std::vector<EPrinciple> Parts(EArt Art) const;	// a fused art sets off both powers
		bool Uses(EArt Art, EPrinciple Which) const;
		bool Casting(EPrinciple Which) const { return P.State == EPlayer::Cast && !P.bShot && Uses(P.Art, Which); }
		double PowerCost(EPrinciple Which) const;
		double ArtCost(EArt Art) const;
		double ArtCost() const { return ArtCost(Chosen); }
		double CastAt() const { return P.bShot ? C.T.ShotAt : P.Art == EArt::Sign ? Sign().CastAt : Uses(P.Art, EPrinciple::Essentialism) ? C.T.CutAt : C.T.CastAt; }
		const FSign& Sign() const { return C.Signs[size_t(P.Sign)]; }	// the one being cast
		bool Signing(EKind Kind) const { return P.State == EPlayer::Cast && !P.bShot && P.Art == EArt::Sign && Sign().Kind == Kind; }
		void HoldHeavy(bool bOn) { bHeavy = bOn; }	// only a fighter who charges cares
		double Charged() const { return C.T.ChargeTime > 0 ? P.Charge / C.T.ChargeTime : 0; }	// 0 to 1
		double Mind() const { return std::max(C.Intelligence, 10 + C.T.FaithArt * Over(C.Faith)); }	// spells answer to a sharp mind or to faith, whichever is stronger
		double ArtPower() const { return 1 + (Mind() - 10) * C.T.ArtPerIntelligence; }
		double Might() const { const FWeapon& W = C.Weapon; return (C.Strength - 10) * W.Strength + Over(C.Intelligence) * W.Intelligence + Over(C.Faith) * W.Faith + Over(C.Luck) * W.Luck; }	// what the stats add to steel, in points of strength
		double MaxFocus() const { return C.T.FocusMax + (C.Intelligence > 10 ? C.Intelligence - 10 : 0) * C.T.FocusPerIntelligence; }
		double BreathTime(double Strength) const { return std::min(C.T.BreathMost, C.T.BreathTime * Strength) + (C.Intelligence > 10 ? C.Intelligence - 10 : 0) * C.T.BreathPerIntelligence; }
		double ParryWindow() const { return C.Level.ParryWindow + C.T.ParryStillness * Gift(EPrinciple::Stillness) + std::min(C.T.StillnessParryMost, C.T.StillnessParry * Over(C.Still)); }
		double RollCost() const { return C.T.RollCost * (1 - C.T.WindRoll * Gift(EPrinciple::Wind)); }
		double MaxStamina() const { return C.T.StaminaBase + (C.Endurance - 10) * C.T.StaminaPerEndurance; }
		const FMove& Move() const { return P.State == EPlayer::Heavy ? C.Heavy : C.Light[P.Chain]; }
		const FStrike* Strike() const { return B.State == EBoss::String ? &C.Strikes[B.String[B.Index]] : nullptr; }
		double StrikeWindUp() const;
		double Tolls(int Beat) const;	// when each toll lands, or -1 past the last
		double Rand();					// 0 to 1

	private:
		static double Len2(double X, double Y) { return X * X + Y * Y; }
		int Focused = -1;				// the enemy who stands in for B while you act
		const FBoss& Warden() const { return Focused >= 0 ? Foes[size_t(Focused)] : B; }
		void Trade(int I) { std::swap(B, Foes[size_t(I)]); C.T.BossRadius = B.Kind >= 0 ? B.Radius : WardenRadius; }
		void Focus();
		void Unfocus() { if (Focused >= 0) { Trade(Focused); Focused = -1; } }
		// Does something to everyone a blow could reach, one after another
		template <class FDo> void Each(FDo Do) { if (Target()) Do(); for (size_t I = 0; I < Foes.size(); ++I) { Trade(int(I)); if (Target()) Do(); Trade(int(I)); } }
		bool Fresh() { if (B.HitBy == P.Act) return false; B.HitBy = P.Act; P.bHitBoss = true; return true; }
		double WardenRadius = 0;
		void PlaceFoes(bool bBellOnly); bool Wanted(const FSpawn& W) const; FBoss MadeOf(const FSpawn& W, int I);
		void UpdateFoes(double Dt);
		void UpdateFoe(double Dt);
		void Fallen();					// an ordinary enemy dies
		bool Sees() const;
		int BlowNow() const;			// what kind of blow you are using, for a warden who learns
		void WakeWarden();
		unsigned Seed_ = 1;
		EAct Want = EAct::None;
		double FloodTick = 0;
		double WantX = 0, WantY = 0;	// where you were heading when you pressed dodge, for one that has to wait its turn
		double WantAt = -9, GuardAt = -9, GuardPressed = -9, DodgeAt = -9;
		bool bGuard = false, bDodge = false, bDodgeWait = false, bWinded = false, bHeavy = false;

		void Say(EEvent Kind, double X, double Y, double Angle = 0, bool bBig = false) { Events.push_back({ Kind, X, Y, Angle, bBig }); }
		void Start(EPlayer State);
		void MoveP(double DX, double DY);
		bool WalkP(double X, double Y) const;
		bool Try(EAct Act, double IX, double IY, bool bMoving);
		FSpell Taken; bool bTaken = false;
		void TakeUp() { if (bTaken) { bTaken = false; Chosen = Taken.Art; Free = Taken.Which; Signed = Taken.Sign; } }
		bool Cast(bool bShot, EArt Art, double IX, double IY, bool bMoving);
		bool InArc(double X, double Y, double R, double Face, double TX, double TY, double TR, double Reach, double Arc) const;
		void HurtP(double Damage, double FX, double FY, bool bFromBoss, bool bParryable);
		void CrawlIn();
		void CrawlOut();
		void UpdateInside(EAct Now_);
		void Refund();		// a roll that passes through something costs nothing
		void Parried();
		void Die();
		void Respawn();
		void ResetBoss();
		void HitBoss(double Damage, bool bHeavy, bool bArt, double Posture);
		void HurtBoss(double Damage, double Posture);
		void Interrupt(double Posture);
		void Scald(double Damage);			// fire underfoot: no flinch, no guard
		void UpdateVesna(double Dt, double D, double A);
		void UpdateFire(double Dt);
		void UpdateCorvane(double Dt, double D, double A);
		void UpdateGrave(double Dt);		// his bones, grave lights and thrown scythe
		void BoneLine(double Way, int Group);
		void BoneRing(double Far, int Count, double Delay);
		void UpdateOracle(double Dt, double D, double A);
		void UpdateBolts(double Dt);
		void Smell(int Food) { B.Smelled = Food; B.Menu |= 1u << Food; }
		void ServeUp(int Food);				// he hands an attack back to you
		void Dish(int Food);				// your spell, as he remembers it
		double Digest(double Damage, bool bArt, double& Posture);	// what a blow does to a full stomach
		void ClearHazards() { Bolts.clear(); Waves.clear(); Bombs.clear(); Fires.clear(); Bones.clear(); Graves.clear(); Scythe = FScythe(); }
		bool Target() const { return B.bAlive && (B.bActive || B.Kind >= 0) && !B.bUnder; }
		int Groups = 0;
		void Choose(double D, double A);	// what the boss does next
		void UpdatePlayer();
		void UpdateCast();
		void Release(EPrinciple Which, double Strength);	// what each power does when it goes off
		bool BossNear(double Reach) const;
		void UpdateSign();
		void UpdateWeaponArt(const FSign& S, double Since);
		void ReleaseSign(const FSign& S);
		void Touch(const FSign& S);			// what a spell of theirs leaves on the boss besides the damage
		void UpdateTraits();
		void Struck(double Damage);			// a weapon blow went home
		void Mend(double Health) { P.HP = std::min(MaxHP(), P.HP + Health); }
		void OpenBook() { Signed = C.WeaponArt == 0 ? 1 : 0; Chosen = size_t(Signed) < C.Signs.size() ? EArt::Sign : EArt::Free;	// never the weapon's own art, which has its own button
			 Free = C.Spells.empty() ? C.Principle : C.Spells[0]; }
		void UpdateArts();
		void UpdateHabits();
		double Taste(const FCombo& S) const;
		void UpdateBoss(double Dt);
		void UpdateString(double Dt, double D, double A);
		void UpdateWaves(double Dt);
		void Go(EBoss State);
		void RestBoss(double Time);
		void BeginStrike();
		bool MoveBoss(double DX, double DY);
		void RingBell(double Strength);
		double BossPace() const { return B.Phase == 1 ? 1 : B.Phase == 2 ? C.T.BossSpeed2 : C.T.BossSpeed3; }
	};

	// The keep's first boss room, from the browser build's map
	struct FRoom { double X = 2140, Y = 500, R = 420; };
	constexpr FRoom Room{};
	constexpr double Braziers[4] = { 0.8, 2.35, 3.9, 5.5 };	// angles around the room
	constexpr double BrazierInset = 28;
	double AngleBetween(double From, double To);
}
