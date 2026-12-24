#include "EvoRules.h"
#include <algorithm>
#include <cmath>

namespace Evo
{
	static constexpr float EvoPi = 3.14159265f;
	static float Rad(float Deg) { return Deg * EvoPi / 180.f; }
	static float WrapAngle(float A) { return std::atan2(std::sin(A), std::cos(A)); }

	float FV2::Len() const { return std::sqrt(X * X + Y * Y); }
	FV2 FV2::Norm() const { const float L = Len(); return L > 1e-4f ? FV2{ X / L, Y / L } : FV2{}; }
	float FV2::Angle() const { return std::atan2(Y, X); }
	FV2 FV2::FromAngle(float A) { return { std::cos(A), std::sin(A) }; }

	bool FTuning::Set(const std::string& Key, float Value)
	{
#define X(Name) if (Key == #Name) { Name = Value; return true; }
		EVO_TUNING(X)
#undef X
		return false;
	}
	std::vector<std::string> FTuning::Names()
	{
		std::vector<std::string> Out;
#define X(Name) Out.push_back(#Name);
		EVO_TUNING(X)
#undef X
		return Out;
	}

	// ---------- Resonance ----------
	int FResonance::TopRank(int Prin) const
	{
		int R = 0;
		while (R < MaxRank && R < Cap[Prin] && bHasRank[Prin][R + 1]) ++R;
		return R;
	}
	int FResonance::AddEvent(int Prin)
	{
		if (Prin < 0 || Prin >= NumPrin || !bUsed[Prin]) return 0;
		const int Top = TopRank(Prin);
		if (Rank[Prin] >= Top) return 0;
		XP[Prin] = std::min(XP[Prin] + XPPerEvent[Prin], Nums[Prin][Top].TotalXP);
		const int Before = Rank[Prin];
		while (Rank[Prin] < Top && XP[Prin] >= Nums[Prin][Rank[Prin] + 1].TotalXP) ++Rank[Prin];
		RefreshSlots();
		return Rank[Prin] > Before ? Rank[Prin] : 0;
	}
	void FResonance::SetRank(int Prin, int NewRank)
	{
		if (!bUsed[Prin]) return;
		Rank[Prin] = std::max(0, std::min(NewRank, TopRank(Prin)));
		XP[Prin] = Rank[Prin] > 0 ? Nums[Prin][Rank[Prin]].TotalXP : 0;
		RefreshSlots();
	}
	void FResonance::ResetProgress()
	{
		for (int I = 0; I < NumPrin; ++I) { Rank[I] = 0; XP[I] = 0; }
		Home = Equip = -1;
	}
	void FResonance::RefreshSlots()
	{
		if (Home >= 0 && Rank[Home] == 0) Home = -1;
		if (Equip >= 0 && Rank[Equip] == 0) Equip = -1;
		int Best = Home;
		for (int I = 0; I < NumPrin; ++I)
			if (bUsed[I] && Rank[I] > (Best >= 0 ? Rank[Best] : 0)) Best = I;
		if (Best != Home)
		{
			const int Old = Home;
			Home = Best;
			if (Equip == Home) Equip = Old;	// the two trade places
		}
		if (Equip < 0) CycleEquip();
	}
	bool FResonance::CycleEquip()
	{
		const int From = Equip < 0 ? NumPrin - 1 : Equip;
		for (int K = 1; K <= NumPrin; ++K)
		{
			const int I = (From + K) % NumPrin;
			if (bUsed[I] && I != Home && I != Equip && Rank[I] > 0) { Equip = I; return true; }
		}
		return false;
	}
	FRankNums FResonance::Passive() const
	{
		FRankNums O;
		for (int I = 0; I < NumPrin; ++I)
		{
			if (!IsActive(I)) continue;
			const FRankNums& N = Nums[I][Rank[I]];
			O.TellLead += N.TellLead; O.ParryWindowBonus += N.ParryWindowBonus; O.CounterBonus += N.CounterBonus;
			O.SpeedBonus += N.SpeedBonus; O.ReachBonus += N.ReachBonus; O.StaminaSave += N.StaminaSave;
			O.BurnPerSecond += N.BurnPerSecond; O.BurnTime += N.BurnTime;
			O.BurstDamage += N.BurstDamage; O.BurstRadius += N.BurstRadius;
		}
		return O;
	}
	float FResonance::Progress(int Prin) const
	{
		if (Rank[Prin] >= TopRank(Prin)) return 1.f;
		const float From = Rank[Prin] > 0 ? Nums[Prin][Rank[Prin]].TotalXP : 0.f, To = Nums[Prin][Rank[Prin] + 1].TotalXP;
		return To > From ? (XP[Prin] - From) / (To - From) : 0.f;
	}

