#pragma once
// Combat and Resonance rules in plain C++, with no Unreal types, so they can be tested outside the editor.
// Nothing here holds a balance number: every value is filled in from the Data Tables.
#include <string>
#include <vector>

// Every row name in DT_Tuning. A name listed here but missing from the table is reported on screen.
#define EVO_TUNING(X) \
	X(PlayerRadius) X(WalkSpeed) X(SprintSpeed) X(GuardSpeed) X(Accel) X(TurnRate) X(SprintStamina) X(StaminaRegen) \
	X(StaminaRegenGuard) X(StaminaDelay) X(ExhaustRecover) X(RollTime) X(RollSafeStart) X(RollSafeEnd) X(RollSpeed) \
	X(RollStamina) X(ParryTime) X(ParryStart) X(ParryWindow) X(ParryStamina) X(ParryStagger) X(RiposteMult) \
	X(GuardHalfAngle) X(GuardBlock) X(GuardStaminaPerDamage) X(GuardBreakStagger) X(HitStagger) X(HitSafeTime) \
	X(HealAmount) X(HealTime) X(ReaveMagicShare) X(ReaveLifesteal) X(MagicPerHit) X(SprintAttackMult) X(SprintAttackGrace) \
	X(KnockbackDecay) X(PlayerBounce) X(InputBuffer) X(ComboCancel) X(LockRange) X(ArenaRadius) X(EmberX) X(EmberY) \
	X(EmberRange) X(StartingFoes) X(MaxFoes) X(MaxAttackers) X(WaveDelay) X(SpawnDistance) X(DeathTime) \
	X(FramesPerSecond) X(FlashFrames) X(SparksLight) X(SparksHeavy) X(DeathPieces) X(ShakeLight) X(ShakeHeavy) \
	X(ShakeScale) X(ShakeDecay) X(WhackVolume) X(WhackPitchVary) X(CameraDistance) X(CameraHeight) X(CameraFOV) \
	X(CameraPitch) X(CameraMouseSpeed) X(CameraKeySpeed) X(CameraLockSpeed)

namespace Evo
{
	// Ring order from section 6B. Only principles with a row in DT_Principles are live in this test.
	enum EPrin { Stillness, Cold, Water, Wind, Anger, Heat, Fire, Essentialism, NumPrin };
	constexpr int MaxRank = 5;

	struct FTuning
	{
#define X(Name) float Name = 0.f;
		EVO_TUNING(X)
#undef X
		bool Set(const std::string& Key, float Value);
		static std::vector<std::string> Names();
	};

	struct FClassNums { float Vitality = 0, Stamina = 0, Power = 0, Magic = 0; int HealCharges = 0; };
	struct FRankNums
	{
		float TotalXP = 0, TellLead = 0, ParryWindowBonus = 0, CounterBonus = 0, SpeedBonus = 0, ReachBonus = 0,
			StaminaSave = 0, BurnPerSecond = 0, BurnTime = 0, BurstDamage = 0, BurstRadius = 0;
	};
	struct FTechNums { float StaminaCost = 0, MagicCost = 0, Cooldown = 0, CastTime = 0, Duration = 0, Distance = 0, ChargeTime = 0, KeepTime = 0, DamageMult = 1, BurnMult = 1; };
	struct FAttackNums
	{
		float WindUp = 0, Active = 0, Recovery = 0; int Hits = 1;
		float HitGap = 0, DamageMult = 1, Reach = 0, HalfAngle = 0, StaminaCost = 0, Lunge = 0, Knockback = 0, FreezeFrames = 0, StaggerTime = 0;
		bool bParryable = false;
		float Length() const { return WindUp + (Hits - 1) * HitGap + Active + Recovery; }
	};
	struct FEnemyNums { float Health = 0, Damage = 0, Speed = 0, Radius = 0, AttackRange = 0, HoldRange = 0, IntentTime = 0, CooldownMin = 0, CooldownMax = 0, OverheadChance = 0, TurnRate = 0, WindUpTurnRate = 0; };

	// Ranks, experience and the two active slots for one character.
	class FResonance
	{
	public:
		bool bUsed[NumPrin] = {};
		int Cap[NumPrin] = {};
		int TechRank[NumPrin] = {};
		float XPPerEvent[NumPrin] = {};
		bool bHasRank[NumPrin][MaxRank + 1] = {};
		FRankNums Nums[NumPrin][MaxRank + 1];

		int Rank[NumPrin] = {};
		float XP[NumPrin] = {};
		// Nameless has no home, so its highest principle stands in for one. A tie keeps the current one.
		int Home = -1;
		int Equip = -1;

		int AddEvent(int P);			// returns the new rank, or 0 if the rank did not change
		void SetRank(int P, int NewRank);
		bool CycleEquip();
		void ResetProgress();
		int TopRank(int P) const;		// the class cap, limited to the ranks the table has
		bool IsActive(int P) const { return P >= 0 && (P == Home || P == Equip) && Rank[P] > 0; }
		bool HasTechnique(int P) const { return IsActive(P) && TechRank[P] > 0 && Rank[P] >= TechRank[P]; }
		FRankNums Passive() const;		// sum of the active principles
		float Progress(int P) const;	// 0 to 1 toward the next rank
	private:
		void RefreshSlots();
	};

