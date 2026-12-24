#pragma once
// Bell of Ash 17.3, ported from the browser build: The Unbroken or the Zenks Pirate against Ossric, the Bellwarden.
// Plain C++ with no Unreal types, so Tests/boa_parity can run it beside the original JavaScript.
// Units are the browser build's: pixels (1 is 2 cm), seconds and radians. Every number comes from a DT_Boa table.
// The step is fixed at 1/60 s because the original's knockback fades once per frame.
#include <string>
#include <utility>
#include <vector>

#define BOA_TUNING(X) \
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
	X(Toll3D) X(CameraDistance) X(CameraPadSpeed) X(StartX) X(WakeX) 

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
	struct FWeapon { double Damage = 1, StrengthShare = 1, Posture = 1, Riposte = 2.6, Behind = 1; };
	enum class EPrinciple { Stillness, Wind };	// decides the magic and the passive gift
	enum class EShape { Arc, Circle, Leap, Dash };
	struct FStrike
	{
		std::string Name, Pose;
		EShape Shape = EShape::Arc;
		double WindUp = 0, Active = 0, Reach = 0, Arc = 0, Damage = 0, Lunge = 0, Side = 1, Delay = 0, Recover = 0, Gap = 0;
		double Offset = 0, Radius = 0, Length = 0, Width = 0, TurnRate = 5, AimLock = 0;
		int BellPhase = 0;	// rings the bell afterward from this phase on. 0 is never
		bool bParryable = false;
	};
	struct FCombo { std::string Memory; std::vector<int> Strikes; double Near = 0, Far = 0, Behind = 0; int MinPhase = 1, MaxPhase = 3; bool bPunishHeal = false; };
	struct FDifficulty { double DamageTaken = 1, EnemyHealth = 1, ParryWindow = 0, BossRest = 1; int Flasks = 0; };
	struct FConfig
	{
		FTuning T;
		FMove Light[3], Heavy;
		FWeapon Weapon;
		EPrinciple Principle = EPrinciple::Stillness;
		std::vector<FStrike> Strikes;
		std::vector<FCombo> Strings;
		FDifficulty Level;
		double Vigor = 10, Endurance = 10, Strength = 10, Intelligence = 10;
		int FindStrike(const std::string& Name) const;
	};

	enum class EPlayer { Idle, Block, Roll, Light, Heavy, Cast, Heal, Hurt, GuardBreak, Dead };
	enum class EBoss { Idle, String, Rest, Reel, Broken, Shift, Toll, Dead };
	enum class EAct { None, Roll, Light, Heavy, Magic, Shot, Flask };
	enum class EEvent { Swing, Land, Hit, Parry, Block, GuardBreak, Hurt, Roll, Drink, Heal, Cast, Breath, Shot, ShotGone, BossSwing, Slam, Toll, PostureBreak, Riposte, Hush, Phase, Wake, Died, Respawn, Won, NoFocus, NoFlask, Gale, Backstab };
	struct FEvent { EEvent Kind; double X = 0, Y = 0, Angle = 0; bool bBig = false; };

	struct FPlayer
	{
		double X = 0, Y = 0, Face = 0, VX = 0, VY = 0, KX = 0, KY = 0, HP = 0, HPShown = 0, Stamina = 0, StaminaWait = 0, Focus = 0;
		double T = 0, RollDir = 0, GuardPush = 0, Recoil = 0, Riposte = 0, Breath = 0;
		int Flasks = 0, Chain = 0;
		EPlayer State = EPlayer::Idle;
		bool bSafe = false, bHitBoss = false, bHealed = false, bCastDone = false, bShot = false, bMoving = false, bSprint = false, bLanded = false;
	};
	struct FBoss
	{
		double X = 0, Y = 0, Face = 0, HP = 0, MaxHP = 0, HPShown = 0, T = 0, Wait = 0, Posture = 0, Held = 0, Rest = 0;
		double TX = 0, TY = 0, SX = 0, SY = 0, PunishAfter = 0, FightTime = 0;
		int Phase = 1, Index = 0, Did = 0, HitsTaken = 0, Parries = 0, FlasksUsed = 0;
		EBoss State = EBoss::Idle;
		std::vector<int> String;
		std::vector<std::string> Last;
		bool bActive = false, bAlive = true, bHit = false, bSwung = false, bEnded = false, bPending = false, bSawHeal = false;
	};
	struct FWave { double X, Y, R, Damage, Speed, Wait, Most; bool bHit; };
	struct FShot { double X, Y, VX, VY, Life; bool bHit; };

	class FSim
	{
	public:
		FConfig C;
		FPlayer P;
		FBoss B;
		std::vector<FWave> Waves;
		std::vector<FShot> Shots;
		std::vector<FEvent> Events;
		double MoveX = 0, MoveY = 0;	// where the player pushes, already turned to the world
		double Now = 0, Stop = 0, RollHabit = 0;
		bool bLock = false;

		void Reset(unsigned Seed);
		void Press(EAct Act) { Want = Act; WantAt = Now; }
		void Guard(bool bOn);
		void Dodge(bool bOn);		// tap to dodge, hold to sprint
		void ToggleLock();
		void ReleaseAll() { Guard(false); bDodge = bDodgeWait = bWinded = false; }
		bool Rest();				// at the lantern. Also wakes Ossric again after a win
		bool NearLantern() const;
		void Tick();				// one fixed step

		double MaxHP() const { return C.T.HealthBase + (C.Vigor - 10) * C.T.HealthPerVigor; }
		double ArtCost() const { return C.Principle == EPrinciple::Wind ? C.T.GaleCost : C.T.BreathCost; }
		double ArtPower() const { return 1 + (C.Intelligence - 10) * C.T.ArtPerIntelligence; }
		double MaxFocus() const { return C.T.FocusMax + (C.Intelligence > 10 ? C.Intelligence - 10 : 0) * C.T.FocusPerIntelligence; }
		double BreathTime() const { return C.T.BreathTime + (C.Intelligence > 10 ? C.Intelligence - 10 : 0) * C.T.BreathPerIntelligence; }
		double ParryWindow() const { return C.Level.ParryWindow + (C.Principle == EPrinciple::Stillness ? C.T.ParryStillness : 0); }
		double RollCost() const { return C.T.RollCost * (C.Principle == EPrinciple::Wind ? 1 - C.T.WindRoll : 1); }
		double MaxStamina() const { return C.T.StaminaBase + (C.Endurance - 10) * C.T.StaminaPerEndurance; }
		const FMove& Move() const { return P.State == EPlayer::Heavy ? C.Heavy : C.Light[P.Chain]; }
		const FStrike* Strike() const { return B.State == EBoss::String ? &C.Strikes[B.String[B.Index]] : nullptr; }
		double StrikeWindUp() const;
		double Tolls(int Beat) const;	// when each toll lands, or -1 past the last
		double Rand();					// 0 to 1

	private:
		unsigned Seed_ = 1;
		EAct Want = EAct::None;
		double WantAt = -9, GuardAt = -9, GuardPressed = -9, DodgeAt = -9;
		bool bGuard = false, bDodge = false, bDodgeWait = false, bWinded = false;

		void Say(EEvent Kind, double X, double Y, double Angle = 0, bool bBig = false) { Events.push_back({ Kind, X, Y, Angle, bBig }); }
		void Start(EPlayer State);
		void MoveP(double DX, double DY);
		bool WalkP(double X, double Y) const;
		bool Try(EAct Act, double IX, double IY, bool bMoving);
		bool Cast(bool bShot, double IX, double IY, bool bMoving);
		bool InArc(double X, double Y, double R, double Face, double TX, double TY, double TR, double Reach, double Arc) const;
		void HurtP(double Damage, double FX, double FY, bool bFromBoss, bool bParryable);
		void Parried();
		void Die();
		void Respawn();
		void ResetBoss();
		void HitBoss(double Damage, bool bHeavy, bool bArt, double Posture);
		void HurtBoss(double Damage, double Posture);
		void Interrupt(double Posture);
		void UpdatePlayer();
		void UpdateCast();
		void UpdateArts();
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