	// ---------- Shared ----------
	float FSim::Rand() { Rng = Rng * 1664525u + 1013904223u; return float((Rng >> 8) & 0xFFFF) / 65536.f; }
	void FSim::Emit(EEv Type, FV2 Pos, FV2 Dir, float Value, int Index, const char* Text)
	{
		FEvent E; E.Type = Type; E.Pos = Pos; E.Dir = Dir; E.Value = Value; E.Index = Index; E.Text = Text;
		Events.push_back(E);
	}
	float FSim::TurnTo(float From, float To, float Max) const
	{
		return From + std::max(-Max, std::min(Max, WrapAngle(To - From)));
	}
	const FFoe* FSim::FindFoe(int Id) const
	{
		for (const FFoe& F : Foes) if (F.Id == Id && F.State != EFS::Dead) return &F;
		return nullptr;
	}
	bool FSim::AtEmber() const { return (P.Pos - FV2{ C.T.EmberX, C.T.EmberY }).Len() < C.T.EmberRange; }
	void FSim::Award(int Prin)
	{
		if (const int R = Res->AddEvent(Prin)) Emit(EEv::RankUp, P.Pos, {}, float(R), Prin);
	}

	void FSim::Start(unsigned Seed) { Rng = Seed; Foes.clear(); Events.clear(); Wave = 0; WaveT = C.T.WaveDelay; P = FPlayer(); ResetPlayer(); }
	void FSim::ResetPlayer()
	{
		P = FPlayer();
		P.Radius = C.T.PlayerRadius;
		P.Pos = { C.T.EmberX + C.T.EmberRange, C.T.EmberY };
		P.HP = P.MaxHP = C.Class.Vitality;
		P.Stamina = P.MaxStamina = C.Class.Stamina;
		P.Magic = P.MaxMagic = C.Class.Magic;
		P.Heals = C.Class.HealCharges;
	}
	void FSim::SpawnWave()
	{
		++Wave;
		const int N = std::max(1, std::min(int(C.T.MaxFoes), int(C.T.StartingFoes) + Wave - 1));
		Foes.clear();
		const float Base = (P.Pos * -1.f).Angle();	// spawn on the far side of the arena from the player
		for (int I = 0; I < N; ++I)
		{
			FFoe F;
			F.Id = NextId++;
			F.Radius = C.Enemy.Radius;
			F.HP = F.MaxHP = C.Enemy.Health;
			F.Pos = P.Pos + FV2::FromAngle(Base + (float(I) - float(N - 1) * .5f) * .5f) * C.T.SpawnDistance;
			F.Face = (P.Pos - F.Pos).Angle();
			F.Cooldown = C.Enemy.CooldownMin + float(I) * .5f;
			F.Strafe = I % 2 ? -1.f : 1.f;
			Foes.push_back(F);
		}
		Say("Wave");
	}

	void FSim::StepBody(FBody& B, float Dt)
	{
		B.Pos = B.Pos + B.Knock * Dt;
		B.Knock = B.Knock * std::exp(-C.T.KnockbackDecay * Dt);
		const float L = B.Pos.Len(), Max = C.T.ArenaRadius - B.Radius;
		if (L > Max) B.Pos = B.Pos * (Max / L);
	}

