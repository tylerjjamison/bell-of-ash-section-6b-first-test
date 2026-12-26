#include "BoaTesters.h"
#include <algorithm>
#include <cmath>

namespace Boa
{
	void FNotes::Add(const FNotes& O)
	{
		for (const auto& [Key, B] : O.Blows) { FBlow& M = Blows[Key]; M.Seen += B.Seen; M.Hurt += B.Hurt; M.Blocked += B.Blocked; M.Parried += B.Parried; M.Damage += B.Damage; }
		for (const auto& [Key, N] : O.KilledBy) KilledBy[Key] += N;
		DamageDone += O.DamageDone; MagicDone += O.MagicDone; TiredTime += O.TiredTime; Time += O.Time; Heals += O.Heals; Rolls += O.Rolls; Hushes += O.Hushes;
	}
	double FTester::Rand() { Seed_ = unsigned((static_cast<unsigned long long>(Seed_) * 48271ull) % 2147483647ull); return double(Seed_) / 2147483647.0; }
	double FTester::Wobble() { return (Rand() + Rand() + Rand() + Rand() - 2) * 1.73; }
	double FTester::Skill() const { return 1 - Who.Learns * (1 - std::exp(-Deaths / 6.0)); }
	void FTester::Begin(const FPersona& InWho, unsigned Seed) { *this = FTester(); Who = InWho; Seed_ = Seed % 2147483646u + 1; }