	struct FConfig
	{
		FTuning T; FClassNums Class; FEnemyNums Enemy;
		FAttackNums Light, Heavy, Reave, FoeSwing, FoeOverhead;
		FTechNums HeldBreath, Gone, Kindle;
	};

	struct FV2
	{
		float X = 0, Y = 0;
		FV2 operator+(FV2 O) const { return { X + O.X, Y + O.Y }; }
		FV2 operator-(FV2 O) const { return { X - O.X, Y - O.Y }; }
		FV2 operator*(float S) const { return { X * S, Y * S }; }
		float Len() const;
		FV2 Norm() const;
		float Angle() const;
		static FV2 FromAngle(float A);
	};

	struct FInput
	{
		FV2 Move;	// world space, length 0 to 1
		bool bSprint = false, bGuard = false;
		bool bLight = false, bHeavy = false, bRoll = false, bParry = false, bMagic = false, bHeal = false,
			bGone = false, bKindle = false, bLock = false, bUse = false, bSwap = false;
	};

	enum class EAct { None, Light, Heavy, Roll, Parry, Reave, Heal, Gone, Kindle };
	enum class EPS { Free, Attack, Roll, Parry, Reave, Heal, Gone, Kindle, Stagger, Dead };
	enum class EFS { Approach, Intent, WindUp, Active, Recover, Stagger, Dead };

	enum class EEv { Hit, HeavyHit, FoeDied, Parry, Block, GuardBreak, Hurt, Dodged, PlayerDied, Respawn, Burst, Reave, RankUp, Heal, Gone, Kindle, Swing, Message };
	struct FEvent { EEv Type; FV2 Pos; FV2 Dir; float Value = 0; int Index = -1; const char* Text = ""; };

	struct FBody
	{
		FV2 Pos, Knock;
		float Face = 0, HP = 0, MaxHP = 0, Radius = 0, Freeze = 0, Flash = 0, T = 0, Stagger = 0;
	};
	struct FFoe : FBody
	{
		EFS State = EFS::Approach;
		int Id = 0;
		bool bOverhead = false, bParried = false, bHitDone = false;
		float Cooldown = 0, BurnT = 0, BurnRate = 0, Strafe = 1;
		unsigned HitSweep = 0;	// last player sweep that struck this enemy
	};
	struct FPlayer : FBody
	{
		EPS State = EPS::Free;
		FV2 Vel, MoveDir;
		float Stamina = 0, MaxStamina = 0, Magic = 0, MaxMagic = 0, StaminaWait = 0, Safe = 0;
		int Heals = 0, SweepsDone = 0, Side = 1, LockId = 0;
		bool bHeavy = false, bSprintAttack = false, bGuard = false, bSprinting = false, bExhausted = false,
			bBreathStrike = false, bBreathParry = false, bSprintXP = false, bHeavyXP = false, bDone = false;
		float SprintAge = 99, StillT = 0, BreathT = 0, KindleT = 0, GoneCD = 0, KindleCD = 0;
		EAct Buffer = EAct::None; float BufferT = 0;
	};

	class FSim
	{
	public:
		FConfig C;
		FResonance* Res = nullptr;
		FPlayer P;
		std::vector<FFoe> Foes;
		std::vector<FEvent> Events;	// the caller reads and clears these
		int Wave = 0;
		float WaveT = 0;

		void Start(unsigned Seed);
		void Step(float Dt, const FInput& In);

		const FAttackNums& FoeAttack(const FFoe& F) const { return F.bOverhead ? C.FoeOverhead : C.FoeSwing; }
		bool TellVisible(const FFoe& F) const;	// Stillness shows the tell before the wind-up starts
		float TellFill(const FFoe& F) const;		// 0 to 1, how close the blow is
		float ParryWindowNow() const;
		float PlayerReach(const FAttackNums& A) const;
		bool BreathReady() const { return P.BreathT > 0; }
		bool PlayerSafe() const;
		bool AtEmber() const;
		const FFoe* FindFoe(int Id) const;

	private:
		unsigned Rng = 1, SweepId = 0;
		int NextId = 1;
		float Rand();
		void Emit(EEv Type, FV2 Pos, FV2 Dir = {}, float Value = 0, int Index = -1, const char* Text = "");
		void Say(const char* Row) { Emit(EEv::Message, P.Pos, {}, 0, -1, Row); }
		void ResetPlayer();
		void SpawnWave();
		void StepPlayer(float Dt, const FInput& In);
		void StepFoe(FFoe& F, float Dt);
		void StepBody(FBody& B, float Dt);
		bool TryStart(EAct A, const FInput& In);
		bool Pay(float Cost);
		void GoState(EPS S) { P.State = S; P.T = 0; P.bDone = false; }
		void PlayerSweep(const FAttackNums& A, bool bReave);
		void DamageFoe(FFoe& F, float Damage, FV2 Dir, const FAttackNums& A, bool bBig);
		void KillFoe(FFoe& F, FV2 Dir);
		void FoeStrike(FFoe& F);
		void Award(int Prin);
		void StaggerFoe(FFoe& F, float Time);
		float TurnTo(float From, float To, float Max) const;
		void PickLock();
	};
}