	void FSim::Step(float Dt, const FInput& In)
	{
		// Freeze stops only the fighter it belongs to, never the whole world.
		P.Flash = std::max(0.f, P.Flash - Dt);
		StepPlayer(P.Freeze > 0 ? 0.f : Dt, In);
		P.Freeze = std::max(0.f, P.Freeze - Dt);
		for (FFoe& F : Foes)
		{
			F.Flash = std::max(0.f, F.Flash - Dt);
			if (F.State != EFS::Dead && F.Freeze <= 0) StepFoe(F, Dt);
			F.Freeze = std::max(0.f, F.Freeze - Dt);
		}
		Foes.erase(std::remove_if(Foes.begin(), Foes.end(), [](const FFoe& F) { return F.State == EFS::Dead; }), Foes.end());

		// Keep bodies apart. Gone slips through them.
		for (size_t I = 0; I < Foes.size(); ++I)
		{
			for (size_t J = I + 1; J < Foes.size(); ++J)
			{
				const FV2 D = Foes[J].Pos - Foes[I].Pos; const float Over = Foes[I].Radius + Foes[J].Radius - D.Len();
				if (Over > 0) { Foes[I].Pos = Foes[I].Pos - D.Norm() * (Over * .5f); Foes[J].Pos = Foes[J].Pos + D.Norm() * (Over * .5f); }
			}
			if (P.State != EPS::Gone && P.State != EPS::Dead)
			{
				FV2 D = P.Pos - Foes[I].Pos; if (D.Len() < 1.f) D = { 1, 0 };
				const float Over = Foes[I].Radius + P.Radius - D.Len();
				if (Over > 0) P.Pos = P.Pos + D.Norm() * Over;
			}
		}
		if (P.LockId && !FindFoe(P.LockId)) { P.LockId = 0; PickLock(); }

		if (Foes.empty() && P.State != EPS::Dead)
		{
			WaveT -= Dt;
			if (WaveT <= 0) { SpawnWave(); WaveT = C.T.WaveDelay; }
		}
	}

	// ---------- Player ----------
	float FSim::ParryWindowNow() const
	{
		return P.bBreathParry ? C.HeldBreath.Duration : C.T.ParryWindow + Res->Passive().ParryWindowBonus;
	}
	float FSim::PlayerReach(const FAttackNums& A) const { return A.Reach * (1 + Res->Passive().ReachBonus); }
	bool FSim::PlayerSafe() const
	{
		if (P.State == EPS::Dead || P.Safe > 0 || P.State == EPS::Gone) return true;
		return P.State == EPS::Roll && P.T >= C.T.RollSafeStart && P.T <= C.T.RollSafeEnd;
	}
	bool FSim::Pay(float Cost)
	{
		if (P.Stamina <= 0) { Say("NoStamina"); return false; }
		P.Stamina -= Cost * (1 - Res->Passive().StaminaSave);
		P.StaminaWait = C.T.StaminaDelay;
		if (P.Stamina <= 0) { P.Stamina = 0; P.bExhausted = true; }
		return true;
	}
	void FSim::PickLock()
	{
		float Best = C.T.LockRange;
		for (const FFoe& F : Foes)
		{
			const float D = (F.Pos - P.Pos).Len();
			if (F.State != EFS::Dead && D < Best) { Best = D; P.LockId = F.Id; }
		}
	}