	// A new blow has started. Decide how to meet it, late and imperfectly.
	void FTester::Meet(FSim& S)
	{
		const FStrike& K = *S.Strike(); const double Sk = Skill();
		Now_ = K.Name; ++Notes.Blows[Now_].Seen; Answer = EAnswer::None; Side = Rand() < .5 ? 1 : -1;
		if (Rand() < Who.Miss * Sk) return;							// did not notice, or froze
		// Held-back blows fool people who have not learned them yet
		const bool bFooled = S.B.Held > 0 && Rand() < .7 * Sk;
		const double HitsAt = S.Now + S.StrikeWindUp() - S.B.T - (bFooled ? S.B.Held : 0);
		bTryAgain = bFooled; TrueHit = S.Now + S.StrikeWindUp() - S.B.T;
		Answer = K.bParryable && Rand() < Who.Parry ? EAnswer::Parry : EAnswer::Roll;
		const double Early = Answer == EAnswer::Parry ? S.ParryWindow() * .5 : S.C.T.RollSafeFrom + .07;
		AnswerAt = std::max(S.Now + Who.Reaction * (.75 + .25 * Sk) + std::fabs(Wobble()) * .04, HitsAt - Early + Wobble() * Who.Timing * Sk);
		// Roll past the boss's side, or clear out of a circle
		const double A = std::atan2(S.P.Y - S.B.Y, S.P.X - S.B.X);
		RollWay = K.Shape == EShape::Leap || K.Shape == EShape::Circle ? A + Side * .7 : A + Side * 1.9;
	}
	double FTester::NextRing(const FSim& S, double& FromX, double& FromY) const
	{
		const FPlayer& P = S.P; const FBoss& B = S.B; double Best = -1;
		const auto Try = [&](double T, double X, double Y) { if (T > -.03 && (Best < 0 || T < Best)) { Best = std::max(0.0, T); FromX = X; FromY = Y; } };
		for (const FWave& V : S.Waves) if (!V.bHit) Try(V.Wait + (std::fabs(std::hypot(P.X - V.X, P.Y - V.Y) - V.R) - S.C.T.WaveWidth) / V.Speed * (std::hypot(P.X - V.X, P.Y - V.Y) > V.R ? 1 : -9), V.X, V.Y);
		const double Travel = std::max(0.0, std::hypot(P.X - B.X, P.Y - B.Y) - S.C.T.BossRadius - S.C.T.WaveWidth) / S.C.T.WaveSpeed;
		if (B.State == EBoss::Toll && S.Tolls(B.Did) >= 0) Try(S.Tolls(B.Did) - B.T + Travel, B.X, B.Y);
		if (S.C.Foe == EFoe::Oracle && B.State == EBoss::Shift && !B.Did) Try(S.C.T.OracleShiftAt - B.T + Travel, B.X, B.Y);
		if (S.C.Foe == EFoe::Ossric && B.State == EBoss::Shift && B.Did < 2) Try((B.Did ? 1.35 : .7) - B.T + Travel, B.X, B.Y);
		if (const FStrike* K = S.Strike()) if (K->BellPhase > 0 && B.Phase >= K->BellPhase && !B.bEnded && B.T >= S.StrikeWindUp()) Try(S.StrikeWindUp() + K->Active - B.T + Travel, B.X, B.Y);
		return Best;
	}
	// Would a sensible person cast this now, from here?
	bool FTester::WorthCasting(const FSim& S, double D) const
	{
		const FPlayer& P = S.P; const auto Uses = [&](EPrinciple Which) { return S.Uses(S.Chosen, Which); };
		const double Radius = S.C.T.BossRadius; double Far = 380;
		if (S.Chosen == EArt::Sign)
		{
			const FSign& K = S.C.Signs[size_t(S.Signed)]; if (K.Blood > 0 && P.HP < K.Blood * 2.5 + S.MaxHP() * .3) return false;
			switch (K.Kind)
			{
			case EKind::Ward: return P.Ward <= 0 && D < 300;
			case EKind::Fury: return P.Fury <= 0 && D < 260;
			case EKind::Pool: return S.Wells.empty() && (K.Damage > 0 ? D < K.Width + Radius * .3 : P.HP < S.MaxHP() * .7);
			case EKind::Dash: return D < K.Speed * K.Time + Radius;
			case EKind::Rain: return D < 420;
			case EKind::Bolt: return D < K.Reach * .7;
			default: return D < K.Reach + Radius - 12;
			}
		}
		if (Uses(EPrinciple::Stillness)) { if (P.Breath > 0) return false; Far = 220; }
		if (Uses(EPrinciple::Wind)) Far = std::min(Far, 260.0);
		const double Dash = Uses(EPrinciple::Wind) ? 1e9 : 0;	// a gale carries you in first
		if (Uses(EPrinciple::Fire)) Far = std::min(Far, 300.0);
		if (Uses(EPrinciple::Essentialism)) { if (P.Stamina <= 0) return false; Far = std::min(Far, 300.0); }
		if (Uses(EPrinciple::Anger)) { if (P.HP < S.C.T.RageCost * 2.2) return false; Far = std::min(Far, std::max(Dash, S.C.T.RageReach + Radius - 20)); }
		if (Uses(EPrinciple::Cold)) Far = std::min(Far, std::max(Dash, S.C.T.RimeReach + Radius - 20));
		if (Uses(EPrinciple::Water)) { if (P.HP > S.MaxHP() * .75 || !S.Wells.empty()) return false; }
		return D < Far;
	}
	bool FTester::Flee(FSim& S)
	{
		const FPlayer& P = S.P; const double Sk = Skill(), Body = S.C.T.BodyRadius; double AwayX = 0, AwayY = 0;
		const auto From = [&](double X, double Y, double R) { const double D = std::max(1.0, std::hypot(P.X - X, P.Y - Y)); if (D < R) { AwayX += (P.X - X) / D * (R - D); AwayY += (P.Y - Y) / D * (R - D); } return D < R; };
		for (const FFire& F : S.Fires) From(F.X, F.Y, F.R + Body);
		for (const FBomb& M : S.Bombs)
		{
			if (M.T < Who.Reaction * (.75 + .25 * Sk)) continue;	// not seen yet
			if (From(M.TX, M.TY, S.C.T.VesnaBombRadius + Body) && M.Time - M.T < S.C.T.RollSafeFrom + .05 && P.State == EPlayer::Idle && P.Stamina > 0) { S.MoveX = AwayX; S.MoveY = AwayY; S.Press(EAct::Roll); ++Notes.Rolls; return true; }
		}
		// Corvane: get off the marked floor, out of the scythe's way and off the spot he is coming up under
		const double Seen = Who.Reaction * (.75 + .25 * Sk), Late = S.C.T.RollSafeFrom + .05; bool bRoll = false; const auto Hurry = [&](double Left) { bRoll |= Left < Late && Left > 0; };
		for (const FBone& N : S.Bones) if (!N.bUp && !N.bSpent && N.T >= Seen && From(N.X, N.Y, N.R + Body)) Hurry(N.Warn - N.T);
		if (S.Scythe.bOut && S.Scythe.T > Seen * .5 && From(S.Scythe.X, S.Scythe.Y, S.C.T.CorvaneScytheRadius + Body + 45)) bRoll |= S.Scythe.Leg != (S.Scythe.T < S.C.T.CorvaneScytheOut ? 1 : 2);
		if (S.B.State == EBoss::Bury && S.B.bUnder && From(S.B.X, S.B.Y, S.C.T.CorvaneBuryRadius + 40)) Hurry(S.C.T.CorvaneBuryRise - (S.B.T - S.C.T.CorvaneSink - S.B.Blinks * S.C.T.CorvaneBuryEvery));
		// The Oracle: his sunshots come straight at you
		for (const FBolt& M : S.Bolts) { const double DX = P.X - M.X, DY = P.Y - M.Y, V = std::hypot(M.VX, M.VY), Along = (DX * M.VX + DY * M.VY) / V; if (Along > 0 && std::fabs(DX * M.VY - DY * M.VX) / V < Body + 8) { if (Along / V < Late) { AwayX -= M.VY; AwayY += M.VX; } Hurry(Along / V); } }
		if (!bRoll) bWary = false; else if (!bWary) { bWary = true; bSlow = Rand() < Who.Miss * Sk; }	// now and then a person freezes
		if (bRoll && !bSlow && P.State == EPlayer::Idle && P.Stamina > 0) { S.MoveX = AwayX; S.MoveY = AwayY; S.Press(EAct::Roll); ++Notes.Rolls; return true; }
		for (const FGrave& G : S.Graves)
		{
			if (G.T < S.C.T.CorvaneGraveWait || !From(G.X, G.Y, 70)) continue;
			if (std::hypot(P.X - G.X, P.Y - G.Y) < S.C.Light[0].Reach && P.State == EPlayer::Idle && P.Stamina > Who.Reserve && Rand() < .15) { if (S.bLock) S.ToggleLock(); S.MoveX = G.X - P.X; S.MoveY = G.Y - P.Y; S.Press(EAct::Light); return true; }
		}
		const double L = std::hypot(AwayX, AwayY); if (L > .5) { S.MoveX = AwayX / L; S.MoveY = AwayY / L; }
		return false;
	}
	void FTester::Play(FSim& S)
	{
		const FPlayer& P = S.P; const FBoss& B = S.B; const double Sk = Skill();
		// The clock starts again with each fight, so forget times noted in the last one
		if (S.Now < LastNow) { AnswerAt = LetGoAt = ThinkAt = TrueHit = RingBusy = 0; Answer = EAnswer::None; bHolding = bTryAgain = false; }
		LastNow = S.Now;
		if (P.State == EPlayer::Dead || !B.bAlive) { S.MoveX = S.MoveY = 0; S.Guard(false); S.Dodge(false); bHolding = false; Answer = EAnswer::None; return; }
		if (S.Stop > 0) return;
		const double DX = B.X - P.X, DY = B.Y - P.Y, D = std::hypot(DX, DY), A = std::atan2(DY, DX);
		if (B.bActive && !S.bLock) S.ToggleLock();
		S.Dodge(false);

		const FStrike* K = S.Strike();
		if (K && (SeenState != B.State || SeenIndex != B.Index || B.T < SeenT)) Meet(S);
		if (!K && !bHolding) { Answer = EAnswer::None; bTryAgain = false; }
		if (B.State == EBoss::Bait && SeenState != EBoss::Bait) bTempted = Rand() < Sk * (.25 + Who.Nerve * .7);	// a raised guard looks like any other pause at first
		if (B.State == EBoss::Flood && SeenState != EBoss::Flood) bWary = Rand() < std::min(.9, Who.Miss * 2.5) * Sk;	// some do not see at once where to go
		SeenState = B.State; SeenIndex = B.Index; SeenT = B.T;

		// Walk to the distance this person likes, then circle
		const double Want = Who.Distance, Turn = D > Want + 25 ? .15 * Side : D < Want - 25 ? 2.4 * Side : 1.5 * Side;
		S.MoveX = B.bActive ? std::cos(A + Turn) : 1; S.MoveY = B.bActive ? std::sin(A + Turn) : 0;

		if (B.State == EBoss::Flood)
		{
			S.Guard(false); bHolding = false; Answer = EAnswer::None;
			if (P.Inside > 0) { if (Rand() < .12) S.Press(EAct::Light); return; }
			if (B.T > .5 + Who.Reaction + (bWary ? 2.2 : 0)) { S.MoveX = std::cos(A); S.MoveY = std::sin(A); if (D > 190 && P.State == EPlayer::Idle && P.Stamina > 30 && Rand() < .04) S.Press(EAct::Roll); }
			return;
		}
		if (Flee(S)) return;
		if (Answer == EAnswer::Parry && S.Now >= AnswerAt) { S.Guard(true); bHolding = true; Answer = EAnswer::None; LetGoAt = S.Now + .3 + Rand() * .15; }
		if (bHolding) { if (S.Now < LetGoAt) return; S.Guard(false); bHolding = false; }
		if (Answer == EAnswer::Roll && S.Now >= AnswerAt)
		{
			S.MoveX = std::cos(RollWay); S.MoveY = std::sin(RollWay);
			S.Press(EAct::Roll); Answer = EAnswer::None; ++Notes.Rolls;
			// Rolled too soon? Try again if there is time
			if (bTryAgain && TrueHit - S.Now > .4) { Answer = EAnswer::Roll; AnswerAt = TrueHit - S.C.T.RollSafeFrom - .07 + Wobble() * Who.Timing * Sk; }
			bTryAgain = false;
			return;
		}
		// The bell's rings have to be rolled through. People hear the rhythm, so they can be ready for one.
		double RX = B.X, RY = B.Y; const double Ring = NextRing(S, RX, RY);
		if (RingKey != Rings) { RingKey = Rings; RingWobble = Wobble() * Who.Timing * Sk; if (Rand() < Who.Miss * Sk) RingBusy = S.Now + std::max(0.0, Ring) + .15; }
		if (S.Now >= RingBusy && Ring >= 0 && Ring < S.C.T.RollSafeFrom + .06 + RingWobble)
		{
			const double To = std::atan2(RY - P.Y, RX - P.X); S.MoveX = std::cos(To); S.MoveY = std::sin(To);
			S.Press(EAct::Roll); ++Notes.Rolls; RingBusy = S.Now + .3; return;
		}
		S.HoldHeavy(P.State == EPlayer::Heavy && !K && (B.State == EBoss::Broken || B.State == EBoss::Reel || (B.State == EBoss::Rest && B.T < B.Rest * .8)));
		if (S.Now < ThinkAt || B.bUnder) return;
		ThinkAt = S.Now + .06 + Rand() * .14;

		const bool bOpen = B.State == EBoss::Rest || B.State == EBoss::Await || B.State == EBoss::Choir || B.State == EBoss::Inhale || B.State == EBoss::Fizz || B.State == EBoss::Reel || B.State == EBoss::Broken || B.State == EBoss::Relight, bStriking = K != nullptr;
		const double Reach = S.C.Light[0].Reach + S.C.T.BossRadius;
		if (P.State != EPlayer::Idle && P.State != EPlayer::Light && P.State != EPlayer::Heavy) return;
		if (P.HP < S.MaxHP() * Who.HealAt && P.Flasks > 0 && P.State == EPlayer::Idle && (bOpen || (!bStriking && D > 150) || Rand() < .04 + .12 * Who.Miss)) { S.Press(EAct::Flask); ++Notes.Heals; return; }
		if (B.State == EBoss::Toll && !B.Did && D < S.C.Heavy.Reach + S.C.T.BossRadius && Rand() < Who.Hush * (2 - Sk) * .5) { S.Press(EAct::Heavy); return; }
		// A fighter who can charge holds the blow for as long as the opening looks safe
		if (S.C.bBook && P.State == EPlayer::Idle && Rand() < .3) { const std::vector<FSpell> Book = S.Book(); if (Book.size() > 1) { const FSpell One = Book[std::min(Book.size() - 1, size_t(Rand() * double(Book.size())))]; if (S.CanCast(One)) S.Pick(One); } }
		if (P.State == EPlayer::Idle && P.Focus >= S.ArtCost() && Rand() < Who.Magic * .35 && WorthCasting(S, D) && (!bStriking || S.Uses(S.Chosen, EPrinciple::Wind))) { S.Press(EAct::Magic); return; }
		if (P.State == EPlayer::Idle && D > 170 && P.Focus >= S.C.T.ShotCost && !bStriking && Rand() < Who.Shoot * .3) { S.Press(EAct::Shot); return; }
		if (B.State == EBoss::Bait && !bTempted) return;
		if (D > Reach + 25 && bOpen && P.Stamina > Who.Reserve) { S.MoveX = std::cos(A); S.MoveY = std::sin(A); ThinkAt = 0; return; }	// close in on an opening
		if (D > Reach) return;
		if (P.State == EPlayer::Idle) Swings = 0;
		if (P.Stamina <= Who.Reserve || Swings >= Who.Chain) return;
		if (bOpen || P.Breath > 0 || P.Riposte > 0 || P.Slip > 0 || Rand() < Who.Nerve * (bStriking ? .5 : .8)) 
		{
			bool bHeavy = Rand() < (S.C.Trait == ETrait::Charge && bOpen ? .75 : S.C.Trait == ETrait::Gorge && P.Gorge > 25 ? .8 : Who.Heavy);
			if (S.C.Foe == EFoe::Oracle && B.Eaten == (bHeavy ? HeavyFood : LightFood) && Rand() > .8 * Sk) bHeavy = !bHeavy;	// use what he has not eaten
			++Swings; S.Press(bHeavy ? EAct::Heavy : EAct::Light);
		}
	}
	void FTester::Watch(FSim& S)
	{
		if (S.B.bActive && S.B.bAlive && S.P.State != EPlayer::Dead) { Notes.Time += Step; if (S.P.Stamina <= 0) Notes.TiredTime += Step; }
		bool bScalded = false, bLamp = false; const FBoss& B_ = S.B;
		for (const FEvent& E : S.Events)
		{
			// Rings hit between blows, or while the next one is still being raised
			const FStrike* K = S.Strike();
			bool bRing = false; for (const FWave& V : S.Waves) bRing |= V.bHit && std::fabs(std::hypot(S.P.X - V.X, S.P.Y - V.Y) - V.R) < S.C.T.WaveWidth + 12;
			if (E.Kind == EEvent::Lob) ++Notes.Blows["Thrown lamp"].Seen;
			if (E.Kind == EEvent::Burned) { FBlow& B = Notes.Blows[*S.Cause ? S.Cause : "Fire"]; ++B.Seen; ++B.Hurt; B.Damage += std::max(0.0, HealthWas - S.P.HP); bScalded = true; }
			bLamp |= E.Kind == EEvent::Bomb;
			if (E.Kind == EEvent::Baited) { FBlow& B = Notes.Blows["Raised guard"]; ++B.Seen; ++B.Hurt; }
			if (E.Kind == EEvent::Hurl) ++Notes.Blows["Thrown scythe"].Seen;
			if (E.Kind == EEvent::Choir) Notes.Blows["Grave light"].Seen += int(S.Graves.size());
			if (E.Kind == EEvent::Course) ++Notes.Blows[B_.Serving == int(EPrinciple::Heat) ? "Sunshot" : B_.Serving == int(EPrinciple::Cold) ? "Bones" : "Your spell"].Seen;
			if (E.Kind == EEvent::Emerge) ++Notes.Blows["From below"].Seen;
			if (E.Kind == EEvent::Plant || E.Kind == EEvent::Requiem) ++Notes.Blows["Bones"].Seen;
			const std::string From = *S.Cause ? S.Cause : bScalded ? "Fire" : bLamp ? "Thrown lamp" : !bRing && K && S.B.T >= S.StrikeWindUp() - Step ? K->Name : "Bell ring";
			if (E.Kind == EEvent::Hurt || E.Kind == EEvent::GuardBreak) { FBlow& B = Notes.Blows[From]; ++B.Hurt; B.Damage += std::max(0.0, HealthWas - S.P.HP); }
			else if (E.Kind == EEvent::Block && S.P.State == EPlayer::Block) ++Notes.Blows[From].Blocked;
			else if (E.Kind == EEvent::Parry) ++Notes.Blows[Now_].Parried;
			else if (E.Kind == EEvent::Hush) ++Notes.Hushes;
			else if (E.Kind == EEvent::Toll) { ++Rings; ++Notes.Blows["Bell ring"].Seen; }
			else if (E.Kind == EEvent::Died) { ++Notes.KilledBy[From]; ++Deaths; }
			else if (E.Kind == EEvent::Hit) { const double Done = std::max(0.0, BossWas - S.B.HP); Notes.DamageDone += Done; if (S.P.State == EPlayer::Cast || !(S.P.State == EPlayer::Light || S.P.State == EPlayer::Heavy)) Notes.MagicDone += Done; }
		}
		HealthWas = S.P.HP; BossWas = S.B.HP;
	}
}