	bool FSim::TryStart(EAct A, const FInput& In)
	{
		const FFoe* Lock = FindFoe(P.LockId);
		const bool bMoving = In.Move.Len() > .15f;
		const auto Aim = [&]() { if (Lock) P.Face = (Lock->Pos - P.Pos).Angle(); else if (bMoving) P.Face = In.Move.Angle(); };
		switch (A)
		{
		case EAct::Light: case EAct::Heavy:
			if (!Pay((A == EAct::Heavy ? C.Heavy : C.Light).StaminaCost)) return true;
			Aim();
			GoState(EPS::Attack);
			P.bHeavy = A == EAct::Heavy;
			P.bSprintAttack = P.SprintAge <= C.T.SprintAttackGrace;
			P.bBreathStrike = BreathReady(); P.BreathT = P.StillT = 0;
			P.SweepsDone = 0; P.Side = -P.Side; P.bSprintXP = P.bHeavyXP = false;
			return true;
		case EAct::Roll:
			if (!Pay(C.T.RollStamina)) return true;
			P.MoveDir = bMoving ? In.Move.Norm() : FV2::FromAngle(P.Face) * -1.f;
			if (bMoving) P.Face = P.MoveDir.Angle();
			GoState(EPS::Roll);
			return true;
		case EAct::Parry:
			if (!Pay(C.T.ParryStamina)) return true;
			Aim();
			GoState(EPS::Parry);
			P.bBreathParry = BreathReady(); P.BreathT = P.StillT = 0;
			return true;
		case EAct::Reave:
		{
			const float Cost = P.MaxMagic * C.T.ReaveMagicShare;
			if (P.Magic < Cost) { Say("NoMagic"); return true; }
			P.Magic -= Cost;
			GoState(EPS::Reave);
			return true;
		}
		case EAct::Heal:
			if (P.Heals <= 0) { Say("NoHeals"); return true; }
			GoState(EPS::Heal);
			return true;
		case EAct::Gone:
			if (!Res->HasTechnique(Wind)) { Say("NoTechnique"); return true; }
			if (P.GoneCD > 0) { Say("NotReady"); return true; }
			if (!Pay(C.Gone.StaminaCost)) return true;
			P.MoveDir = bMoving ? In.Move.Norm() : FV2::FromAngle(P.Face);
			P.GoneCD = C.Gone.Cooldown;
			GoState(EPS::Gone);
			Emit(EEv::Gone, P.Pos, P.MoveDir);
			return true;
		case EAct::Kindle:
			if (!Res->HasTechnique(Fire)) { Say("NoTechnique"); return true; }
			if (P.KindleCD > 0) { Say("NotReady"); return true; }
			if (P.Magic < C.Kindle.MagicCost) { Say("KindleMagic"); return true; }
			P.Magic -= C.Kindle.MagicCost;
			P.KindleCD = C.Kindle.Cooldown;
			GoState(EPS::Kindle);
			return true;
		default: return false;
		}
	}

	void FSim::StepPlayer(float Dt, const FInput& In)
	{
		// Presses still count while frozen, so nothing you press is lost.
		const EAct Pressed = In.bRoll ? EAct::Roll : In.bGone ? EAct::Gone : In.bParry ? EAct::Parry : In.bLight ? EAct::Light :
			In.bHeavy ? EAct::Heavy : In.bMagic ? EAct::Reave : In.bKindle ? EAct::Kindle : In.bHeal ? EAct::Heal : EAct::None;
		if (Pressed != EAct::None) { P.Buffer = Pressed; P.BufferT = C.T.InputBuffer; }
		if (In.bLock)
		{
			if (P.LockId) P.LockId = 0;
			else { PickLock(); if (!P.LockId) Say("NoTarget"); }
		}
		if (Dt <= 0) return;

		P.T += Dt;
		if (P.State == EPS::Dead)
		{
			if (P.T >= C.T.DeathTime) { ResetPlayer(); Foes.clear(); Wave = 0; WaveT = C.T.WaveDelay; Emit(EEv::Respawn, P.Pos); }
			return;
		}
		const FRankNums N = Res->Passive();
		const FFoe* Lock = FindFoe(P.LockId);
		const bool bMoving = In.Move.Len() > .15f;
		P.Safe = std::max(0.f, P.Safe - Dt);
		P.GoneCD = std::max(0.f, P.GoneCD - Dt);
		P.KindleCD = std::max(0.f, P.KindleCD - Dt);
		P.KindleT = std::max(0.f, P.KindleT - Dt);

		// Ember
		if (AtEmber() && P.State == EPS::Free)
		{
			if (In.bSwap && !Res->CycleEquip()) Say("SwapNone");
			if (In.bUse)
			{
				P.HP = P.MaxHP; P.Stamina = P.MaxStamina; P.Magic = P.MaxMagic; P.Heals = C.Class.HealCharges;
				P.bExhausted = false; Foes.clear(); P.LockId = 0;
				Wave = std::max(0, Wave - 1); WaveT = C.T.WaveDelay;
				Say("Rested");
			}
		}

		// Actions, from the buffer. Attacks can chain out of the end of their recovery.
		bool bCanAct = P.State == EPS::Free;
		if (P.State == EPS::Attack)
		{
			const FAttackNums& A = P.bHeavy ? C.Heavy : C.Light;
			bCanAct = P.T >= A.Length() - A.Recovery * (1 - C.T.ComboCancel);
		}
		if (P.Buffer != EAct::None)
		{
			if (bCanAct) { const EAct A = P.Buffer; P.Buffer = EAct::None; TryStart(A, In); }
			else if ((P.BufferT -= Dt) <= 0) P.Buffer = EAct::None;
		}

		P.bGuard = P.State == EPS::Free && In.bGuard && P.Stamina > 0;
		if (P.bExhausted && P.Stamina >= P.MaxStamina * C.T.ExhaustRecover) P.bExhausted = false;
		P.bSprinting = P.State == EPS::Free && In.bSprint && bMoving && !P.bGuard && !P.bExhausted;
		if (P.bSprinting)
		{
			P.SprintAge = 0;
			P.Stamina -= C.T.SprintStamina * (1 - N.StaminaSave) * Dt;
			P.StaminaWait = std::max(P.StaminaWait, .1f);
			if (P.Stamina <= 0) { P.Stamina = 0; P.bExhausted = true; Say("NoStamina"); }
		}
		else P.SprintAge += Dt;
		if (P.StaminaWait > 0) P.StaminaWait -= Dt;
		else P.Stamina = std::min(P.MaxStamina, P.Stamina + (P.bGuard ? C.T.StaminaRegenGuard : C.T.StaminaRegen) * Dt);

		// Held Breath charges while you stand still and keeps for a moment after you move
		P.BreathT = std::max(0.f, P.BreathT - Dt);
		if (Res->HasTechnique(Stillness) && P.State == EPS::Free && !bMoving)
		{
			P.StillT += Dt;
			if (P.StillT >= C.HeldBreath.ChargeTime) { if (P.BreathT <= 0) Say("BreathHeld"); P.BreathT = C.HeldBreath.KeepTime; }
		}
		else P.StillT = 0;
		if (!Res->HasTechnique(Stillness)) P.BreathT = 0;

		// Movement
		FV2 Want;
		if (P.State == EPS::Free && bMoving)
			Want = In.Move * ((P.bGuard ? C.T.GuardSpeed : P.bSprinting ? C.T.SprintSpeed : C.T.WalkSpeed) * (1 + N.SpeedBonus));
		const FV2 Diff = Want - P.Vel; const float MaxDv = C.T.Accel * Dt;
		P.Vel = Diff.Len() <= MaxDv ? Want : P.Vel + Diff.Norm() * MaxDv;
		P.Pos = P.Pos + P.Vel * Dt;
		if (P.State == EPS::Free)
		{
			if (Lock && !P.bSprinting) P.Face = TurnTo(P.Face, (Lock->Pos - P.Pos).Angle(), Rad(C.T.TurnRate) * Dt);
			else if (bMoving) P.Face = TurnTo(P.Face, In.Move.Angle(), Rad(C.T.TurnRate) * Dt);
		}

		switch (P.State)
		{
		case EPS::Attack:
		{
			const FAttackNums& A = P.bHeavy ? C.Heavy : C.Light;
			const float HitStart = A.WindUp + float(P.SweepsDone) * A.HitGap;
			if (P.T < A.WindUp)
			{
				if (Lock) P.Face = TurnTo(P.Face, (Lock->Pos - P.Pos).Angle(), Rad(C.T.TurnRate) * Dt);
				P.Pos = P.Pos + FV2::FromAngle(P.Face) * (A.Lunge / A.WindUp * Dt);
			}
			if (P.SweepsDone < A.Hits && P.T >= HitStart)
			{
				if (!P.bDone) { P.bDone = true; ++SweepId; P.Side = P.SweepsDone ? -P.Side : P.Side; Emit(EEv::Swing, P.Pos, FV2::FromAngle(P.Face), P.bHeavy ? 1.f : 0.f); }
				PlayerSweep(A, false);
				if (P.State == EPS::Attack && P.T >= HitStart + A.Active) { ++P.SweepsDone; P.bDone = false; }
			}
			if (P.T >= A.Length()) GoState(EPS::Free);
			break;
		}
		case EPS::Roll:
			P.Pos = P.Pos + P.MoveDir * (C.T.RollSpeed * Dt);
			if (P.T >= C.T.RollTime) { P.Vel = P.MoveDir * C.T.WalkSpeed; GoState(EPS::Free); }
			break;
		case EPS::Gone:
			P.Pos = P.Pos + P.MoveDir * (C.Gone.Distance / C.Gone.CastTime * Dt);
			// Coming out of the dash counts as sprinting, so it leads straight into a Wind attack.
			if (P.T >= C.Gone.CastTime) { P.SprintAge = 0; GoState(EPS::Free); }
			break;
		case EPS::Parry:
			if (P.T >= std::max(C.T.ParryTime, C.T.ParryStart + (P.bBreathParry ? ParryWindowNow() : 0.f))) { P.bBreathParry = false; GoState(EPS::Free); }
			break;
		case EPS::Reave:
			if (!P.bDone && P.T >= C.Reave.WindUp) { P.bDone = true; ++SweepId; Emit(EEv::Reave, P.Pos, {}, PlayerReach(C.Reave)); PlayerSweep(C.Reave, true); }
			if (P.T >= C.Reave.Length()) GoState(EPS::Free);
			break;
		case EPS::Heal:
			if (P.T >= C.T.HealTime) { --P.Heals; P.HP = std::min(P.MaxHP, P.HP + C.T.HealAmount); Emit(EEv::Heal, P.Pos); GoState(EPS::Free); }
			break;
		case EPS::Kindle:
			if (P.T >= C.Kindle.CastTime) { P.KindleT = C.Kindle.Duration; Emit(EEv::Kindle, P.Pos); GoState(EPS::Free); }
			break;
		case EPS::Stagger:
			if (P.T >= P.Stagger) GoState(EPS::Free);
			break;
		default: break;
		}
		StepBody(P, Dt);
	}

	void FSim::PlayerSweep(const FAttackNums& A, bool bReave)
	{
		const FRankNums N = Res->Passive();
		const bool bKindled = P.KindleT > 0 && !bReave && Res->IsActive(Fire);
		const bool bBig = bReave || P.bHeavy;
		bool bLanded = false;
		for (FFoe& F : Foes)
		{
			if (F.State == EFS::Dead || F.HitSweep == SweepId) continue;
			const FV2 To = F.Pos - P.Pos;
			if (To.Len() > PlayerReach(A) + F.Radius) continue;
			if (std::fabs(WrapAngle(To.Angle() - P.Face)) > Rad(A.HalfAngle)) continue;
			F.HitSweep = SweepId;
			const bool bFirst = !bLanded;
			bLanded = true;

			float Dmg = C.Class.Power * A.DamageMult;
			if (!bReave && P.bSprintAttack) Dmg *= C.T.SprintAttackMult;
			if (bKindled) Dmg *= C.Kindle.DamageMult;
			if (!bReave && (F.bParried || P.bBreathStrike))
			{
				Dmg *= C.T.RiposteMult + N.CounterBonus;
				if (!F.bParried) StaggerFoe(F, C.T.ParryStagger * .5f);
				F.bParried = false;
				P.bBreathStrike = false;	// one perfectly timed blow
			}
			if (!bReave && N.BurnPerSecond > 0)
			{
				F.BurnT = N.BurnTime;
				F.BurnRate = N.BurnPerSecond * (bKindled ? C.Kindle.BurnMult : 1.f);
			}
			const FV2 At = F.Pos;
			DamageFoe(F, Dmg, To.Norm(), A, bBig);
			if (bReave) { P.HP = std::min(P.MaxHP, P.HP + Dmg * C.T.ReaveLifesteal); continue; }
			if (bFirst && P.bHeavy && N.BurstRadius > 0)
			{
				// One explosion per sweep, centred on the first enemy struck. It hurts the others nearby.
				Emit(EEv::Burst, At, {}, N.BurstRadius);
				for (FFoe& O : Foes)
				{
					if (&O == &F || O.State == EFS::Dead || (O.Pos - At).Len() > N.BurstRadius + O.Radius) continue;
					O.BurnT = N.BurnTime; O.BurnRate = N.BurnPerSecond;
					DamageFoe(O, C.Class.Power * N.BurstDamage, (O.Pos - At).Norm(), A, false);
				}
			}
		}
		if (!bLanded) return;
		P.Freeze = A.FreezeFrames / C.T.FramesPerSecond;
		if (bReave) return;
		P.Knock = P.Knock - FV2::FromAngle(P.Face) * C.T.PlayerBounce;
		P.Magic = std::min(P.MaxMagic, P.Magic + C.T.MagicPerHit);
		if (P.bSprintAttack && !P.bSprintXP) { P.bSprintXP = true; Award(Wind); }
		if (P.bHeavy && !P.bHeavyXP) { P.bHeavyXP = true; Award(Fire); }
	}

	void FSim::StaggerFoe(FFoe& F, float Time)
	{
		if (F.State == EFS::Dead) return;
		if (F.State == EFS::Stagger && F.Stagger - F.T >= Time) return;
		F.State = EFS::Stagger; F.T = 0; F.Stagger = Time;
	}
	void FSim::DamageFoe(FFoe& F, float Damage, FV2 Dir, const FAttackNums& A, bool bBig)
	{
		F.HP -= Damage;
		F.Flash = C.T.FlashFrames / C.T.FramesPerSecond;
		F.Freeze = A.FreezeFrames / C.T.FramesPerSecond;
		F.Knock = Dir * A.Knockback;
		Emit(bBig ? EEv::HeavyHit : EEv::Hit, F.Pos, Dir, Damage, F.Id);
		if (F.HP <= 0) { KillFoe(F, Dir); return; }
		// A heavy blow breaks a wind-up, but not a swing already under way.
		if (A.StaggerTime > 0 && F.State != EFS::Active) StaggerFoe(F, A.StaggerTime);
	}
	void FSim::KillFoe(FFoe& F, FV2 Dir) { F.State = EFS::Dead; Emit(EEv::FoeDied, F.Pos, Dir, 0, F.Id); }

	// ---------- Enemy ----------
	bool FSim::TellVisible(const FFoe& F) const
	{
		if (F.State == EFS::WindUp || F.State == EFS::Active) return true;
		return F.State == EFS::Intent && C.Enemy.IntentTime - F.T <= Res->Passive().TellLead;
	}
	float FSim::TellFill(const FFoe& F) const
	{
		return F.State == EFS::Active ? 1.f : F.State == EFS::WindUp ? std::min(1.f, F.T / FoeAttack(F).WindUp) : 0.f;
	}

	void FSim::StepFoe(FFoe& F, float Dt)
	{
		F.T += Dt;
		F.Cooldown -= Dt;
		if (F.BurnT > 0)
		{
			F.BurnT -= Dt; F.HP -= F.BurnRate * Dt;
			if (F.HP <= 0) { KillFoe(F, {}); return; }
		}
		const FEnemyNums& E = C.Enemy;
		const FV2 To = P.Pos - F.Pos; const float D = To.Len();
		const float ToPlayer = To.Angle();
		switch (F.State)
		{
		case EFS::Approach:
		{
			F.Face = TurnTo(F.Face, ToPlayer, Rad(E.TurnRate) * Dt);
			int Busy = 0;
			for (const FFoe& O : Foes) if (&O != &F && (O.State == EFS::Intent || O.State == EFS::WindUp || O.State == EFS::Active)) ++Busy;
			const bool bTurn = F.Cooldown <= 0 && Busy < int(C.T.MaxAttackers) && P.State != EPS::Dead;
			const float Goal = bTurn ? E.AttackRange * .85f : E.HoldRange;
			if (D > Goal) F.Pos = F.Pos + To.Norm() * (E.Speed * Dt);
			else if (!bTurn)
			{
				const FV2 Side = FV2{ -To.Y, To.X }.Norm() * F.Strafe;
				F.Pos = F.Pos + (Side * .35f - To.Norm() * (D < Goal * .8f ? .5f : 0.f)) * (E.Speed * Dt);
			}
			if (bTurn && D <= E.AttackRange) { F.State = EFS::Intent; F.T = 0; F.bOverhead = Rand() < E.OverheadChance; }
			break;
		}
		case EFS::Intent:
			F.Face = TurnTo(F.Face, ToPlayer, Rad(E.TurnRate) * Dt);
			if (F.T >= E.IntentTime) { F.State = EFS::WindUp; F.T = 0; F.bHitDone = false; }
			break;
		case EFS::WindUp:
		{
			const FAttackNums& A = FoeAttack(F);
			F.Face = TurnTo(F.Face, ToPlayer, Rad(E.WindUpTurnRate) * Dt);
			if (F.T >= A.WindUp) { F.State = EFS::Active; F.T = 0; Emit(EEv::Swing, F.Pos, FV2::FromAngle(F.Face), 2, F.Id); }
			break;
		}
		case EFS::Active:
		{
			const FAttackNums& A = FoeAttack(F);
			if (D > F.Radius + P.Radius) F.Pos = F.Pos + FV2::FromAngle(F.Face) * (A.Lunge / A.Active * Dt);
			if (!F.bHitDone) FoeStrike(F);
			if (F.State == EFS::Active && F.T >= A.Active) { F.State = EFS::Recover; F.T = 0; }
			break;
		}
		case EFS::Recover:
			if (F.T >= FoeAttack(F).Recovery)
			{
				F.State = EFS::Approach; F.T = 0; F.Strafe = Rand() < .5f ? -1.f : 1.f;
				F.Cooldown = E.CooldownMin + (E.CooldownMax - E.CooldownMin) * Rand();
			}
			break;
		case EFS::Stagger:
			if (F.T >= F.Stagger) { F.State = EFS::Approach; F.T = 0; F.bParried = false; F.Cooldown = std::max(F.Cooldown, E.CooldownMin); }
			break;
		default: break;
		}
		StepBody(F, Dt);
	}

	void FSim::FoeStrike(FFoe& F)
	{
		if (P.State == EPS::Dead) return;
		const FAttackNums& A = FoeAttack(F);
		const FV2 To = P.Pos - F.Pos;
		if (To.Len() > A.Reach + P.Radius || std::fabs(WrapAngle(To.Angle() - F.Face)) > Rad(A.HalfAngle)) return;
		if (PlayerSafe())
		{
			if (P.State == EPS::Roll || P.State == EPS::Gone) { F.bHitDone = true; Emit(EEv::Dodged, P.Pos); }
			return;
		}
		F.bHitDone = true;
		const float Front = std::fabs(WrapAngle((To * -1.f).Angle() - P.Face));
		const FV2 Dir = To.Norm();

		if (A.bParryable && P.State == EPS::Parry && P.T >= C.T.ParryStart && P.T <= C.T.ParryStart + ParryWindowNow() && Front < Rad(C.T.GuardHalfAngle))
		{
			F.State = EFS::Approach;
			StaggerFoe(F, C.T.ParryStagger);
			F.bParried = true;
			F.Knock = Dir * (-A.Knockback * .5f);
			P.Freeze = F.Freeze = C.Heavy.FreezeFrames / C.T.FramesPerSecond;
			F.Flash = C.T.FlashFrames / C.T.FramesPerSecond;
			P.bBreathParry = false;
			GoState(EPS::Free);	// free at once, so the counter comes straight out
			Emit(EEv::Parry, (P.Pos + F.Pos) * .5f, Dir * -1.f, 0, F.Id);
			Award(Stillness);
			return;
		}
		float Damage = C.Enemy.Damage * A.DamageMult;
		P.Knock = Dir * A.Knockback;
		P.Freeze = F.Freeze = A.FreezeFrames / C.T.FramesPerSecond;
		if (P.bGuard && Front < Rad(C.T.GuardHalfAngle))
		{
			P.Stamina -= Damage * C.T.GuardStaminaPerDamage;
			P.StaminaWait = C.T.StaminaDelay;
			Damage *= 1 - C.T.GuardBlock;
			if (P.Stamina <= 0)
			{
				P.Stamina = 0; P.bExhausted = true; P.bGuard = false; P.Stagger = C.T.GuardBreakStagger;
				GoState(EPS::Stagger);
				Emit(EEv::GuardBreak, P.Pos, Dir);
			}
			else Emit(EEv::Block, (P.Pos + F.Pos) * .5f, Dir);
		}
		else
		{
			P.Stagger = C.T.HitStagger; P.bBreathParry = false; P.StillT = P.BreathT = 0;
			GoState(EPS::Stagger);
			Emit(EEv::Hurt, P.Pos, Dir, Damage);
		}
		P.Flash = C.T.FlashFrames / C.T.FramesPerSecond;
		P.Safe = C.T.HitSafeTime;
		P.HP -= Damage;
		if (P.HP <= 0) { P.HP = 0; P.LockId = 0; GoState(EPS::Dead); Emit(EEv::PlayerDied, P.Pos, Dir); }
	}
}
