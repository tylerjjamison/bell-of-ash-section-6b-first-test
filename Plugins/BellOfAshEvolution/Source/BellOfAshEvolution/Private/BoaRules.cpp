#include "BoaRules.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <sstream>

namespace Boa
{
	static double Wrap(double A) { return std::atan2(std::sin(A), std::cos(A)); }
	static double TurnTo(double A, double To, double Most) { const double D = Wrap(To - A); return A + std::max(-Most, std::min(Most, D)); }
	static double Len(double X, double Y) { return std::hypot(X, Y); }
	double AngleBetween(double From, double To) { return Wrap(To - From); }

	bool FTuning::Set(const std::string& Key, double Value)
	{
#define X(Name) if (Key == #Name) { Name = Value; return true; }
		BOA_TUNING(X)
#undef X
		return false;
	}
	std::vector<std::string> FTuning::Names()
	{
		std::vector<std::string> Out;
#define X(Name) Out.push_back(#Name);
		BOA_TUNING(X)
#undef X
		return Out;
	}
	bool SetAll(FTuning& T, const std::string& Pairs)
	{
		std::istringstream In(Pairs); std::string One; bool bOk = true;
		while (In >> One) { const size_t Cut = One.find('='); bOk &= Cut != std::string::npos && T.Set(One.substr(0, Cut), std::strtod(One.c_str() + Cut + 1, nullptr)); }
		return bOk;
	}
	bool Remember(FConfig& C, const std::string& Changes)
	{
		std::istringstream In(Changes); std::string One; bool bOk = true;
		while (In >> One)
		{
			const size_t Cut = One.find_first_of("*+"); if (Cut == std::string::npos) { bOk = false; continue; }
			const std::string Key = One.substr(0, Cut); const double By = std::strtod(One.c_str() + Cut + 1, nullptr); const bool bTimes = One[Cut] == '*'; bool bFound = false;
			const auto On = [&](const char* Name, double& V) { if (Key == Name) { V = bTimes ? V * By : V + By; bFound = true; } };
			On("Vigor", C.Vigor); On("Endurance", C.Endurance); On("Strength", C.Strength); On("Intelligence", C.Intelligence); On("Luck", C.Luck); On("Faith", C.Faith); On("Stillness", C.Still);
#define X(Name) On(#Name, C.T.Name);
			BOA_TUNING(X)
#undef X
			bOk &= bFound;
		}
		return bOk;
	}
	bool FindDeed(const std::string& Memory, EBoss& Out)
	{
		static const std::pair<const char*, EBoss> Deeds[] = { { "toll", EBoss::Toll }, { "bait", EBoss::Bait }, { "hop", EBoss::Hop }, { "throw", EBoss::Throw }, { "blink", EBoss::Blink },
			{ "requiem", EBoss::Requiem }, { "choir", EBoss::Choir }, { "bury", EBoss::Bury }, { "inhale", EBoss::Inhale }, { "serve", EBoss::Serve } };
		for (const auto& [Name, Deed] : Deeds) if (Memory == Name) { Out = Deed; return true; }
		return false;
	}
	bool FindFoe(const std::string& Name, EFoe& Out)
	{
		static const std::pair<const char*, EFoe> Foes[] = { { "Ossric", EFoe::Ossric }, { "Vesna", EFoe::Vesna }, { "Corvane", EFoe::Corvane }, { "Jailer", EFoe::Jailer }, { "Glutton", EFoe::Oracle } };
		for (const auto& [Known, Foe] : Foes) if (Name == Known) { Out = Foe; return true; }
		return false;
	}
	bool FindManner(const std::string& Name, EManner& Out)
	{
		static const char* const Names[] = { "Walks", "Lies", "Shield", "Lantern", "Waits" };
		for (int I = 0; I < 5; ++I) if (Name == Names[I]) { Out = EManner(I); return true; }
		return false;
	}
	bool FindSpell(const std::string& Name, ESpell& Out)
	{
		static const std::pair<const char*, ESpell> Spells[] = { { "", ESpell::None }, { "Bones", ESpell::Bones }, { "Scythe", ESpell::Scythe }, { "Course", ESpell::Course } };
		for (const auto& [Known, Spell] : Spells) if (Name == Known) { Out = Spell; return true; }
		return false;
	}
	bool FindKind(const std::string& Name, EKind& Out)
	{
		static const char* const Names[] = { "Line", "Bolt", "Burst", "Rain", "Dash", "Pool", "Cut", "Ward", "Fury", "Hook", "Leap", "Spin", "Flurry", "Stance", "Behind" };
		for (int I = 0; I < 15; ++I) if (Name == Names[I]) { Out = EKind(I); return true; }
		return false;
	}
	bool FindTrait(const std::string& Name, ETrait& Out)
	{
		static const char* const Names[] = { "", "Gorge", "Blink", "Bones", "Counter", "Undying", "Charge", "Glass", "Blood", "Echo", "Pack", "Borrowed" };
		for (int I = 0; I < 12; ++I) if (Name == Names[I]) { Out = ETrait(I); return true; }
		return false;
	}
	const char* FoodName(int Food) { return Food == LightFood ? "Light" : Food == HeavyFood ? "Heavy" : Food >= 0 && Food < Powers ? PowerName(static_cast<EPrinciple>(Food)) : ""; }
	int FConfig::FindStrike(const std::string& Name) const
	{
		for (size_t I = 0; I < Strikes.size(); ++I) if (Strikes[I].Name == Name) return int(I);
		return -1;
	}

	static const char* const PowerNames[Powers] = { "Fire", "Heat", "Anger", "Wind", "Water", "Cold", "Stillness", "Essentialism" };
	const char* PowerName(EPrinciple Power) { return PowerNames[int(Power)]; }
	bool FindSurface(const std::string& Name, ESurface& Out)
	{
		static const char* const Names[] = { "Stone", "Wet", "Bone", "Bronze", "Cloth" };
		for (int I = 0; I < 5; ++I) if (Name == Names[I]) { Out = ESurface(I); return true; }
		return false;
	}
	bool FindPower(const std::string& Name, EPrinciple& Out)
	{
		for (int I = 0; I < Powers; ++I) if (Name == PowerNames[I]) { Out = EPrinciple(I); return true; }
		return false;
	}
	std::vector<EPrinciple> FindPowers(const std::string& Names)
	{
		std::vector<EPrinciple> Out; std::istringstream In(Names); std::string Word; EPrinciple Which;
		while (In >> Word) if (FindPower(Word, Which)) Out.push_back(Which);
		return Out;
	}
	int RingGap(EPrinciple A, EPrinciple B) { const int D = std::abs(int(A) - int(B)); return std::min(D, Powers - D); }

	// ---------- Powers and evolutions ----------
	double FSim::Power(EPrinciple Which) const
	{
		const double Gaps[] = { 1, C.T.PowerGap1, C.T.PowerGap2, C.T.PowerGap3, C.T.PowerGap4 };
		double E = Gaps[RingGap(C.Principle, Which)]; int N = Which == C.Principle ? 1 : 0;
		for (const FEvolution& V : C.Path) if (V.Power == Which) { ++N; if (V.bVow) E = std::max(E, 1.0); if (V.bGift) E += C.T.PowerGift; }
		return E + std::max(0, N - 1) * C.T.PowerDeepen;
	}
	double FSim::Peek(EPrinciple Which, bool bVow) const
	{
		FSim After; After.GiftOf = GiftOf; After.C.T = C.T; After.C.Principle = C.Principle; After.C.Path = C.Path;
		After.C.Path.push_back({ Which, bVow, bBossGift && Which == GiftOf });
		return After.Power(Which);
	}
	int FSim::MaxFlasks() const
	{
		int N = C.Level.Flasks; for (const FEvolution& V : C.Path) N -= V.bVow ? 1 : 0;
		return std::max(1, N + FlasksFound);
	}
	bool FSim::Evolve(EPrinciple Which, bool bVow)
	{
		if (!NearLantern() || !MayEvolve(Which) || (bVow && !MayVow(Which))) return false;
		C.Path.push_back({ Which, bVow, bBossGift && Which == GiftOf });
		--Points; bBossGift = false; Chosen = EArt::Fused; bTaken = false; P.Flasks = MaxFlasks();
		Say(EEvent::Evolved, P.X, P.Y);
		return true;
	}
	void FSim::Forget() { Points += Stage(); C.Path.clear(); Chosen = EArt::Own; Free = C.Principle; if (C.bBook) OpenBook(); bTaken = false; P.Flasks = MaxFlasks(); }
	std::vector<EArt> FSim::Arts() const
	{
		if (Stage() == 0) return { EArt::Own };
		if (Second() == C.Principle) return { EArt::Fused, EArt::Own };
		return { EArt::Fused, EArt::Own, EArt::Second };
	}
	EArt FSim::Next() const
	{
		const std::vector<EArt> All = Arts(); const auto At = std::find(All.begin(), All.end(), Chosen);
		return At == All.end() || At + 1 == All.end() ? All[0] : *(At + 1);
	}
	std::vector<EPrinciple> FSim::Parts(EArt Art) const
	{
		if (Art == EArt::Own) return { C.Principle };
		if (Art == EArt::Free) return { Free };
		if (Art == EArt::Sign) return { P.Sign >= 0 && size_t(P.Sign) < C.Signs.size() ? C.Signs[size_t(P.Sign)].Power : C.Principle };
		if (Art == EArt::Second || Second() == C.Principle) return { Second() };
		return { C.Principle, Second() };
	}
	bool FSim::Uses(EArt Art, EPrinciple Which) const { if (Art == EArt::Sign) return false; return Art == EArt::Free ? Which == Free : (Art != EArt::Second && Which == C.Principle) || (Art != EArt::Own && Which == Second()); }
	std::vector<FSpell> FSim::Book() const
	{
		std::vector<FSpell> All;
		if (!C.bBook) { for (EArt Art : Arts()) All.push_back({ Art, Art == EArt::Own ? C.Principle : Second() }); return All; }
		for (size_t I = 0; I < C.Signs.size(); ++I) if (int(I) != C.WeaponArt) All.push_back({ EArt::Sign, C.Signs[I].Power, int(I) });
		// The King holds all eight until he picks a path, then only the ones he picked
		for (EPrinciple Which : C.Spells) if (C.Trait != ETrait::Undying || Stage() == 0 || Has(Which)) All.push_back({ EArt::Free, Which });
		if (C.Spells.empty() && All.empty()) for (int I = 0; I < Powers; ++I) All.push_back({ EArt::Free, EPrinciple((int(C.Principle) + I) % Powers) });
		if (Stage() > 0) All.push_back({ EArt::Fused, Second() });	// last, so the other keys never move
		// A third power does not fuse. It comes with its own spell
		for (const FEvolution& V : C.Path) if (V.Power != C.Principle && V.Power != Second() && std::none_of(All.begin(), All.end(), [&](const FSpell& O) { return O.Art == EArt::Free && O.Which == V.Power; })) All.push_back({ EArt::Free, V.Power });
		return All;
	}
	void FSim::Pick(FSpell Spell) { Taken = Spell; bTaken = true; if (P.State != EPlayer::Cast) TakeUp(); }
	void FSim::PickNext()
	{
		const std::vector<FSpell> All = Book(); const FSpell Mine = Held(); size_t At = 0;
		for (size_t I = 0; I < All.size(); ++I) if (All[I].Art == Mine.Art && (Mine.Art != EArt::Free || All[I].Which == Mine.Which) && (Mine.Art != EArt::Sign || All[I].Sign == Mine.Sign)) At = I + 1;
		Pick(All[At % All.size()]);
	}
	double FSim::PowerCost(EPrinciple Which) const
	{
		const double Costs[] = { C.T.CinderCost, C.T.SunCost, 0, C.T.GaleCost, C.T.TideCost, C.T.RimeCost, C.T.BreathCost, C.T.CutCost };	// Anger is paid in health
		return Costs[int(Which)];
	}
	double FSim::ArtCost(EArt Art) const
	{
		if (Art == EArt::Sign) return C.Signs[size_t(Signed)].Cost;
		if (Art != EArt::Fused) return PowerCost(Art == EArt::Own ? C.Principle : Art == EArt::Free ? Free : Second());
		const double Whole = Second() == C.Principle ? PowerCost(C.Principle) * C.T.PureCost : (PowerCost(C.Principle) + PowerCost(Second())) * C.T.FusedCost;
		return std::min(C.T.FusedCostMost, std::floor(Whole + .5));
	}

	double FSim::Rand() { Seed_ = unsigned((static_cast<unsigned long long>(Seed_) * 16807ull) % 2147483647ull); return double(Seed_) / 2147483647.0; }

	void FSim::Reset(unsigned Seed)
	{
		Seed_ = Seed ? Seed : 1; Now = 0; Stop = 0; RollHabit = 0; bLock = false; Want = EAct::None; WantAt = GuardAt = GuardPressed = DodgeAt = -9;
		bGuard = bDodge = bDodgeWait = bWinded = false;
		P = FPlayer(); Habits = FHabits(); P.Focus = C.T.FocusStart; TakeUp(); if (C.bBook && Chosen == EArt::Own) OpenBook(); if (Chosen == EArt::Sign && (size_t(Signed) >= C.Signs.size() || Signed == C.WeaponArt)) OpenBook(); bHeavy = false;
		Events.clear(); Shots.clear();
		Respawn(); Events.clear();
		// A flask lies somewhere along the wall, never beside the lantern
		bFlask = C.T.FlaskFind > 0 && FlasksFound < C.T.FlaskFindMost;
		const double Q = ((Seed_ * 2654435761u >> 8) % 1000 / 999. - .5) * 4.2; FlaskX = Room.X + std::cos(Q) * (Room.R - 46); FlaskY = Room.Y + std::sin(Q) * (Room.R - 46);
		SoulX = Room.X + std::cos(Q + 2.4) * (Room.R - 50); SoulY = Room.Y + std::sin(Q + 2.4) * (Room.R - 50); if (SoulX < Room.X - 300) { SoulX = Room.X + 60; SoulY = Room.Y + (SoulY > Room.Y ? 1 : -1) * (Room.R - 52); }
		if (C.Map.bOn)
		{
			const FMap& M = C.Map; bFlask = false;
			if (!M.Flasks.empty() && FlasksFound < C.T.FlaskFindMost) { const FSpot& F = M.Flasks[(size_t(FlasksFound)) % M.Flasks.size()]; bFlask = true; FlaskX = F.X; FlaskY = F.Y; }
			if (!M.Souls.empty()) { const FSpot& F = M.Souls[(Seed_ * 2654435761u >> 9) % M.Souls.size()]; SoulX = F.X; SoulY = F.Y; }
		}
	}
	void FSim::ResetBoss()
	{
		B = FBoss(); B.X = Room.X + 170; B.Y = Room.Y; B.Face = 3.14159265358979323846; B.HP = B.MaxHP = B.HPShown = C.T.BossHealth * C.Level.EnemyHealth; B.Wait = 1.5;
		ClearHazards();
	}
	void FSim::Respawn()
	{
		P.X = C.T.StartX; P.Y = Room.Y; P.Face = 0; bLock = false; LockOn = -1;
		if (const size_t At = J.Zone == C.Map.Zone ? size_t(J.Ember) : 0; C.Map.bOn && At < C.Map.Embers.size()) { P.X = C.Map.Embers[At].X + 52; P.Y = C.Map.Embers[At].Y; }
		P.HP = P.HPShown = MaxHP(); P.Stamina = MaxStamina(); P.Flasks = MaxFlasks(); Start(EPlayer::Idle);
		if (Beaten()) { B.bAlive = B.bActive = false; } else if (B.bAlive) { ResetBoss(); if (C.Map.bOn && ((C.Map.Zone == 0 && (J.Deeds & D_OruSpared)) || (C.Foe == EFoe::Vesna && (J.Deeds & D_Lamps) == D_Lamps))) B.HP = B.HPShown = B.MaxHP * C.T.OruTold; }
		if (C.Map.bOn) { WardenRadius = C.T.BossRadius; Foes.clear(); PlaceFoes(false); }
		ClearHazards(); Shots.clear(); Cinders.clear(); Wells.clear(); P.Breath = 0; P.Riposte = 0; P.Slip = 0; P.Slowed = 0; P.Ward = P.Fury = P.Gorge = P.Counter = P.Charge = P.Echo = P.PackT = P.Safe = P.Rally = P.RallyT = P.Perfect = 0; P.Wards = P.Pack = 0; P.bRefused = P.bPulling = false; Past = FPast(); P.Focus = C.bBook ? MaxFocus() : std::max(C.T.FocusStart, P.Focus);
		Say(EEvent::Respawn, P.X, P.Y);
	}
	bool FSim::NearLantern() const { if (C.Map.bOn) return EmberNear() >= 0; return P.State != EPlayer::Dead && !B.bActive && Len(P.X - (C.T.StartX - 45), P.Y - Room.Y) < 90; }
	bool FSim::Rest()
	{
		if (!NearLantern()) return false;
		if (C.Map.bOn) { J.Ember = EmberNear(); J.Zone = C.Map.Zone; } else if (!B.bAlive) { B.bAlive = true; }
		const double Focus = P.Focus; Respawn(); if (!C.bBook) P.Focus = std::max(Focus, C.T.FocusStart);
		return true;
	}

	// ---------- Buttons ----------
	void FSim::Guard(bool bOn)
	{
		if (!bOn) { bGuard = false; return; }
		if (bGuard) return;
		bGuard = true;
		// A fresh press opens the parry window. Mashing only blocks.
		GuardAt = Now - GuardPressed < C.T.MashTime ? -9 : Now;
		GuardPressed = Now;
	}
	void FSim::Dodge(bool bOn)
	{
		if (!bOn) { const bool bTap = bDodgeWait; bDodge = bDodgeWait = bWinded = false; if (bTap) Press(EAct::Roll); return; }
		if (bDodge) return;
		bDodge = true; DodgeAt = Now;
		// In a fight a dodge answers the press, not the release. Keep holding to run out of it.
		bool bFight = B.bActive && B.bAlive; for (const FBoss& F : Foes) bFight |= F.bActive && F.bAlive;
		const bool bNow = C.T.QuickDodge > 0 && bFight && !P.bSprint;
		if (P.State == EPlayer::Idle && P.bMoving && !bNow) bDodgeWait = true; else Press(EAct::Roll);
	}
	void FSim::ToggleLock()
	{
		if (C.Map.bOn && !(B.bAlive && B.bActive))
		{
			// The nearest one ahead of you. Pressing again when there is another one takes that one, then lets go
			const double Look = P.Face; int Best = -1; double Least = 1e9;
			for (size_t I = 0; I < Foes.size(); ++I)
			{
				const FBoss& F = Foes[I]; const double D = Len(F.X - P.X, F.Y - P.Y); if (!F.bAlive || D > 420 || (!F.bActive && D > 260)) continue;
				const double Score = D + 90 * std::fabs(Wrap(std::atan2(F.Y - P.Y, F.X - P.X) - Look)); if (Score < Least) { Least = Score; Best = int(I); }
			}
			if (bLock) { bLock = false; LockOn = -1; return; }
			LockOn = Best; bLock = Best >= 0; return;
		}
		LockOn = -1; bLock = !bLock && B.bAlive && B.bActive && Len(B.X - P.X, B.Y - P.Y) < 520;
	}

	// ---------- Player ----------
	void FSim::Start(EPlayer State) { P.State = State; P.T = 0; P.bHitBoss = false; ++P.Act; P.GuardPush = 0; P.bLanded = P.bClinked = false; }
	bool FSim::Open(double X, double Y, double R) const
	{
		if (C.Map.bOn)
		{
			bool bIn = false; for (const FArea& A : C.Map.Areas) if (X - R >= A.X0 && X + R <= A.X1 && Y - R >= A.Y0 && Y + R <= A.Y1) { bIn = true; break; }
			if (bIn) { if (!J.bBell && C.Map.Zone == 0 && std::fabs(X - C.Map.GateX) < 8 + R && Y > 400 && Y < 620) return false; for (const FSpot& K : C.Map.Blocks) if (Len2(X - K.X, Y - K.Y) < (K.R + R) * (K.R + R)) return false; for (const FSpot& K : C.Map.Embers) if (Len2(X - K.X, Y - K.Y) < (17 + R) * (17 + R)) return false; return true; }
		}
		const auto In = [&](double X0, double Y0, double X1, double Y1) { return X - R >= X0 && X + R <= X1 && Y - R >= Y0 && Y + R <= Y1; };
		return Len(X - Room.X, Y - Room.Y) + R <= Room.R || In(1500, 420, 1760, 580) || In(2500, 440, 2900, 560);
	}
	bool FSim::BossNear(double Reach) const { return Target() && Len(B.X - P.X, B.Y - P.Y) < Reach + C.T.BossRadius; }
	bool FSim::WalkP(double X, double Y) const
	{
		const double R = C.T.BodyRadius;
		if (!Open(X, Y, R)) return false;
		if (X + R > 2592 && X - R < 2608 && !(C.Map.bOn && !Warden().bAlive)) return false;		// the grate past the boss
		const FBoss& W = Warden(); return !(W.bActive && W.bAlive && X - R < 1720);		// the gate behind you
	}
	void FSim::MoveP(double DX, double DY) { if (WalkP(P.X + DX, P.Y)) P.X += DX; if (WalkP(P.X, P.Y + DY)) P.Y += DY; }
	bool FSim::InArc(double X, double Y, double R, double Face, double TX, double TY, double TR, double Reach, double Arc) const
	{
		const double D = Len(X - TX, Y - TY);
		if (D > Reach + TR) return false;
		if (D < R + TR + 4) return true;
		return std::fabs(Wrap(std::atan2(TY - Y, TX - X) - Face)) < Arc;
	}
	bool FSim::Cast(bool bShot, EArt Art, double IX, double IY, bool bMoving)
	{
		if (!bShot && Art == EArt::Sign && C.Signs[size_t(Signed)].Blood > 0 && P.HP <= C.Signs[size_t(Signed)].Blood + 1) { Say(EEvent::NoLife, P.X, P.Y); return true; }
		const double Cost = bShot ? C.T.ShotCost : ArtCost(Art); const bool bRage = !bShot && Uses(Art, EPrinciple::Anger), bCut = !bShot && Uses(Art, EPrinciple::Essentialism);
		if (bRage && P.HP <= C.T.RageFloor) { Say(EEvent::NoLife, P.X, P.Y); return true; }
		if (P.Focus < Cost) { Say(EEvent::NoFocus, P.X, P.Y); return true; }
		if (bCut && P.Stamina <= 0) return false;
		if (bLock) P.Face = std::atan2(B.Y - P.Y, B.X - P.X); else if (bMoving) P.Face = std::atan2(IY, IX);
		if (bRage) P.HP -= C.T.RageCost;
		P.Spent = P.Focus; P.Focus = bCut ? 0 : P.Focus - Cost;
		P.Sign = Signed; if (!bShot && Art == EArt::Sign) P.HP -= C.Signs[size_t(Signed)].Blood;
		P.Art = Art; P.Share = bShot || (Art != EArt::Fused && Art != EArt::Free) ? 1 : Art == EArt::Free ? std::max(1.0, C.T.SpellFloor / Power(Free)) : Second() == C.Principle ? C.T.PurePower : C.T.FusedPower; P.bShot = bShot; P.bCastDone = false; Start(EPlayer::Cast); P.StaminaWait = C.T.StaminaDelay;
		if (!bShot) for (EPrinciple Which : Parts(Art)) Smell(int(Which));
		if (!bShot && Uses(Art, EPrinciple::Wind)) { P.RollDir = bMoving && !bLock ? std::atan2(IY, IX) : P.Face; Say(EEvent::Gale, P.X, P.Y, P.RollDir); return true; }
		Say(EEvent::Cast, P.X, P.Y, P.Face);
		return true;
	}
	bool FSim::Try(EAct Act, double IX, double IY, bool bMoving)
	{
		TakeUp();
		if (Act == EAct::Roll)
		{
			if (C.T.DodgeWays > 0 && !bMoving && Len(WantX, WantY) > .1) { IX = WantX; IY = WantY; bMoving = true; }
			if (P.Stamina <= 0) return false;
			P.RollDir = bMoving ? std::atan2(IY, IX) : P.Face; P.Way = EWay::Ahead;
			if (C.T.DodgeWays > 0)
			{
				if (bLock && !B.bUnder) P.Face = std::atan2(B.Y - P.Y, B.X - P.X);
				if (!bMoving) { P.Way = EWay::Back; P.RollDir = P.Face + 3.14159265358979323846; }
				else { const double Off = Wrap(P.RollDir - P.Face); P.Way = std::fabs(Off) < .87 ? EWay::Ahead : std::fabs(Off) > 2.27 ? EWay::Back : Off > 0 ? EWay::Right : EWay::Left; }
				P.bSafe = true; ++P.Dodged;
			}
			P.Stamina -= RollCost() * (C.T.DodgeWays > 0 ? C.Dodges[int(P.Way)].Cost : 1); P.StaminaWait = C.T.StaminaDelay;
			P.bRefunded = false; if (C.Trait == ETrait::Blink) Cinders.push_back({ P.X, P.Y, C.T.BlinkRadius, C.T.BlinkLife, 0, C.T.BlinkDamage * ArtPower(), -2 }); Start(EPlayer::Roll); RollHabit += 1; Habits.Rolls += 1; Say(EEvent::Roll, P.X, P.Y, P.RollDir);
			return true;
		}
		if (Act == EAct::Light || Act == EAct::Heavy)
		{
			if (P.Stamina <= 0) return false;
			if (Act == EAct::Light) P.Chain = P.State == EPlayer::Light ? (P.Chain + 1) % 3 : 0;
			const FMove& M = Act == EAct::Heavy ? C.Heavy : C.Light[P.Chain];
			P.Stamina -= M.Stamina; P.StaminaWait = C.T.StaminaDelay;
			if (bLock) P.Face = std::atan2(B.Y - P.Y, B.X - P.X); else if (bMoving) P.Face = std::atan2(IY, IX);
			P.Charge = 0; Start(Act == EAct::Heavy ? EPlayer::Heavy : EPlayer::Light); Smell(Act == EAct::Heavy ? HeavyFood : LightFood); Say(EEvent::Swing, P.X, P.Y, P.Face, M.bBig);
			return true;
		}
		if (Act == EAct::Magic || Act == EAct::Shot) return Cast(Act == EAct::Shot, Chosen, IX, IY, bMoving);
		if (Act == EAct::Magic2)
		{
			if (C.bBook) { PickNext(); TakeUp(); return Cast(false, Chosen, IX, IY, bMoving); }
			if (Stage() == 0) { Say(EEvent::OneArt, P.X, P.Y); return true; }
			return Cast(false, Next(), IX, IY, bMoving);
		}
		if (Act == EAct::Art)
		{
			// The weapon's own art, paid in focus and stamina
			if (C.WeaponArt < 0) { Say(EEvent::NoArt, P.X, P.Y); return true; }
			if (P.Stamina <= 0) return false;
			const int Mine = Signed; Signed = C.WeaponArt; Cast(false, EArt::Sign, IX, IY, bMoving); Signed = Mine;
			if (P.State == EPlayer::Cast) { P.Stamina -= C.T.ArtStamina; P.Beat = 0; }
			return true;
		}
		if (Act == EAct::Flask)
		{
			if (P.Flasks <= 0) { Say(EEvent::NoFlask, P.X, P.Y); return true; }
			--P.Flasks; if (B.bActive && B.bAlive) ++B.FlasksUsed;
			P.bHealed = false; Start(EPlayer::Heal); Say(EEvent::Drink, P.X, P.Y);
		}
		return true;
	}
	void FSim::Refund()
	{
		if (P.State != EPlayer::Roll || P.bRefunded || C.T.SlipStamina <= 0) return;
		P.bRefunded = true; P.Stamina = std::min(MaxStamina(), P.Stamina + RollCost() * C.T.SlipStamina);
	}
	void FSim::Parried()
	{
		if (C.Trait == ETrait::Counter) P.Counter = C.T.CounterTime;
		Stop = C.T.ParryStop; Start(EPlayer::Idle); P.Riposte = C.T.RiposteTime;
		if (P.State != EPlayer::Dead) P.HP = std::min(MaxHP(), P.HP + C.T.FaithParry * Over(C.Faith));
		Say(EEvent::Parry, (P.X + B.X) / 2, (P.Y + B.Y) / 2, P.Face, true);
		++B.Parries; Interrupt(C.T.ParryPosture);
	}
	void FSim::HurtP(double D, double FX, double FY, bool bFromBoss, bool bParryable)
	{
		if (P.State == EPlayer::Dead) return;
		if (Signing(EKind::Stance) && P.bCastDone && !P.bHitBoss && bFromBoss && P.T < Sign().CastAt + Sign().Time)
		{
			// They swung at someone who was waiting for it
			const FSign S = Sign(); P.bHitBoss = true; P.Safe = .5; P.Face = std::atan2(B.Y - P.Y, B.X - P.X); P.T = S.CastAt + S.Time; Say(EEvent::Stance, P.X, P.Y, P.Face, true);
			HitBoss(S.Damage * (1 + Might() * C.T.ArtPerStrength), true, true, S.Posture); Touch(S); Stop = C.T.ParryStop; if (B.bAlive && B.State != EBoss::Broken) Interrupt(0); return;
		}
		if (P.bSafe)
		{
			// The blow passes through the ash you left behind. Answer it.
			Refund(); if (C.Trait == ETrait::Counter) P.Counter = C.T.CounterTime;
			if (C.T.SlipTime > 0 && P.State == EPlayer::Roll) { P.Slip = C.T.SlipTime; P.Focus = std::min(MaxFocus(), P.Focus + C.T.SlipFocus); Say(EEvent::Slip, P.X, P.Y, P.RollDir);
				if (P.T < C.T.PerfectAt && P.Perfect <= 0) { P.Perfect = C.T.PerfectTime; Say(EEvent::Perfect, P.X, P.Y, P.RollDir, true); } }
			return;
		}
		if (P.Wards > 0 && P.Ward > 0)
		{
			// Turned aside by a spell, and paid back
			if (--P.Wards <= 0) P.Ward = 0; Stop = C.T.HurtStop; if (C.Trait == ETrait::Counter) P.Counter = C.T.CounterTime;
			Say(EEvent::Ward, P.X, P.Y, std::atan2(FY - P.Y, FX - P.X)); if (bFromBoss) for (const FSign& S : C.Signs) if (S.Kind == EKind::Ward) { HurtBoss(S.Damage * ArtPower(), S.Posture); break; }
			P.Safe = .35; return;
		}
		D *= C.Level.DamageTaken * Mercy(); if (C.Trait == ETrait::Glass) D *= C.T.GlassTaken;
		if (C.Trait == ETrait::Gorge) { const double Was = P.Gorge; P.Gorge = std::min(C.T.GorgeMost, P.Gorge + D * C.T.GorgeShare); if (Was < C.T.GorgeMost && P.Gorge >= C.T.GorgeMost) Say(EEvent::Gorged, P.X, P.Y); }
		if (C.Trait == ETrait::Pack) P.Pack = 0;
		const bool bFront = std::fabs(Wrap(std::atan2(FY - P.Y, FX - P.X) - P.Face)) < C.T.FrontAngle;
		const double A = std::atan2(P.Y - FY, P.X - FX);
		if (P.State == EPlayer::Block && bFront)
		{
			if (bParryable && bFromBoss && Now - GuardAt < ParryWindow()) { GuardAt = -9; Parried(); return; }
			P.Stamina -= D * C.T.GuardStamina; P.StaminaWait = C.T.GuardDelay;
			if (P.Stamina < 0)
			{
				P.Stamina = 0; P.HP -= D * C.T.GuardBreakShare; Stop = .08; P.KX = std::cos(A) * C.T.GuardBreakPush; P.KY = std::sin(A) * C.T.GuardBreakPush;
				Start(EPlayer::GuardBreak); Say(EEvent::GuardBreak, P.X, P.Y, A, true);
			}
			else
			{
				P.HP -= D * C.T.GuardChip; Stop = .04; P.GuardPush = C.T.GuardPushTime; P.KX = std::cos(A) * C.T.GuardPush; P.KY = std::sin(A) * C.T.GuardPush;
				Say(EEvent::Block, P.X, P.Y, P.Face); if (C.Trait == ETrait::Counter) P.Counter = C.T.CounterTime;
			}
			if (P.HP <= 0) { P.HP = 0; Die(); }
			return;
		}
		if (B.bActive && B.bAlive) ++B.HitsTaken;
		P.HP -= D; P.Charge = 0; if (C.T.RallyShare > 0) { P.Rally = D * C.T.RallyShare; P.RallyT = C.T.RallyTime; } Stop = C.T.HurtStop; P.KX = std::cos(A) * C.T.HurtPush; P.KY = std::sin(A) * C.T.HurtPush;
		Say(EEvent::Hurt, P.X, P.Y, A, D > 25);
		if (P.HP <= 0) { P.HP = 0; Die(); } else if (P.State != EPlayer::Dead) Start(EPlayer::Hurt);
	}
	void FSim::Scald(double D)
	{
		if (P.State == EPlayer::Dead || P.bSafe) return;
		if (B.bActive && B.bAlive) ++B.HitsTaken;
		P.HP -= D * C.Level.DamageTaken * Mercy() * (C.Trait == ETrait::Glass ? C.T.GlassTaken : 1); Say(EEvent::Burned, P.X, P.Y);
		if (P.HP <= 0) { P.HP = 0; Die(); }
	}
	void FSim::Die()
	{
		if (C.Trait == ETrait::Undying && !P.bRefused)
		{
			// Once between rests, he does not
			P.bRefused = true; P.HP = MaxHP() * C.T.UndyingShare; P.Safe = C.T.UndyingSafe; Start(EPlayer::Idle); Say(EEvent::Undying, P.X, P.Y, P.Face, true); return;
		}
		if (C.Trait == ETrait::Borrowed && !P.bRefused && Past.Count > 0)
		{
			// Once between rests, the last few seconds did not happen
			P.bRefused = true; const int I = (Past.Next - Past.Count + FPast::Most) % FPast::Most; const double FromX = P.X, FromY = P.Y; double Best = 0; for (int K = 0; K < Past.Count; ++K) Best = std::max(Best, Past.HP[(I + K) % FPast::Most]);
			P.X = Past.X[I]; P.Y = Past.Y[I]; if (!WalkP(P.X, P.Y)) { P.X = FromX; P.Y = FromY; }	// a gate has shut since then
			P.HP = std::min(MaxHP(), std::max(Best, MaxHP() * C.T.BorrowedLeast)); P.Rally = P.RallyT = 0; P.Inside = 0; P.Stamina = MaxStamina(); P.Safe = C.T.BorrowedSafe; Past.Count = 0; Start(EPlayer::Idle); Say(EEvent::Rewound, FromX, FromY, P.Face, true); return;
		}
		++Falls; Start(EPlayer::Dead); bLock = false; LockOn = -1; if (C.Map.bOn) 
		{
			Dropped = J.Essence; DropX = P.X; DropY = P.Y; DropZone = C.Map.Zone; J.Essence = 0;
			// The first time, the Jailer does not bury you. He throws you out, and the world is larger than his court
			if (C.Map.Zone == 0 && B.bActive && B.bAlive && !Opened()) { J.Deeds |= D_Open; J.Zone = 1; J.Ember = 0; }
		} Say(EEvent::Died, P.X, P.Y);
	}

	void FSim::UpdateCast()
	{
		if (!P.bShot && P.Art == EArt::Sign) { UpdateSign(); return; }
		const bool bWind = Casting(EPrinciple::Wind); const std::vector<EPrinciple> All = Parts(P.Art);
		if (bWind)
		{
			// Gale Step: one long dash that nothing can touch, cutting whatever it passes
			P.bSafe = P.T < C.T.GaleSafe;
			if (P.T < C.T.GaleDash)
			{
				MoveP(std::cos(P.RollDir) * C.T.GaleSpeed * Step, std::sin(P.RollDir) * C.T.GaleSpeed * Step);
				Each([&] { if (Len(B.X - P.X, B.Y - P.Y) < C.T.BossRadius + C.T.GaleReach && Fresh()) HitBoss(C.T.GaleDamage * ArtPower() * (Power(EPrinciple::Wind) * P.Share), true, true, C.T.GalePosture); });
			}
			if (All.size() == 1) { if (P.State == EPlayer::Cast && P.T > C.T.GaleTime) Start(EPlayer::Idle); return; }
		}
		if (P.T < CastAt()) { if (bLock) P.Face = TurnTo(P.Face, std::atan2(B.Y - P.Y, B.X - P.X), (bWind ? 20 : 6) * Step); }
		else if (!P.bCastDone)
		{
			P.bCastDone = true;
			const double FX = std::cos(P.Face), FY = std::sin(P.Face);
			if (P.bShot) { Shots.push_back({ P.X + FX * 20, P.Y + FY * 20, FX * C.T.ShotSpeed, FY * C.T.ShotSpeed, C.T.ShotLife, false }); Say(EEvent::Shot, P.X, P.Y, P.Face); }
			else
			{
				for (EPrinciple Which : All) if (Which != EPrinciple::Wind) Release(Which, Power(Which) * P.Share);
				if (P.Art == EArt::Fused) Say(EEvent::Fused, P.X, P.Y, P.Face);
			}
		}
		if (P.State == EPlayer::Cast && P.T > (P.bShot ? C.T.ShotTime : Uses(P.Art, EPrinciple::Essentialism) ? C.T.CutTime : C.T.CastTime)) Start(EPlayer::Idle);
	}
	void FSim::Release(EPrinciple Which, double E)
	{
		const FTuning& T = C.T; const double FX = std::cos(P.Face), FY = std::sin(P.Face), Might = ArtPower();
		switch (Which)
		{
		case EPrinciple::Fire:
			Say(EEvent::Cinder, P.X, P.Y, P.Face);
			for (int I = 0; I < int(T.CinderCount); ++I)
			{
				const double X = P.X + FX * (T.CinderFirst + I * T.CinderGap), Y = P.Y + FY * (T.CinderFirst + I * T.CinderGap);
				if (!Open(X, Y, 4)) break;
				Cinders.push_back({ X, Y, T.CinderRadius, T.CinderLife, -I * T.CinderStagger, T.CinderDamage * Might * E });
			}
			break;
		case EPrinciple::Heat:
			Say(EEvent::Sun, P.X, P.Y, P.Face);
			Shots.push_back({ P.X + FX * 20, P.Y + FY * 20, FX * T.SunSpeed, FY * T.SunSpeed, T.SunLife, false, true, T.SunDamage * Might * E });
			break;
		case EPrinciple::Anger:
		{
			const double Near = 1 - P.HP / MaxHP();
			Say(EEvent::Rage, P.X, P.Y, P.Face, Near > .6);
			Each([&] { if (BossNear(T.RageReach)) HitBoss((T.RageDamage + T.RageNearDeath * Near) * Might * E, true, true, T.RagePosture); });
			break;
		}
		case EPrinciple::Water: Say(EEvent::Tide, P.X, P.Y); Wells.push_back({ P.X, P.Y, T.TideRadius, T.TideLife, MaxHP() * T.TideHeal * E }); break;
		case EPrinciple::Cold:
			Say(EEvent::Rime, P.X, P.Y);
			Each([&] { if (BossNear(T.RimeReach)) { B.Chill = std::min(T.RimeChillMost, T.RimeChill * E); HitBoss(T.RimeDamage * Might * E, true, true, T.RimePosture); } });
			break;
		case EPrinciple::Stillness: P.Breath = BreathTime(E); Say(EEvent::Breath, P.X, P.Y); break;
		case EPrinciple::Essentialism:
		{
			P.Stamina = 0; Say(EEvent::Cut, P.X, P.Y, P.Face);
			Each([&] { const double DX = B.X - P.X, DY = B.Y - P.Y, U = DX * FX + DY * FY, W = std::fabs(-DX * FY + DY * FX);
			if (U > -10 && U < T.CutReach + T.BossRadius && W < T.CutWidth + T.BossRadius) HitBoss(T.CutDamage * P.Spent * Might * E, true, true, T.CutPosture); });
			MoveP(FX * T.CutStep, FY * T.CutStep);
			break;
		}
		case EPrinciple::Wind: break;	// the dash itself, in UpdateCast
		}
	}
	void FSim::UpdatePlayer()
	{
		const FTuning& T = C.T; const double Dt = Step, R = T.BodyRadius;
		P.T += Dt; P.bSafe = P.Safe > 0;
		double IX = MoveX, IY = MoveY; const double IL = Len(IX, IY); if (IL > 1) { IX /= IL; IY /= IL; }
		const bool bMoving = IL > .15;
		const auto Aim = [&] { return std::atan2(B.Y - P.Y, B.X - P.X); };
		if (bLock && (!B.bAlive || (!B.bActive && B.Kind < 0) || Len(B.X - P.X, B.Y - P.Y) > 700)) bLock = false;
		P.bMoving = bMoving;
		if (bDodgeWait && Now - DodgeAt >= T.SprintDelay) bDodgeWait = false;
		if (P.Stamina <= 0 && P.bSprint) bWinded = true;
		P.bSprint = bDodge && !bDodgeWait && !bWinded && bMoving && P.Stamina > 0 && P.State == EPlayer::Idle && Now - DodgeAt >= T.SprintDelay;
		const EAct Now_ = Want != EAct::None && Now - WantAt < T.BufferTime ? Want : EAct::None;
		const bool bHold = bGuard || Now - GuardPressed < T.GuardMinimum;
		if (P.Riposte > 0) P.Riposte = std::max(0.0, P.Riposte - Dt);
		if (P.State != EPlayer::Roll) P.Slip = std::max(0.0, P.Slip - Dt);
		if (bFlask && P.State != EPlayer::Dead && Len(P.X - FlaskX, P.Y - FlaskY) < 34) { bFlask = false; ++FlasksFound; P.Flasks = std::min(MaxFlasks(), P.Flasks + 1); Say(EEvent::FlaskFound, FlaskX, FlaskY); }
		if (Dropped > 0 && (!C.Map.bOn || DropZone == C.Map.Zone) && P.State != EPlayer::Dead && Len(P.X - DropX, P.Y - DropY) < 38) { Say(EEvent::Essence, DropX, DropY); if (C.Map.bOn) { J.Essence += Dropped; Dropped = 0; } else Dropped = -Dropped; }	// below 0 until the caller banks it
		if (bSoul && P.State != EPlayer::Dead && Len(P.X - SoulX, P.Y - SoulY) < 40) { bSoul = false; Say(EEvent::Found, SoulX, SoulY); }
		if (C.Trait != ETrait::None || !C.Signs.empty()) UpdateTraits();
		if (P.Inside > 0) { if (B.State != EBoss::Flood) CrawlOut(); else { UpdateInside(Now_); return; } }
		const double X0 = P.X, Y0 = P.Y; const EPlayer State = P.State;
		switch (State)
		{
		case EPlayer::Idle:
		{
			const double Speed = T.WalkSpeed * (1 + T.WindWalk * Gift(EPrinciple::Wind)) * (P.bSprint ? T.SprintScale : 1) * (P.Slowed > 0 ? T.OracleHoldSlow : 1);
			if (P.bSprint) { P.Stamina = std::max(0.0, P.Stamina - T.SprintStamina * Dt); P.StaminaWait = .5; }
			if (bMoving) MoveP(IX * Speed * Dt, IY * Speed * Dt);
			if (bLock && !P.bSprint && !B.bUnder) P.Face = Aim(); else if (bMoving) P.Face = TurnTo(P.Face, std::atan2(IY, IX), T.TurnRate * Dt);
			if (Now_ != EAct::None && Try(Now_, IX, IY, bMoving)) Want = EAct::None;
			else if (bHold && P.Stamina > 0) Start(EPlayer::Block);
			break;
		}
		case EPlayer::Block:
			if (P.GuardPush > 0) { P.GuardPush -= Dt; MoveP(P.KX * Dt, P.KY * Dt); P.KX *= .85; P.KY *= .85; }
			else
			{
				if (bMoving) MoveP(IX * T.GuardSpeed * Dt, IY * T.GuardSpeed * Dt);
				if (bLock && !B.bUnder) P.Face = Aim(); else if (bMoving) P.Face = TurnTo(P.Face, std::atan2(IY, IX), T.GuardTurnRate * Dt);
				if (Now_ != EAct::None && Try(Now_, IX, IY, bMoving)) Want = EAct::None; else if (!bHold) Start(EPlayer::Idle);
			}
			break;
		case EPlayer::Cast: UpdateCast(); break;
		case EPlayer::GuardBreak: MoveP(P.KX * Dt, P.KY * Dt); P.KX *= .88; P.KY *= .88; if (P.T > T.GuardBreakTime) Start(EPlayer::Idle); break;
		case EPlayer::Roll:
		{
			if (T.DodgeWays > 0)
			{
				// Only a dodge ahead turns you round. The others keep your eyes on the fight.
				const FDodge& G = C.Dodges[int(P.Way)]; P.bSafe = P.T < G.SafeTo || P.Safe > 0;
				const double Speed = P.T < G.FastTime ? G.Fast : G.Slow; MoveP(std::cos(P.RollDir) * Speed * Dt, std::sin(P.RollDir) * Speed * Dt);
				if (P.Way == EWay::Ahead) P.Face = P.RollDir; else if (bLock && !B.bUnder) P.Face = TurnTo(P.Face, Aim(), T.TurnRate * Dt);
				if (P.T > G.Time) Start(EPlayer::Idle);
				break;
			}
			P.bSafe = P.T > T.RollSafeFrom && P.T < T.RollSafeTo;
			const double Speed = P.T < T.RollFastTime ? T.RollFast : T.RollSlow;
			MoveP(std::cos(P.RollDir) * Speed * Dt, std::sin(P.RollDir) * Speed * Dt); P.Face = P.RollDir;
			if (P.T > T.RollTime) Start(EPlayer::Idle);
			break;
		}
		case EPlayer::Light: case EPlayer::Heavy:
		{
			const FMove& M = Move(); const bool bLight = State == EPlayer::Light;
			// Held at the top of the swing, the blow keeps growing
			if (!bLight && C.Trait == ETrait::Charge && bHeavy && P.T >= M.WindUp - .07 && P.T < M.WindUp && P.Charge < T.ChargeTime)
			{
				const int Was = int(Charged() * 3); P.T -= Dt; P.Charge = std::min(T.ChargeTime, P.Charge + Dt); P.StaminaWait = T.StaminaDelay;
				if (int(Charged() * 3) > Was) Say(EEvent::Charge, P.X, P.Y, P.Face, Charged() >= 1);
			}
			const double Damage = (bLight ? T.LightBase + Might() * T.LightPerStrength : T.HeavyBase + Might() * T.HeavyPerStrength) * C.Weapon.Damage * M.Damage;
			if (M.bHop && !P.bLanded && P.T >= M.WindUp + .03) { P.bLanded = true; Say(EEvent::Land, P.X + std::cos(P.Face) * 30, P.Y + std::sin(P.Face) * 30); }
			if (P.T < M.WindUp && bLock) P.Face = TurnTo(P.Face, Aim(), T.SwingTurnRate * Dt);
			if (P.Recoil > 0) { P.Recoil -= Dt; MoveP(-std::cos(P.Face) * T.RecoilSpeed * Dt, -std::sin(P.Face) * T.RecoilSpeed * Dt); }
			if (P.T > M.WindUp - .05 && P.T < M.WindUp + M.Active) MoveP(std::cos(P.Face) * M.Lunge * Dt, std::sin(P.Face) * M.Lunge * Dt);
			if (P.T >= M.WindUp && P.T < M.WindUp + M.Active)
			{
				Each([&] { if (P.State == State && InArc(P.X, P.Y, R, P.Face, B.X, B.Y, T.BossRadius, M.Reach, M.Arc) && Fresh()) { HitBoss(Damage * (1 + T.ChargeMore * Charged()), M.bBig, false, 0); if (!B.bAlive) P.Echo = 0; } });
			}
			if (C.Trait == ETrait::Bones && P.T >= M.WindUp && P.T - Dt < M.WindUp && M.bBig)
			{
				// The third blow lets a scythe go. The heavy one raises a row of the dead
				const double FX = std::cos(P.Face), FY = std::sin(P.Face);
				if (bLight) Shots.push_back({ P.X + FX * 24, P.Y + FY * 24, FX * 460, FY * 460, .7, false, true, T.BonesScythe * ArtPower() });
				else for (int I = 0; I < int(T.BonesCount); ++I) { const double X = P.X + FX * (50 + I * 32), Y = P.Y + FY * (50 + I * 32); if (!Open(X, Y, 4)) break; Cinders.push_back({ X, Y, 19, .5, -I * .05, T.BonesDamage * ArtPower() / .5, -2 }); }
			}
			if (P.T >= M.WindUp + M.Active * .5 && !P.bHitBoss && !P.bClinked)
			{
				// The blade meets a wall
				P.bClinked = true; const double FX = std::cos(P.Face), FY = std::sin(P.Face);
				for (double L = R; L <= M.Reach; L += 4) if (!Open(P.X + FX * L, P.Y + FY * L, 0)) { Say(EEvent::Wall, P.X + FX * L, P.Y + FY * L, P.Face, M.bBig); break; }
			}
			if (P.State == State)
			{
				// A dodge gets you out of a swing you regret: early in the wind-up, or soon after the blow
				const bool bFlee = Now_ == EAct::Roll && T.DodgeWays > 0;
				if (bFlee && P.T < M.WindUp * T.DodgeWindUp) { if (Try(Now_, IX, IY, bMoving)) Want = EAct::None; break; }
				const double Share = bFlee ? T.DodgeCancel : bLight && Now_ == EAct::Light ? T.ChainCancel : T.RollCancel;
				if (P.T > M.WindUp + M.Active + M.Recover * Share && Now_ != EAct::None && Now_ != EAct::Flask) { if (Try(Now_, IX, IY, bMoving)) Want = EAct::None; }
				else if (P.T > M.WindUp + M.Active + M.Recover) Start(EPlayer::Idle);
			}
			break;
		}
		case EPlayer::Heal:
			if (bMoving) MoveP(IX * T.HealSpeed * Dt, IY * T.HealSpeed * Dt);
			if (P.T > T.HealAt && !P.bHealed) { P.bHealed = true; P.HP = std::min(MaxHP(), P.HP + FlaskHeal()); Say(EEvent::Heal, P.X, P.Y); }
			if (P.T > T.HealTime || (T.DodgeWays > 0 && P.bHealed && Now_ == EAct::Roll)) Start(EPlayer::Idle);
			break;
		case EPlayer::Hurt: MoveP(P.KX * Dt, P.KY * Dt); P.KX *= .86; P.KY *= .86; if (P.T > T.HurtTime || (Now_ == EAct::Roll && P.T > T.DodgeHurt)) Start(EPlayer::Idle); break;
		case EPlayer::Dead: if (P.T > T.DeadTime) { if (C.Map.bOn && J.Zone != C.Map.Zone) { GoTo = J.Zone; bGoRest = true; } else Respawn(); } break;
		}
		if (P.State == EPlayer::Idle || P.State == EPlayer::Block || P.State == EPlayer::Heal || P.State == EPlayer::Hurt)
		{
			P.StaminaWait -= Dt;
			if (P.StaminaWait <= 0) P.Stamina = std::min(MaxStamina(), P.Stamina + (P.State == EPlayer::Heal || P.State == EPlayer::Block ? T.StaminaRegenBusy : T.StaminaRegen) * Dt);
		}
		P.VX = (P.X - X0) / Dt; P.VY = (P.Y - Y0) / Dt;
		P.HPShown = P.HPShown > P.HP ? std::max(P.HP, P.HPShown - 40 * Dt) : P.HP;
		Each([&] {
			const double D = Len(P.X - B.X, P.Y - B.Y), M = R + T.BossRadius;
			if (B.State == EBoss::Flood && B.T > T.FloodOpen && D < M + T.FloodMouth && bMoving && std::fabs(Wrap(std::atan2(IY, IX) - Aim())) < 1.2 && (P.State == EPlayer::Idle || P.State == EPlayer::Roll || P.State == EPlayer::Block)) CrawlIn();
			else if (D < M && D > 0) { const double A = std::atan2(P.Y - B.Y, P.X - B.X); MoveP(std::cos(A) * (M - D), std::sin(A) * (M - D)); }
		});
		if (B.Kind < 0) WakeWarden();
	}
	void FSim::WakeWarden() { if (P.State != EPlayer::Dead && B.bAlive && !B.bActive && P.X > C.T.WakeX && P.X < 2500) { B.bActive = true; B.Wait = C.T.BossFirstWait; LockOn = -1; Say(EEvent::Wake, B.X, B.Y); } }
	// ---------- Inside the bell ----------
	double FSim::FloodEdge() const
	{
		if (B.State != EBoss::Flood || !B.bAlive || B.T < C.T.FloodFrom) return -1;
		const double K = std::min(1.0, (B.T - C.T.FloodFrom) / (C.T.FloodFull - C.T.FloodFrom)), Last = C.T.BossRadius + 4;
		return C.T.FloodReach + (Last - C.T.FloodReach) * K;
	}
	void FSim::CrawlIn()
	{
		Start(EPlayer::Idle); P.Inside = Step; P.InX = P.X; P.InY = P.Y; P.Knock = 9; P.bSprint = false; Want = EAct::None;
		B.Face = std::atan2(P.Y - B.Y, P.X - B.X); Say(EEvent::CrawlIn, B.X, B.Y, B.Face);
	}
	void FSim::CrawlOut()
	{
		P.Inside = 0; const double Far = C.T.BossRadius + C.T.BodyRadius + 4;
		for (int I = 0; I < 16; ++I)
		{
			const double Q = B.Face + (I + 1) / 2 * (I % 2 ? .39 : -.39), X = B.X + std::cos(Q) * Far, Y = B.Y + std::sin(Q) * Far;
			if (WalkP(X, Y)) { P.X = X; P.Y = Y; break; }
		}
		P.Face = std::atan2(B.Y - P.Y, B.X - P.X); Say(EEvent::CrawlOut, P.X, P.Y, B.Face);
	}
	void FSim::UpdateInside(EAct Now_)
	{
		// Nothing reaches you in here. His heart hangs overhead, and it can be struck
		const FTuning& T = C.T; const double K = std::min(1.0, P.Inside / T.FloodCrawl);
		P.Inside += Step; P.Knock += Step; P.bSafe = true; P.VX = P.VY = 0; P.X = P.InX + (B.X - P.InX) * K; P.Y = P.InY + (B.Y - P.InY) * K;
		P.Face = K < 1 ? B.Face + 3.14159265358979323846 : B.Face;	// in head first, then turned to look back out
		P.Stamina = std::min(MaxStamina(), P.Stamina + T.StaminaRegen * Step); P.HPShown = P.HPShown > P.HP ? std::max(P.HP, P.HPShown - 40 * Step) : P.HP;
		if (K < 1 || (Now_ != EAct::Light && Now_ != EAct::Heavy) || P.Knock < T.FloodHeartEvery) return;
		Want = EAct::None; P.Knock = 0; P.Focus = std::min(MaxFocus(), P.Focus + T.FocusLight); Say(EEvent::Heart, B.X, B.Y, B.Face);
		HurtBoss((T.LightBase + Might() * T.LightPerStrength) * C.Weapon.Damage * T.FloodHeart, 0);
	}
	void FSim::UpdateArts()
	{
		P.Breath = std::max(0.0, P.Breath - Step); P.Perfect = std::max(0.0, P.Perfect - Step);
		if (P.RallyT > 0 && (P.RallyT -= Step) <= 0) P.Rally = 0;
		for (FShot& S : Shots)
		{
			if (S.Turn > 0 && Target() && !S.bHit)
			{
				const double V = Len(S.VX, S.VY), A = TurnTo(std::atan2(S.VY, S.VX), std::atan2(B.Y - S.Y, B.X - S.X), S.Turn * Step); S.VX = std::cos(A) * V; S.VY = std::sin(A) * V;
			}
			S.X += S.VX * Step; S.Y += S.VY * Step; S.Life -= Step;
			if (!Open(S.X, S.Y, 0)) { S.Life = 0; Say(EEvent::ShotGone, S.X, S.Y); }
			else Each([&] {
				if (S.bHit || Len(B.X - S.X, B.Y - S.Y) >= C.T.BossRadius + C.T.ShotReach) return;
				// A sunshot flies on through him, a quick shot is spent
				S.bHit = true;
				if (S.Sign >= 0) { HitBoss(S.Damage, false, true, C.Signs[size_t(S.Sign)].Posture); Touch(C.Signs[size_t(S.Sign)]); S.Life = 0; }
				else if (S.bSun) HitBoss(S.Damage, true, true, C.T.SunPosture);
				else { HitBoss(C.T.ShotDamage * ArtPower(), false, true, C.T.ShotPosture); S.Life = 0; }
			});
		}
		Shots.erase(std::remove_if(Shots.begin(), Shots.end(), [](const FShot& S) { return S.Life <= 0; }), Shots.end());
		for (FCinder& F : Cinders) { F.T += Step; if (F.T >= 0) F.Life -= Step; }
		for (FWell& W : Wells)
		{
			W.Life -= Step;
			if (P.State != EPlayer::Dead && Len(P.X - W.X, P.Y - W.Y) < W.R) P.HP = std::min(MaxHP(), P.HP + W.Heal * Step);
		}
		// What lies on the floor burns everyone who stands in it
		Each([&]
		{
			double Scorch = 0;
			for (FCinder& F : Cinders)
			{
				if (F.T < 0 || Len(B.X - F.X, B.Y - F.Y) >= F.R + C.T.BossRadius * .7) continue;
				Scorch = std::max(Scorch, F.Damage);
				if (F.Sign >= 0 && !F.bHit) { F.bHit = true; const FSign& S = C.Signs[size_t(F.Sign)]; Say(EEvent::Hit, B.X, B.Y, 0); HurtBoss(0, S.Posture); Touch(S); }
			}
			for (FWell& W : Wells) if (Len(B.X - W.X, B.Y - W.Y) < W.R + C.T.BossRadius * .5) { B.Chill = std::max(B.Chill, C.T.TideDrag); Scorch = std::max(Scorch, W.Damage); }
			if (B.Chill > 0) B.Chill -= Step;
			if (B.Burn > 0) { B.Burn -= Step; Scorch += B.BurnDamage; }
			if (Scorch > 0) HurtBoss(Scorch * Step, 0);
		});
		Cinders.erase(std::remove_if(Cinders.begin(), Cinders.end(), [](const FCinder& F) { return F.Life <= 0; }), Cinders.end());
		Wells.erase(std::remove_if(Wells.begin(), Wells.end(), [](const FWell& W) { return W.Life <= 0; }), Wells.end());
	}

	// ---------- What only one fighter can do ----------
	void FSim::Touch(const FSign& S)
	{
		if (S.Heal > 0) Mend(MaxHP() * S.Heal);
		if (S.Chill > 0 && B.bAlive) B.Chill = std::max(B.Chill, S.Chill);
		if (S.Burn > 0 && B.bAlive) { B.Burn = C.T.FireBurnTime; B.BurnDamage = std::max(B.BurnDamage, S.Burn * ArtPower()); }
	}
	void FSim::UpdateSign()
	{
		const FSign& S = Sign(); const double Aim = std::atan2(B.Y - P.Y, B.X - P.X), Gap = Len(B.X - P.X, B.Y - P.Y);
		if (P.T < S.CastAt) { if (bLock) P.Face = TurnTo(P.Face, Aim, 8 * Step); return; }
		if (!P.bCastDone) { P.bCastDone = true; P.RollDir = P.Face; P.bPulling = false; Say(EEvent::Sign, P.X, P.Y, P.Face); ReleaseSign(S); if (P.State != EPlayer::Cast) return; }
		const double Since = P.T - S.CastAt, Near = C.T.BossRadius + C.T.BodyRadius;
		if (S.Kind == EKind::Dash && Since < S.Time)
		{
			P.bSafe = true; MoveP(std::cos(P.RollDir) * S.Speed * Step, std::sin(P.RollDir) * S.Speed * Step);
			Each([&] { if (Len(B.X - P.X, B.Y - P.Y) < C.T.BossRadius + C.T.BodyRadius + S.Width && Fresh()) { HitBoss(S.Damage * ArtPower() * std::max(1.0, Power(S.Power)), true, true, S.Posture); Touch(S); } });
		}
		if (S.Kind >= EKind::Leap) UpdateWeaponArt(S, Since);
		if (P.bPulling && Since < S.Time)
		{
			P.bSafe = true; P.Face = Aim;
			if (Gap > Near + 12) MoveP(std::cos(Aim) * std::min(S.Speed * Step, Gap - Near - 11), std::sin(Aim) * std::min(S.Speed * Step, Gap - Near - 11)); else P.bPulling = false;
		}
		if (P.State == EPlayer::Cast && P.T > S.CastTime) Start(EPlayer::Idle);
	}
	void FSim::ReleaseSign(const FSign& S)
	{
		const double FX = std::cos(P.Face), FY = std::sin(P.Face), Hurt = S.Damage * ArtPower() * std::max(1.0, Power(S.Power)), Life = std::max(.1, S.Time);
		const int N = int(S.Count), Mine = P.Sign;
		switch (S.Kind)
		{
		case EKind::Line:
			for (int I = 0; I < N; ++I)
			{
				const double X = P.X + FX * (40 + I * S.Reach / N), Y = P.Y + FY * (40 + I * S.Reach / N); if (!Open(X, Y, 4)) break;
				Cinders.push_back({ X, Y, S.Width, Life, -I * .06, Hurt / Life, Mine });
			}
			break;
		case EKind::Rain:
			for (int I = 0; I < N; ++I)
			{
				// It falls where the boss is, or a little way ahead when there is none
				const double Q = I * 2.4, Far = I ? S.Reach * std::sqrt(double(I) / N) : 0, X0 = Target() ? B.X : P.X + FX * 120, Y0 = Target() ? B.Y : P.Y + FY * 120;
				Cinders.push_back({ X0 + std::cos(Q) * Far, Y0 + std::sin(Q) * Far, S.Width, Life, -.4 - I * .09, Hurt / Life, Mine });
			}
			break;
		case EKind::Bolt:
			for (int I = 0; I < N; ++I)
			{
				const double A = P.Face + (N > 1 ? (double(I) / (N - 1) - .5) * S.Width : 0);
				FShot Q{ P.X + std::cos(A) * 20, P.Y + std::sin(A) * 20, std::cos(A) * S.Speed, std::sin(A) * S.Speed, S.Reach / S.Speed, false }; Q.Damage = Hurt; Q.Sign = Mine; Q.Turn = S.Turn; Shots.push_back(Q);
			}
			break;
		case EKind::Burst: Each([&] { if (BossNear(S.Reach)) { HitBoss(Hurt, true, true, S.Posture); Touch(S); } }); break;
		case EKind::Cut:
		{
			Each([&] { const double DX = B.X - P.X, DY = B.Y - P.Y, U = DX * FX + DY * FY, W = std::fabs(-DX * FY + DY * FX);
			if (U > -10 && U < S.Reach + C.T.BossRadius && W < S.Width + C.T.BossRadius) { HitBoss(Hurt, true, true, S.Posture); Touch(S); } });
			break;
		}
		case EKind::Pool: Wells.push_back({ P.X, P.Y, S.Width, Life, MaxHP() * S.Heal, Hurt / Life, Mine }); break;
		case EKind::Ward: P.Ward = S.Time; P.Wards = N; break;
		case EKind::Fury: P.Fury = S.Time; P.FuryMore = S.Damage; P.FuryHeal = S.Heal; break;
		case EKind::Hook:
			if (BossNear(S.Reach) && std::fabs(Wrap(std::atan2(B.Y - P.Y, B.X - P.X) - P.Face)) < S.Width) { P.bPulling = true; HitBoss(Hurt, true, true, S.Posture); Touch(S); }
			break;
		default: break;	// a dash or a weapon art, in UpdateSign along the way
		}
	}
	void FSim::Struck(double D)
	{
		if (P.Rally > 0 && P.State != EPlayer::Dead) { const double Back = P.Rally * C.T.RallyEach; Mend(Back); P.Rally = P.Rally - Back < 1 ? 0 : P.Rally - Back; Say(EEvent::Rally, P.X, P.Y); }
		if (C.Trait == ETrait::Blood) Mend(D * C.T.BloodShare);
		if (P.Fury > 0 && P.FuryHeal > 0) Mend(MaxHP() * P.FuryHeal);
		if (C.Trait == ETrait::Echo && P.State != EPlayer::Cast) { P.Echo = C.T.EchoAfter; P.EchoDamage = D * C.T.EchoShare; }
	}
	void FSim::UpdateTraits()
	{
		const auto Fade = [](double& T) { T = std::max(0.0, T - Step); };
		Fade(P.Ward); Fade(P.Fury); Fade(P.Counter); Fade(P.Safe); if (P.Ward <= 0) P.Wards = 0;
		if (P.PackT > 0) { Fade(P.PackT); if (P.PackT <= 0) P.Pack = 0; }
		if (P.State != EPlayer::Heavy) P.Charge = 0;
		if (C.Trait == ETrait::Borrowed && P.State != EPlayer::Dead && P.Inside <= 0 && (Past.Wait -= Step) <= 0)
		{
			const int Keep = std::max(1, std::min(FPast::Most, int(C.T.BorrowedBack * 10))); Past.Wait = .1; Past.X[Past.Next] = P.X; Past.Y[Past.Next] = P.Y; Past.HP[Past.Next] = P.HP; Past.Next = (Past.Next + 1) % FPast::Most; Past.Count = std::min(Keep, Past.Count + 1);
		}
		if (P.Echo > 0)
		{
			// The lower pair of arms follows through
			Fade(P.Echo); if (P.Echo <= 0 && Target() && BossNear(140) && B.State != EBoss::Shift && B.State != EBoss::Flood) { const double A = std::atan2(B.Y - P.Y, B.X - P.X); Say(EEvent::Echo, B.X - std::cos(A) * C.T.BossRadius * .8, B.Y - std::sin(A) * C.T.BossRadius * .8, A); HurtBoss(P.EchoDamage, C.T.PostureLight * .3); }
		}
	}

	// ---------- Every boss ----------
	void FSim::Go(EBoss State) { B.State = State; B.T = 0; B.bHit = B.bSwung = false; B.Did = 0; B.Held = 0; B.bUnder = false; if (State != EBoss::Blink) B.Alpha = 1; }
	void FSim::RestBoss(double Time) { Go(EBoss::Rest); B.Rest = Time * (C.Level.BossRest * .5 + .5); }
	void FSim::BeginStrike()
	{
		// Some blows can be held back, more often against a player who rolls early
		const FStrike& S = C.Strikes[B.String[B.Index]];
		double Chance = C.T.BossDelayChance + std::min(C.T.BossDelayMost, RollHabit * C.T.BossDelayPerRoll);
		if (C.T.Brain > 0 && B.Phase >= 2) Chance = std::max(Chance, B.Phase == 2 ? C.T.Offbeat2 : C.T.Offbeat3) + std::min(C.T.OffbeatMost, Habits.Rolls * C.T.OffbeatPerRoll);
		B.Held = S.Delay > 0 && Rand() < Chance * C.Level.Tricks ? S.Delay : 0;
	}
	void FSim::UpdateHabits()
	{
		const double K = std::exp(-Step / C.T.HabitFade); Habits.Rolls *= K; Habits.Drinks *= K; Habits.Rush *= K; Habits.Blocks = Habits.Blocks * K + (P.State == EPlayer::Block ? Step : 0);
		if (P.State != Habits.Was) { if (P.State == EPlayer::Heal) Habits.Drinks += 1; Habits.Was = P.State; }
		if (!B.bAlive || !B.bActive) return;
		const double D = Len(B.X - P.X, B.Y - P.Y), Gap = D - C.T.BossRadius - C.T.BodyRadius;
		Habits.bClose = Gap < 70; Habits.bMid = Gap >= 70 && Gap < 260; Habits.bFar = Gap >= 260;
		if (Habits.LastDistance >= 0 && (Habits.LastDistance - D) / Step > C.T.RushSpeed && Gap > 60) Habits.Rush = std::min(3.0, Habits.Rush + Step * 4);
		Habits.LastDistance = D;
	}
	double FSim::Taste(const FCombo& S) const
	{
		if (C.T.Brain <= 0) return 1;
		const double Drinks = P.State == EPlayer::Heal ? 1 : std::min(.5, Habits.Drinks / 3);
		return (1 + (S.Rush - 1) * std::min(1.0, Habits.Rush / 1.5)) * (1 + (S.Drinks - 1) * Drinks) * (Habits.bClose ? S.Close : 1) * (Habits.bMid ? S.MidRange : 1) * (Habits.bFar ? S.Distant : 1);
	}
	double FSim::StrikeWindUp() const { return C.Level.Warn * C.Strikes[B.String[B.Index]].WindUp * (B.Phase == 1 ? 1 : B.Phase == 2 ? C.T.BossTempo2 : C.T.BossTempo3) + B.Held; }
	double FSim::Tolls(int Beat) const
	{
		const double One[] = { C.T.Toll1A }, Two[] = { C.T.Toll2A, C.T.Toll2B, C.T.Toll2C }, Three[] = { C.T.Toll3A, C.T.Toll3B, C.T.Toll3C, C.T.Toll3D };
		const int N = B.Phase == 1 ? 1 : B.Phase == 2 ? 3 : 4;
		return Beat >= N ? -1 : B.Phase == 1 ? One[Beat] : B.Phase == 2 ? Two[Beat] : Three[Beat];
	}
	bool FSim::MoveBoss(double DX, double DY)
	{
		if (B.Kind >= 0) { const double X0 = B.X, Y0 = B.Y; if (Open(B.X + DX, B.Y, B.Radius)) B.X += DX; if (Open(B.X, B.Y + DY, B.Radius)) B.Y += DY; return B.X == X0 && B.Y == Y0; }
		double X = B.X + DX, Y = B.Y + DY; const double D = Len(X - Room.X, Y - Room.Y), M = Room.R - C.T.BossRadius; const bool bWall = D > M;
		if (bWall) { X = Room.X + (X - Room.X) / D * M; Y = Room.Y + (Y - Room.Y) / D * M; }
		B.X = X; B.Y = Y;
		return bWall;
	}
	void FSim::RingBell(double Strength) { Waves.push_back({ B.X, B.Y, C.T.BossRadius, C.T.WaveDamage * Strength, C.T.WaveSpeed, 0, Room.R * 2, false }); Say(EEvent::Toll, B.X, B.Y, 0, Strength >= 1); }
	void FSim::Interrupt(double Posture)
	{
		B.Posture += Posture; B.bEnded = false; Scythe = FScythe();
		if (B.Posture >= 100) { B.Posture = 0; Scythe = FScythe(); Go(EBoss::Broken); P.Riposte = C.T.BrokenRiposte; Say(EEvent::PostureBreak, B.X, B.Y, 0, true); }
		else Go(EBoss::Reel);
	}
	void FSim::HitBoss(double D, bool bHeavy, bool bArt, double Posture)
	{
		const double A = std::atan2(B.Y - P.Y, B.X - P.X);
		if (B.State == EBoss::Shift || B.State == EBoss::Flood) { Say(EEvent::Block, B.X, B.Y, A); return; }
		if (B.State == EBoss::Bait && !bArt)
		{
			// Vesna wanted that. The blade turns yours aside and she answers at once
			Stop = C.T.VesnaBaitStop; Start(EPlayer::Hurt); P.KX = -std::cos(P.Face) * C.T.VesnaBaitPush; P.KY = -std::sin(P.Face) * C.T.VesnaBaitPush; P.Slip = 0;
			Say(EEvent::Baited, B.X, B.Y, A); const int Answer = C.FindStrike("Answer");
			if (Answer >= 0) { Go(EBoss::String); B.String = { Answer }; B.Index = 0; BeginStrike(); }
			return;
		}
		if (B.Kind >= 0 && KindOf(B).Manner == EManner::Shield && B.bActive && P.Riposte <= 0 && (B.State == EBoss::Idle || B.State == EBoss::Rest) && std::fabs(Wrap(std::atan2(P.Y - B.Y, P.X - B.X) - B.Face)) < 1.15)
		{
			// His shield takes it. Heavy blows wear it down
			Stop = C.T.StopLight; P.Recoil = C.T.RecoilHeavy; B.Posture += (bHeavy ? 38 : 9) / KindOf(B).Poise; Say(EEvent::Shielded, B.X - std::cos(A) * B.Radius, B.Y - std::sin(A) * B.Radius, A, bHeavy);
			if (B.Posture >= 100) { B.Posture = 0; Go(EBoss::Broken); P.Riposte = C.T.BrokenRiposte; Say(EEvent::PostureBreak, B.X, B.Y, 0, true); }
			return;
		}
		if (B.Kind >= 0 && !B.bActive) { B.bActive = true; B.Wait = .6; D *= 2; Say(EEvent::Backstab, B.X, B.Y, A); }	// never saw it coming
		if (B.Kind < 0 && C.Foe == EFoe::Jailer)
		{
			// He learns. The same blow too often, and he is ready for it
			const int Blow = BlowNow(); if (Blow == B.Was) ++B.Same; else { B.Was = Blow; B.Same = 1; }
			if (B.Braced > 0 && Blow == B.BracedTo && B.State != EBoss::Broken) { Stop = C.T.StopLight; P.Recoil = C.T.RecoilHeavy; Say(EEvent::Deflected, B.X, B.Y, A); return; }
			if (B.Braced > 0 && Blow != B.BracedTo) B.Braced = 0;
			else if (B.Same >= int(C.T.JailerReads) && B.State != EBoss::Broken && B.State != EBoss::Reel) { B.Braced = C.T.JailerBrace; B.BracedTo = Blow; B.Same = 0; Say(EEvent::Braced, B.X, B.Y, A); }
		}
		double Extra = 0;
		if (!bArt)
		{
			if (P.Breath > 0 && Mind() > 10) D *= 1 + (Mind() - 10) * C.T.BreathPower;	// he lets go of what he held back
			if (C.Weapon.Behind != 1 && P.Riposte <= 0 && std::fabs(Wrap(std::atan2(P.Y - B.Y, P.X - B.X) - B.Face)) > 2.1) { D *= C.Weapon.Behind; Say(EEvent::Backstab, B.X, B.Y, A); }
			if (P.Slip > 0 && P.Riposte <= 0) { D *= C.T.SlipDamage; Extra = C.T.SlipPosture; Say(EEvent::Backstab, B.X, B.Y, A); }
			P.Slip = 0;
			if (C.Trait == ETrait::Counter) { D *= P.Counter > 0 || P.Riposte > 0 ? 1 + C.T.CounterMore : 1 + C.T.CounterFirst; P.Counter = 0; }
			if (C.Trait == ETrait::Pack) { D *= 1 + C.T.PackEach * P.Pack; P.Pack = std::min(int(C.T.PackMost), P.Pack + 1); P.PackT = C.T.PackTime; }
			if (C.Trait == ETrait::Gorge && P.State == EPlayer::Heavy && P.Gorge > 0) { D += P.Gorge; P.Gorge = 0; }
			if (C.Trait == ETrait::Charge && P.State == EPlayer::Heavy) Extra += C.T.ChargePosture * Charged();
			if (P.Fury > 0) D *= 1 + P.FuryMore;
			if (P.Riposte > 0) { D *= C.Weapon.Riposte; P.Riposte = 0; bHeavy = true; Say(EEvent::Riposte, B.X, B.Y, A, true); }
			D *= 1 + C.T.HeatHarder * Gift(EPrinciple::Heat) + C.T.AngerHarder * Gift(EPrinciple::Anger) * (1 - P.HP / MaxHP());
			if (Has(EPrinciple::Fire)) { B.Burn = C.T.FireBurnTime; B.BurnDamage = C.T.FireBurn * ArtPower() * Gift(EPrinciple::Fire); }
			P.Focus = std::min(MaxFocus(), P.Focus + (bHeavy ? C.T.FocusHeavy : C.T.FocusLight) * (1 + C.T.EssenceFocus * Gift(EPrinciple::Essentialism)));
			P.Recoil = bHeavy ? C.T.RecoilHeavy : C.T.RecoilLight;
			if (Over(C.Luck) > 0 && Rand() < std::min(C.T.LuckMost, C.T.LuckChance * Over(C.Luck))) { D *= C.T.LuckDamage; Say(EEvent::Backstab, B.X, B.Y, A); }
		}
		if (C.Trait == ETrait::Glass) D *= C.T.GlassGiven;
		if (C.Foe == EFoe::Oracle) D = Digest(D, bArt, Extra);
		Stop = bHeavy ? C.T.StopHeavy : C.T.StopLight;
		Say(EEvent::Hit, B.X - std::cos(A) * C.T.BossRadius * .8, B.Y - std::sin(A) * C.T.BossRadius * .8, A, bHeavy);
		// A heavy blow before the first toll hushes the bell
		if (B.State == EBoss::Toll && bHeavy && !B.Did && !bArt)
		{
			HurtBoss(D, 0);
			if (B.bAlive && B.State == EBoss::Toll) { Interrupt(C.T.PostureHush); Say(EEvent::Hush, B.X, B.Y); }
			return;
		}
		if (!bArt) Struck(D);
		HurtBoss(D, bArt ? Posture + Extra : (bHeavy ? C.T.PostureHeavy : C.T.PostureLight) * C.Weapon.Posture * (1 + C.T.ColdPosture * Gift(EPrinciple::Cold)) + Extra);
	}
	void FSim::HurtBoss(double D, double Posture)
	{
		Posture *= 1 + C.T.StillnessPosture * Over(C.Still);
		if (B.State == EBoss::Shift || !B.bAlive || B.bUnder || (B.State == EBoss::Flood && P.Inside <= 0)) return;
		B.HP -= D * (B.State == EBoss::Broken ? C.T.BrokenDamage : 1); B.Posture += Posture * (B.State == EBoss::Rest ? C.T.PostureRestScale : 1);
		if (B.Kind >= 0) B.Posture += Posture * (1 / std::max(.05, KindOf(B).Poise) - 1);
		if (B.State != EBoss::Broken && B.State != EBoss::Reel && B.Posture >= 100) { B.Posture = 0; Scythe = FScythe(); Go(EBoss::Broken); P.Riposte = C.T.BrokenRiposte; Say(EEvent::PostureBreak, B.X, B.Y, 0, true); }
		if (B.Kind >= 0) { if (B.HP <= 0) Fallen(); return; }
		if (B.Phase < 3 && B.HP < B.MaxHP * (B.Phase == 1 ? C.T.Phase2At : C.T.Phase3At)) { ++B.Phase; B.bPending = true; B.HP = std::max(B.HP, B.MaxHP * (B.Phase == 2 ? C.T.Phase2Floor : C.T.Phase3Floor)); }
		if (B.HP <= 0) { B.HP = 0; B.bAlive = false; if (C.T.FlaskStronger > 0) Brew = std::min(Brew + 1, int(C.T.FlaskBrews)); B.State = EBoss::Dead; B.T = 0; B.Alpha = 1; B.Dark = 0; ClearHazards(); bLock = false; P.Riposte = 0; if (Stage() + Points < 3) ++Points;
			if (Points > 0) { bBossGift = true; GiftOf = C.Gift; }
			if (C.Map.bOn) { if (C.Map.Zone == 0) J.bWon = true; J.Deeds |= DeedOf(); J.Essence += int(C.T.WardenEssence * (C.Map.Zone ? 1 + .5 * WardensDown() : 1)); }
			Say(EEvent::Won, B.X, B.Y, 0, true); }
	}
	void FSim::UpdateString(double Dt, double D, double A)
	{
		const FStrike& S = C.Strikes[B.String[B.Index]]; const double WindUp = StrikeWindUp(), FX = std::cos(B.Face), FY = std::sin(B.Face);
		if (B.T < WindUp)
		{
			if (B.T < WindUp - S.AimLock) B.Face = TurnTo(B.Face, A, S.TurnRate * Dt);
			if (S.Shape == EShape::Arc && D > S.Reach * .62 && B.T < WindUp - .12) { const double Chase = S.Chase > 0 ? S.Chase : C.T.BossStep; MoveBoss(FX * Chase * Dt, FY * Chase * Dt); }
			if (S.Shape == EShape::Leap)
			{
				const double H = WindUp - .45;
				if (B.T < H)
				{
					B.TX = P.X + P.VX * .3; B.TY = P.Y + P.VY * .3;
					const double DD = Len(B.TX - Room.X, B.TY - Room.Y), M = Room.R - C.T.BossRadius;
					if (B.Kind >= 0) { if (!Open(B.TX, B.TY, B.Radius)) { B.TX = B.X; B.TY = B.Y; } } else if (DD > M) { B.TX = Room.X + (B.TX - Room.X) / DD * M; B.TY = Room.Y + (B.TY - Room.Y) / DD * M; }
					B.SX = B.X; B.SY = B.Y;
				}
				else { const double K = std::max(0.0, std::min(1.0, (B.T - H) / .45)), E = K * K * (3 - 2 * K); B.X = B.SX + (B.TX - B.SX) * E; B.Y = B.SY + (B.TY - B.SY) * E; }
			}
			if (S.Shape == EShape::Circle) { B.TX = B.X + FX * S.Offset; B.TY = B.Y + FY * S.Offset; }
			return;
		}
		if (B.T < WindUp + S.Active)
		{
			if (!B.bSwung) { B.bSwung = true; Say(EEvent::BossSwing, B.X, B.Y, B.Face, true);
				if (S.Shape == EShape::Arc) for (double L = C.T.BossRadius; L <= S.Reach; L += 6) if (!Open(B.X + FX * L, B.Y + FY * L, 0)) { Say(EEvent::BossWall, B.X + FX * L, B.Y + FY * L, B.Face, true); break; }
				if (S.Casts == ESpell::Bones) { const int Group = ++Groups; for (int I = 0; I < (B.Phase >= 2 ? 3 : 1); ++I) BoneLine(B.Face + (I == 1 ? 1 : I == 2 ? -1 : 0) * C.T.CorvaneBoneSpread, Group); Say(EEvent::Plant, B.X, B.Y, B.Face); }
				if (S.Casts == ESpell::Scythe) { Scythe = FScythe(); Scythe.bOut = true; Scythe.X = B.X; Scythe.Y = B.Y; Scythe.Way = B.Face; Scythe.Side = Rand() < .5 ? 1 : -1; Say(EEvent::Hurl, B.X, B.Y, B.Face); }
				if (S.Casts == ESpell::Course) Dish(B.Serving);
			}
			if (S.Lunge > 0)
			{
				const double Speed = S.Lunge * (S.Shape == EShape::Dash ? BossPace() : 1) * Dt;
				if (MoveBoss(FX * Speed, FY * Speed) && S.Shape == EShape::Dash && !B.Did) { B.Did = 1; Say(EEvent::Slam, B.X, B.Y); }
			}
			if (!B.bHit)
			{
				if (S.Shape == EShape::Circle || S.Shape == EShape::Leap)
				{
					B.bHit = true; Say(EEvent::Slam, B.TX, B.TY, 0, true);
					if (Len(P.X - B.TX, P.Y - B.TY) < S.Radius + C.T.BodyRadius * .4) HurtP(S.Damage * (B.Kind >= 0 ? C.T.FoeDamage : 1), B.TX, B.TY, false, false);
				}
				else if (S.Reach > 0 && InArc(B.X, B.Y, C.T.BossRadius, B.Face, P.X, P.Y, C.T.BodyRadius, S.Reach, S.Arc)) 
				{
					B.bHit = true; const double Before = P.HP; HurtP(S.Damage * (B.Kind >= 0 ? C.T.FoeDamage : 1), B.X, B.Y, true, S.bParryable);
					if (S.bDrains && B.State == EBoss::String && P.HP < Before - 5) { B.HP = std::min(B.MaxHP * (B.Phase == 1 ? 1 : B.Phase == 2 ? C.T.Phase2At : C.T.Phase3At), B.HP + B.MaxHP * C.T.CorvaneDrain); Say(EEvent::Drained, P.X, P.Y, B.Face); }
				}
			}
			return;
		}
		if (S.BellPhase > 0 && !B.bEnded) { B.bEnded = true; if (B.Phase >= S.BellPhase) RingBell(C.T.WaveQuiet); }
		if (S.FirePhase > 0 && !B.bEnded)
		{
			B.bEnded = true;
			if (B.Phase >= S.FirePhase) for (int I = 0; I < 6; ++I) { const double Q = I / 6.0 * 6.283; Fires.push_back({ B.X + std::cos(Q) * C.T.VesnaWhirlSpread, B.Y + std::sin(Q) * C.T.VesnaWhirlSpread, C.T.VesnaWhirlRadius, C.T.VesnaWhirlLife, .1 }); }
		}
		if (S.Casts == ESpell::Scythe) { Go(EBoss::Await); return; }
		if (S.bBlinks) { Go(EBoss::Blink); Say(EEvent::Vanish, B.X, B.Y); return; }
		if (B.T >= WindUp + S.Active + S.Gap)
		{
			if (B.Index < int(B.String.size()) - 1 && P.State != EPlayer::Dead) { ++B.Index; B.T = 0; B.bHit = B.bSwung = B.bEnded = false; B.Did = 0; BeginStrike(); }
			else { B.bEnded = false; ++B.Used; RestBoss(S.Recover + C.T.BossStringRest * double(B.String.size() - 1)); }
		}
	}
	void FSim::UpdateBoss(double Dt)
	{
		const FTuning& T = C.T;
		B.HPShown = B.HPShown > B.HP ? std::max(B.HP, B.HPShown - 90 * Dt) : B.HP;
		if (!B.bAlive) { B.T += Dt; return; }
		if (!B.bActive) return;
		B.T += Dt; B.FightTime += Dt;
		if (B.State != EBoss::Rest) B.Posture = std::max(0.0, B.Posture - T.PostureDecay * Dt);
		if (P.State == EPlayer::Heal && !B.bSawHeal) { B.bSawHeal = true; if (B.PunishAfter < Now) { B.Wait = std::min(B.Wait, T.BossPunish); B.PunishAfter = Now + T.BossPunishEvery; } }
		if (P.State != EPlayer::Heal) B.bSawHeal = false;
		const auto Shift = [&] { B.bPending = false; Go(EBoss::Shift); Say(EEvent::Phase, B.X, B.Y, 0, true); };
		switch (B.State)
		{
		case EBoss::Rest:
			if (B.bPending && B.T > .25) { Shift(); return; }
			if (B.T >= B.Rest) { Go(EBoss::Idle); B.Wait = (T.BossWaitBase + Rand() * T.BossWaitExtra) * C.Level.BossRest / BossPace(); }
			return;
		case EBoss::Reel: if (B.T > T.ReelTime) { Go(EBoss::Idle); B.Wait = .5; } return;
		case EBoss::Broken: if (B.T > T.BrokenTime) { Go(EBoss::Idle); B.Wait = .5; } return;
		case EBoss::Idle: if (B.bPending) { Shift(); return; } break;
		default: break;
		}
		const double D = Len(B.X - P.X, B.Y - P.Y), A = std::atan2(P.Y - B.Y, P.X - B.X);
		if (B.State == EBoss::String) { UpdateString(Dt, D, A); return; }
		if (C.Foe == EFoe::Vesna) { UpdateVesna(Dt, D, A); return; }
		if (C.Foe == EFoe::Corvane) { UpdateCorvane(Dt, D, A); return; }
		if (C.Foe == EFoe::Oracle) { UpdateOracle(Dt, D, A); return; }
		// ---------- Ossric ----------
		if (B.State == EBoss::Shift)
		{
			if (B.T > .7 && !B.Did) { B.Did = 1; RingBell(1); }
			if (B.T > 1.35 && B.Did == 1) { B.Did = 2; RingBell(1); }
			if (B.T > 2.1) { if (B.Phase == 3 && T.FloodTime > 0 && C.Foe == EFoe::Ossric) { Go(EBoss::Flood); FloodTick = 0; Say(EEvent::Flood, B.X, B.Y, 0, true); } else RestBoss(.5); }
			return;
		}
		if (B.State == EBoss::Flood)
		{
			// He kneels, and everything the bell ever drank comes back up through the floor. The only dry place is inside him
			if (P.Inside <= 0) B.Face = TurnTo(B.Face, A, T.BossTurnRate * Dt);
			FloodTick -= Dt; const double Edge = FloodEdge();
			if (Edge >= 0 && D > Edge + T.BodyRadius && P.Inside <= 0 && FloodTick <= 0) { FloodTick = T.FloodEvery; Cause = "Flood"; Scald(T.FloodDamage); }
			if (B.T > T.FloodTime) RestBoss(T.FloodRest);
			return;
		}
		if (B.State == EBoss::Toll)
		{
			B.Face = TurnTo(B.Face, A, 1.5 * Dt);
			const double Next = Tolls(B.Did);
			if (Next >= 0 && B.T >= Next)
			{
				++B.Did; RingBell(1);
				// Once the bell cracks, the two braziers farthest from you answer it
				if (B.Phase >= 2 && B.Did == 1)
				{
					std::vector<std::pair<double, double>> Far;
					for (double Q : Braziers) Far.push_back({ Room.X + std::cos(Q) * (Room.R - BrazierInset), Room.Y + std::sin(Q) * (Room.R - BrazierInset) });
					std::stable_sort(Far.begin(), Far.end(), [&](const auto& M, const auto& N) { return Len(M.first - P.X, M.second - P.Y) > Len(N.first - P.X, N.second - P.Y); });
					for (int I = 0; I < 2; ++I) Waves.push_back({ Far[I].first, Far[I].second, 4, T.EchoDamage, T.EchoSpeed, T.EchoWait, T.EchoReach, false });
				}
			}
			int Last = 0; while (Tolls(Last + 1) >= 0) ++Last;
			if (B.T > Tolls(Last) + .35) RestBoss(T.TollRest);
			return;
		}
		B.Face = TurnTo(B.Face, A, T.BossTurnRate * Dt);
		if (D > T.BossRadius + T.BodyRadius + 28) MoveBoss(std::cos(B.Face) * T.BossSpeed * BossPace() * Dt, std::sin(B.Face) * T.BossSpeed * BossPace() * Dt);
		B.Wait -= Dt;
		if (T.Brain > 0 && Habits.Rush > 1 && D > 200 && B.Wait > 0 && B.Wait < T.RushCut && B.RushAfter <= Now) { B.Wait = 0; B.RushAfter = Now + T.RushEvery; }
		if (B.Wait > 0 || P.State == EPlayer::Dead) return;
		Choose(D, A);
	}
	// Choose what to do next, avoiding the last choice when there are others
	void FSim::Choose(double D, double A)
	{
		const bool bNear = D < C.T.BossNear, bBehind = std::fabs(Wrap(A - B.Face)) > 1.6 && D < C.T.BossElbowReach, bHeal = P.State == EPlayer::Heal;
		std::vector<std::pair<int, double>> Options;
		for (size_t I = 0; I < C.Strings.size(); ++I)
		{
			const FCombo& S = C.Strings[I];
			if (S.bPunishHeal != bHeal || B.Phase < S.MinPhase || B.Phase > S.MaxPhase) continue;
			if (S.Does == EBoss::Choir && !Graves.empty()) continue;
			if (S.Does == EBoss::Inhale && (B.Smelled == NoFood || B.Eaten != NoFood || Now <= B.FullUntil)) continue;
			if (S.Does == EBoss::Serve && B.Eaten == NoFood) continue;
			const double Weight = ((bNear ? S.Near : S.Far) + (bBehind ? S.Behind : 0)) * Taste(S) * (Habits.Blocks > C.T.VesnaGuardHabit ? S.Blocks : 1);
			if (Weight > 0) Options.push_back({ int(I), Weight });
		}
		if (Options.size() > 2 && !B.Last.empty())
		{
			const std::string Last = B.Last.back();
			Options.erase(std::remove_if(Options.begin(), Options.end(), [&](const auto& O) { return C.Strings[O.first].Memory == Last; }), Options.end());
		}
		double Sum = 0; for (const auto& O : Options) Sum += O.second;
		double Roll = Rand() * Sum;
		if (Options.empty()) return;
		int Picked = Options[0].first;
		for (const auto& O : Options) if ((Roll -= O.second) < 0) { Picked = O.first; break; }
		const FCombo& S = C.Strings[Picked];
		B.Last.push_back(S.Memory); if (B.Last.size() > 3) B.Last.erase(B.Last.begin());
		if (S.Does == EBoss::Blink) { B.Blinks = B.Phase == 3 ? 3 : 1; Say(EEvent::Vanish, B.X, B.Y); }
		if (S.Does == EBoss::Bury) { B.Blinks = 0; Say(EEvent::Sink, B.X, B.Y); }
		if (S.Does == EBoss::Serve) { ServeUp(B.Eaten); return; }
		if (S.Does == EBoss::Inhale) { B.Moves = 0; Say(EEvent::Inhale, B.X, B.Y, B.Face); }
		if (S.Strikes.empty()) Go(S.Does);
		else { Go(EBoss::String); B.String = S.Strikes; B.Index = 0; BeginStrike(); }
	}
	// ---------- Vesna: fast, reads you, punishes greed. Her raised guard is bait ----------
	void FSim::UpdateFire(double Dt)
	{
		const FTuning& T = C.T;
		for (size_t I = 0; I < Bombs.size(); )
		{
			FBomb M = Bombs[I]; M.T += Dt; Bombs[I].T = M.T;
			if (M.T < M.Time) { ++I; continue; }
			Bombs.erase(Bombs.begin() + long(I));
			Fires.push_back({ M.TX, M.TY, T.VesnaBombRadius, T.VesnaBombLife, 0 }); Say(EEvent::Bomb, M.TX, M.TY, 0, true);
			if (Len(P.X - M.TX, P.Y - M.TY) < T.VesnaBombRadius) HurtP(T.VesnaBombDamage, M.TX, M.TY, false, false);
		}
		for (FFire& F : Fires)
		{
			F.Life -= Dt; F.Tick -= Dt;
			if (F.Tick <= 0 && P.State != EPlayer::Dead && !P.bSafe && Len(P.X - F.X, P.Y - F.Y) < F.R) { F.Tick = T.VesnaFireEvery; Scald(T.VesnaFireDamage); }
		}
		Fires.erase(std::remove_if(Fires.begin(), Fires.end(), [](const FFire& F) { return F.Life <= 0; }), Fires.end());
	}
	void FSim::UpdateVesna(double Dt, double D, double A)
	{
		const FTuning& T = C.T; const double FX = std::cos(B.Face), FY = std::sin(B.Face);
		if (B.Dark > 0) B.Dark = std::min(1.0, B.Dark + Dt * 1.5);
		const auto Darken = [&] { B.Dark = .01; B.Used = 0; Say(EEvent::Dark, B.X, B.Y); };
		switch (B.State)
		{
		case EBoss::Shift:
			if (B.T >= .7 && !B.Did)
			{
				B.Did = 1; B.Used = 0; if (B.Phase == 3) Darken();
				const int N = B.Phase == 2 ? 6 : 8; const double R = B.Phase == 2 ? T.VesnaFlareSpread2 : T.VesnaFlareSpread3;
				for (int I = 0; I < N; ++I) { const double Q = double(I) / N * 6.283; Fires.push_back({ B.X + std::cos(Q) * R, B.Y + std::sin(Q) * R, T.VesnaFlareRadius, T.VesnaFlareLife, 0 }); }
				Say(EEvent::Flare, B.X, B.Y, 0, true);
			}
			if (B.T > 1.8) RestBoss(.4);
			return;
		case EBoss::Bait:	// hitting it is a mistake, waiting it out is an opening
			B.Face = TurnTo(B.Face, A, 6 * Dt);
			if (D < 150) MoveBoss(-FX * T.VesnaBaitBack * Dt, -FY * T.VesnaBaitBack * Dt);
			if (B.T > T.VesnaBaitTime) RestBoss(T.VesnaBaitRest);
			return;
		case EBoss::Hop:
			MoveBoss(-FX * T.VesnaHopSpeed * Dt, -FY * T.VesnaHopSpeed * Dt);
			if (B.T > T.VesnaHopTime) Go(EBoss::Throw);
			return;
		case EBoss::Throw:
			B.Face = TurnTo(B.Face, A, 5 * Dt);
			if (B.T >= T.VesnaThrowAt && !B.Did)
			{
				B.Did = 1; const int N = B.Phase >= 2 ? 3 : 1; const double Side = A + 1.5707963267948966, Offs[] = { 0, T.VesnaBombSpread, -T.VesnaBombSpread };
				for (int I = 0; I < N; ++I)
				{
					double X = P.X + P.VX * T.VesnaBombLead + std::cos(Side) * Offs[I], Y = P.Y + P.VY * T.VesnaBombLead + std::sin(Side) * Offs[I];
					const double DD = Len(X - Room.X, Y - Room.Y), M = Room.R - 40;
					if (DD > M) { X = Room.X + (X - Room.X) / DD * M; Y = Room.Y + (Y - Room.Y) / DD * M; }
					Bombs.push_back({ B.X, B.Y, X, Y, 0, T.VesnaBombTime + I * T.VesnaBombStagger });
				}
				Say(EEvent::Lob, B.X, B.Y);
			}
			if (B.T > T.VesnaThrowTime)
			{
				const int Stab = C.FindStrike("Stab");
				if (B.Phase >= 2 && Stab >= 0 && Rand() < .5) { Go(EBoss::String); B.String = { Stab }; B.Index = 0; BeginStrike(); }
				else RestBoss(.65);
			}
			return;
		case EBoss::Blink:
			if (B.T < T.VesnaBlinkOut) { B.Alpha = 1 - B.T / T.VesnaBlinkOut; return; }
			if (!B.Did)
			{
				B.Did = 1; const double Back = P.Face + 3.14159265358979323846 + (Rand() - .5) * 1.6;
				B.X = P.X + std::cos(Back) * T.VesnaBlinkBehind; B.Y = P.Y + std::sin(Back) * T.VesnaBlinkBehind; MoveBoss(0, 0);
				B.Face = std::atan2(P.Y - B.Y, P.X - B.X); Say(EEvent::Appear, B.X, B.Y);
			}
			B.Alpha = std::min(1.0, (B.T - T.VesnaBlinkOut) / (T.VesnaBlinkIn - T.VesnaBlinkOut));
			if (B.T > T.VesnaBlinkIn)
			{
				--B.Blinks; Go(EBoss::String); B.Index = 0;
				if (B.Blinks > 0) B.String = { C.FindStrike("BlinkCut") }; else B.String = { C.FindStrike("BlinkEnd"), C.FindStrike("CutBack") };
				BeginStrike();
			}
			return;
		case EBoss::Relight:	// in the dark she has to stop and light her lamp again. That is your chance
			if (B.T > T.VesnaRelightAt && !B.Did) { B.Did = 1; B.Dark = 0; B.Used = 0; Say(EEvent::Relit, B.X, B.Y); }
			if (B.T > T.VesnaRelightTime) { Go(EBoss::Idle); B.Wait = .4; }
			return;
		default: break;
		}
		B.Face = TurnTo(B.Face, A, T.BossTurnRate * Dt);
		if (B.Phase == 3)
		{
			if (B.Dark > 0 && B.Used >= T.VesnaRelightAfter) { Go(EBoss::Relight); return; }
			if (B.Dark <= 0 && B.Used >= T.VesnaDarkAfter) Darken();
		}
		// She never stands still: in to fighting distance, then around you
		if (D > T.VesnaClose) MoveBoss(FX * T.BossSpeed * BossPace() * Dt, FY * T.BossSpeed * BossPace() * Dt);
		else { const double S = A + 1.5707963267948966 * B.Dir; if (MoveBoss(std::cos(S) * T.VesnaCircle * Dt, std::sin(S) * T.VesnaCircle * Dt)) B.Dir = -B.Dir; }
		B.Wait -= Dt;
		if (B.Wait > 0 || P.State == EPlayer::Dead) return;
		if (Rand() < .4) B.Dir = -B.Dir;
		Choose(D, A);
	}
	// ---------- Corvane: reach and patience. He throws his scythe, then goes under the floor ----------
	void FSim::BoneLine(double Way, int Group)
	{
		const FTuning& T = C.T;
		for (int I = 0; I < int(T.CorvaneBoneCount); ++I)
		{
			const double Far = T.CorvaneBoneFirst + I * T.CorvaneBoneGap, X = B.X + std::cos(Way) * Far, Y = B.Y + std::sin(Way) * Far;
			if (Len(X - Room.X, Y - Room.Y) > Room.R - 10) break;
			Bones.push_back({ X, Y, -I * T.CorvaneBoneStagger, T.CorvaneBoneWarn, T.CorvaneBoneRadius, Group, false, false });
		}
	}
	void FSim::BoneRing(double Far, int Count, double Delay)
	{
		const int Group = ++Groups;
		for (int I = 0; I < Count; ++I)
		{
			const double Q = double(I) / Count * 6.283185307179586, X = B.X + std::cos(Q) * Far, Y = B.Y + std::sin(Q) * Far;
			if (Len(X - Room.X, Y - Room.Y) <= Room.R - 10) Bones.push_back({ X, Y, -Delay, C.T.CorvaneRingWarn, C.T.CorvaneRingRadius, Group, false, false });
		}
	}
	void FSim::UpdateGrave(double Dt)
	{
		const FTuning& T = C.T;
		for (FBone& N : Bones)
		{
			N.T += Dt; if (N.T < N.Warn || N.bUp) continue;
			N.bUp = true; Say(EEvent::Bone, N.X, N.Y);
			if (N.bSpent || P.State == EPlayer::Dead || Len(P.X - N.X, P.Y - N.Y) >= N.R + T.BodyRadius * .6) continue;
			for (FBone& O : Bones) if (O.Group == N.Group) O.bSpent = true;	// rolled through or not, this group is done with you
			Cause = "Bones"; HurtP(T.CorvaneBoneDamage, N.X, N.Y, false, false);
		}
		Bones.erase(std::remove_if(Bones.begin(), Bones.end(), [](const FBone& N) { return N.T > N.Warn + 1; }), Bones.end());
		const bool bSwing = P.State == EPlayer::Light || P.State == EPlayer::Heavy;
		for (FGrave& G : Graves)
		{
			G.T += Dt; if (G.T < T.CorvaneGraveWait) continue;
			const double A = std::atan2(P.Y - G.Y, P.X - G.X), K = std::min(1.0, Dt * T.CorvaneGraveTurn);
			G.VX += (std::cos(A) * T.CorvaneGraveSpeed - G.VX) * K; G.VY += (std::sin(A) * T.CorvaneGraveSpeed - G.VY) * K; G.X += G.VX * Dt; G.Y += G.VY * Dt;
			if (bSwing && P.T >= Move().WindUp && P.T < Move().WindUp + Move().Active && InArc(P.X, P.Y, T.BodyRadius, P.Face, G.X, G.Y, 8, Move().Reach, Move().Arc)) { G.T = 99; P.Focus = std::min(MaxFocus(), P.Focus + T.CorvaneGraveFocus); Say(EEvent::GraveOut, G.X, G.Y, P.Face, true); }
			else if (P.State != EPlayer::Dead && !P.bSafe && Len(P.X - G.X, P.Y - G.Y) < T.BodyRadius + 12) { G.T = 99; Say(EEvent::GraveOut, G.X, G.Y); Cause = "Grave light"; HurtP(T.CorvaneGraveDamage, G.X, G.Y, false, false); }
		}
		Graves.erase(std::remove_if(Graves.begin(), Graves.end(), [&](const FGrave& G) { return G.T >= T.CorvaneGraveLife; }), Graves.end());
		if (!Scythe.bOut) return;
		// It flies out in a curve and comes home, a threat both ways
		FScythe& S = Scythe; S.T += Dt; const bool bOut = S.T < T.CorvaneScytheOut;
		if (bOut)
		{
			const double K = 1 - std::pow(1 - S.T / T.CorvaneScytheOut, 3), Q = S.Way + S.Side * (1 - K) * .5;
			S.X = S.FarX = B.X + std::cos(Q) * T.CorvaneScytheReach * K; S.Y = S.FarY = B.Y + std::sin(Q) * T.CorvaneScytheReach * K;
		}
		else
		{
			const double K = std::min(1.0, (S.T - T.CorvaneScytheOut) / (T.CorvaneScytheTime - T.CorvaneScytheOut)), E = K * K, Bow = S.Side * std::sin(K * 3.14159265358979323846) * T.CorvaneScytheCurve;
			S.X = S.FarX + (B.X - S.FarX) * E - std::sin(S.Way) * Bow; S.Y = S.FarY + (B.Y - S.FarY) * E + std::cos(S.Way) * Bow;
		}
		const int Leg = bOut ? 1 : 2; const bool bHome = S.T >= T.CorvaneScytheTime;
		if (S.Leg != Leg && S.T > .08 && P.State != EPlayer::Dead && Len(P.X - S.X, P.Y - S.Y) < T.CorvaneScytheRadius + T.BodyRadius) { S.Leg = Leg; Cause = "Thrown scythe"; HurtP(T.CorvaneScytheDamage, S.X, S.Y, true, true); }	// a parry knocks it back to him
		if (bHome && Scythe.bOut) { Scythe = FScythe(); Say(EEvent::Catch, B.X, B.Y); }
	}
	void FSim::UpdateCorvane(double Dt, double D, double A)
	{
		const FTuning& T = C.T; const double FX = std::cos(B.Face), FY = std::sin(B.Face);
		switch (B.State)
		{
		case EBoss::Await:
			B.Face = TurnTo(B.Face, A, 3 * Dt);
			if (!Scythe.bOut) RestBoss(T.CorvaneCatchRest);
			return;
		case EBoss::Shift:
			if (B.T >= T.CorvaneShiftAt && !B.Did) { B.Did = 1; BoneRing(T.CorvaneRing1, 9, 0); BoneRing(T.CorvaneRing2, 16, .35); Say(EEvent::Requiem, B.X, B.Y); }
			if (B.T > T.CorvaneShiftTime) { if (B.Phase == 3) { Go(EBoss::Bury); B.Blinks = 0; Say(EEvent::Sink, B.X, B.Y); } else RestBoss(.4); }
			return;
		case EBoss::Requiem:	// rings of bone, inside out or outside in. Watch the floor, not him
			if (B.T >= T.CorvaneRequiemAt && !B.Did)
			{
				B.Did = 1; std::vector<double> Far = { T.CorvaneRing1 }; if (B.Phase == 3) Far.push_back(T.CorvaneRingMid);
				Far.push_back(B.Phase == 3 ? T.CorvaneRingFar : T.CorvaneRing2); if (Rand() < .5) std::reverse(Far.begin(), Far.end());
				for (size_t I = 0; I < Far.size(); ++I) BoneRing(Far[I], int(std::lround(Far[I] / 10.5)), double(I) * T.CorvaneRingEvery);
				Say(EEvent::Requiem, B.X, B.Y, 0, true);
			}
			if (B.T > T.CorvaneRequiemTime) RestBoss(T.CorvaneRequiemRest);
			return;
		case EBoss::Choir:
			if (B.T >= T.CorvaneChoirAt && !B.Did)
			{
				B.Did = 1; const int N = int(B.Phase == 3 ? T.CorvaneChoirCount3 : T.CorvaneChoirCount2);
				for (int I = 0; I < N; ++I) { const double Q = double(I) / N * 6.283; Graves.push_back({ B.X + std::cos(Q) * 90, B.Y + std::sin(Q) * 90, 0, 0, -I * .25 }); }
				Say(EEvent::Choir, B.X, B.Y);
			}
			if (B.T > T.CorvaneChoirTime) RestBoss(T.CorvaneChoirRest);
			return;
		case EBoss::Bury:	// he sinks into the floor and comes up under your feet three times, then stands there spent
		{
			if (B.T < T.CorvaneSink) return;
			B.bUnder = true; const double K = B.T - T.CorvaneSink - B.Blinks * T.CorvaneBuryEvery;
			if (K < T.CorvaneBuryAim)
			{
				double X = P.X + P.VX * .12, Y = P.Y + P.VY * .12; const double DD = Len(X - Room.X, Y - Room.Y), M = Room.R - T.BossRadius;
				if (DD > M) { X = Room.X + (X - Room.X) / DD * M; Y = Room.Y + (Y - Room.Y) / DD * M; }
				B.X = B.TX = X; B.Y = B.TY = Y;
			}
			else if (K > T.CorvaneBuryRise)
			{
				++B.Blinks; Say(EEvent::Emerge, B.TX, B.TY, 0, true);
				if (Len(P.X - B.TX, P.Y - B.TY) < T.CorvaneBuryRadius) { Cause = "From below"; HurtP(T.CorvaneBuryDamage, B.TX, B.TY, false, false); }
				if (B.Blinks >= int(T.CorvaneBuryCount)) { B.Face = A; RestBoss(T.CorvaneBuryRest); }
			}
			return;
		}
		default: break;
		}
		B.Face = TurnTo(B.Face, A, T.BossTurnRate * Dt);
		if (D > T.CorvaneClose) MoveBoss(FX * T.BossSpeed * BossPace() * Dt, FY * T.BossSpeed * BossPace() * Dt);
		else { const double S = A + 1.5707963267948966 * B.Dir; if (MoveBoss(std::cos(S) * T.CorvaneCircle * Dt, std::sin(S) * T.CorvaneCircle * Dt)) B.Dir = -B.Dir; }
		B.Wait -= Dt;
		if (B.Wait > 0 || P.State == EPlayer::Dead) return;
		if (Rand() < .4) B.Dir = -B.Dir;
		Choose(D, A);
	}
	// ---------- The Glutted Oracle: he eats the last attack you used and serves it back ----------
	double FSim::Digest(double D, bool bArt, double& Posture)
	{
		if (B.Eaten == NoFood || B.State == EBoss::Inhale) return D;
		bool bSame = false;
		if (!bArt) bSame = B.Eaten == (P.State == EPlayer::Heavy ? HeavyFood : LightFood);
		else if (!P.bShot) for (EPrinciple Which : Parts(P.Art)) bSame |= B.Eaten == int(Which);
		if (std::fabs(Wrap(std::atan2(P.Y - B.Y, P.X - B.X) - B.Face)) < C.T.OracleBellyArc && ++B.Belly >= int(C.T.OracleBelly))
		{
			B.Serving = B.Eaten; B.Eaten = NoFood; B.Belly = 0; B.FullUntil = Now + C.T.OracleFullFor; Posture += C.T.OracleSpitPosture;
			Say(EEvent::SpitUp, B.X, B.Y, B.Face);
		}
		return bSame ? D * C.T.OracleResist : D;
	}
	void FSim::ServeUp(int Food)
	{
		const FCombo* Meal = nullptr;
		for (const char* Name : { FoodName(Food), "Course" }) for (const FCombo& S : C.Strings) if (!Meal && S.Memory == Name) Meal = &S;
		if (!Meal || Meal->Strikes.empty()) return;
		B.Serving = Food; Go(EBoss::String); B.String = Meal->Strikes; B.Index = 0; Say(EEvent::Serve, B.X, B.Y, B.Face); BeginStrike();
	}
	void FSim::Dish(int Food)
	{
		const FTuning& T = C.T; Say(EEvent::Course, B.X, B.Y, B.Face);
		if (Food == int(EPrinciple::Fire))
		{
			for (int K = -1; K <= 1; ++K) for (int I = 0; I < int(T.OracleFireCount); ++I)
			{
				const double Q = B.Face + K * T.OracleFireSpread, Far = T.OracleFireFirst + I * T.OracleFireGap, X = B.X + std::cos(Q) * Far, Y = B.Y + std::sin(Q) * Far;
				if (Len(X - Room.X, Y - Room.Y) < Room.R - 8) Fires.push_back({ X, Y, T.OracleFireRadius, T.OracleFireLife, T.OracleFireWarn + I * .07 });
			}
		}
		else if (Food == int(EPrinciple::Heat))
		{
			for (int I = 0; I < int(T.OracleSunCount); ++I) { const double Q = B.Face + (I - (T.OracleSunCount - 1) / 2) * T.OracleSunSpread; Bolts.push_back({ B.X + std::cos(Q) * 40, B.Y + std::sin(Q) * 40, std::cos(Q) * T.OracleSunSpeed, std::sin(Q) * T.OracleSunSpeed, T.OracleSunLife }); }
		}
		else if (Food == int(EPrinciple::Anger)) { for (int I = 0; I < 2; ++I) Waves.push_back({ B.X, B.Y, T.BossRadius, T.OracleRageDamage, T.WaveSpeed, .35 + I * T.OracleRageGap, Room.R * 2, false }); }
		else if (Food == int(EPrinciple::Water))
		{
			B.HP = std::min(B.MaxHP * (B.Phase == 1 ? 1 : B.Phase == 2 ? T.Phase2At : T.Phase3At), B.HP + B.MaxHP * T.OracleDrink);
			Waves.push_back({ B.X, B.Y, T.BossRadius, T.OracleTideDamage, T.OracleTideSpeed, 0, T.OracleTideReach, false });
		}
		else if (Food == int(EPrinciple::Cold)) { const double Far[] = { T.OracleRime1, T.OracleRime2, T.OracleRime3 }; for (int I = 0; I < 3; ++I) BoneRing(Far[I], int(std::lround(Far[I] / 11)), I * T.OracleRimeGap); }
		else if (Food == int(EPrinciple::Stillness)) P.Slowed = T.OracleHold;
	}
	void FSim::UpdateBolts(double Dt)
	{
		for (FBolt& M : Bolts)
		{
			M.X += M.VX * Dt; M.Y += M.VY * Dt; M.Life -= Dt;
			if (!Open(M.X, M.Y, 0)) M.Life = 0;
			else if (P.State != EPlayer::Dead && !P.bSafe && Len(P.X - M.X, P.Y - M.Y) < C.T.BodyRadius + 3) { M.Life = 0; Cause = "Sunshot"; HurtP(C.T.OracleSunDamage, M.X - M.VX * .05, M.Y - M.VY * .05, false, false); }
			if (M.Life <= 0) Say(EEvent::ShotGone, M.X, M.Y);
		}
		Bolts.erase(std::remove_if(Bolts.begin(), Bolts.end(), [](const FBolt& M) { return M.Life <= 0; }), Bolts.end());
	}
	void FSim::UpdateOracle(double Dt, double D, double A)
	{
		const FTuning& T = C.T;
		switch (B.State)
		{
		case EBoss::Shift:
			if (B.T > T.OracleShiftAt && !B.Did)
			{
				B.Did = 1; B.FullUntil = 0; RingBell(1);
				if (B.Phase == 3) { B.Eaten = NoFood; B.Belly = B.Served = 0; if (!B.Menu) B.Menu = 1u << LightFood; }
			}
			if (B.T > T.OracleShiftTime) RestBoss(.4);
			return;
		case EBoss::Inhale:	// his breath drags you in. Get a different attack out before it ends and he eats that instead
			B.Face = TurnTo(B.Face, A, 3 * Dt);
			if (B.T < T.OracleInhaleAt && D > T.OraclePullStop && P.State != EPlayer::Dead && !P.bSafe) MoveP(-std::cos(A) * T.OraclePull * Dt, -std::sin(A) * T.OraclePull * Dt);
			if (B.T >= T.OracleInhaleAt && !B.Did) { B.Did = 1; B.Eaten = B.Serving = B.Smelled == NoFood ? LightFood : B.Smelled; B.Belly = 0; Say(EEvent::Ate, B.X, B.Y, B.Face, true); }
			if (B.T > T.OracleInhaleTime) { Go(EBoss::Idle); B.Wait = .5; }
			return;
		case EBoss::Fizz:
			if (B.T > T.OracleFizzAt && !B.Did) { B.Did = 1; B.HP = std::max(1.0, B.HP - B.MaxHP * T.OracleFizzCost); Say(EEvent::Misfire, B.X, B.Y, B.Face); }
			if (B.T > T.OracleFizzTime) RestBoss(.8);
			return;
		default: break;
		}
		B.Face = TurnTo(B.Face, A, T.BossTurnRate * Dt);
		if (D > T.BossRadius + T.BodyRadius + T.OracleClose) MoveBoss(std::cos(B.Face) * T.BossSpeed * BossPace() * Dt, std::sin(B.Face) * T.BossSpeed * BossPace() * Dt);
		B.Wait -= Dt;
		if (B.Wait > 0 || P.State == EPlayer::Dead) return;
		if (B.Phase == 3)
		{
			// Too full to think: stolen moves in a row, then he chokes on them
			if (B.Served >= int(T.OracleChokeAfter)) { B.Served = 0; Go(EBoss::Broken); P.Riposte = T.BrokenRiposte; Say(EEvent::PostureBreak, B.X, B.Y, 0, true); Say(EEvent::Choke, B.X, B.Y); return; }
			++B.Served; if (Rand() < T.OracleFizz) { Go(EBoss::Fizz); return; }
			std::vector<int> Known; for (int I = 0; I < Foods; ++I) if (B.Menu >> I & 1) Known.push_back(I);
			if (Known.empty()) Known.push_back(LightFood);
			ServeUp(Known[std::min(Known.size() - 1, size_t(Rand() * double(Known.size())))]); return;
		}
		// He never goes long without eating
		if (++B.Moves >= int(B.Phase == 1 ? T.OracleHungry1 : T.OracleHungry2) && B.Smelled != NoFood && B.Eaten == NoFood && Now > B.FullUntil) { B.Moves = 0; Go(EBoss::Inhale); Say(EEvent::Inhale, B.X, B.Y, B.Face); return; }
		Choose(D, A);
	}
	void FSim::UpdateWaves(double Dt)
	{
		for (size_t I = 0; I < Waves.size(); ++I)
		{
			FWave& W = Waves[I];
			if (W.Wait > 0) { W.Wait -= Dt; continue; }
			W.R += W.Speed * Dt;
			if (!W.bHit && P.State != EPlayer::Dead && std::fabs(Len(P.X - W.X, P.Y - W.Y) - W.R) < C.T.WaveWidth && P.bSafe && C.T.RingOnce > 0) { W.bHit = true; Refund(); }	// rolled through
			else if (!W.bHit && P.State != EPlayer::Dead && std::fabs(Len(P.X - W.X, P.Y - W.Y) - W.R) < C.T.WaveWidth && !P.bSafe) { W.bHit = true; HurtP(W.Damage, W.X, W.Y, false, false); }
		}
		Waves.erase(std::remove_if(Waves.begin(), Waves.end(), [](const FWave& W) { return W.R >= W.Most; }), Waves.end());
	}

	void FSim::Tick()
	{
		Now += Step;
		if (Stop > 0) { Stop -= Step; return; }
		Cause = "";
		UpdateHabits();
		RollHabit *= std::exp(-Step / 10);
		if (P.State != EPlayer::Cast) TakeUp();
		Focus();
		UpdatePlayer();
		UpdateArts();
		Unfocus(); if (C.Map.bOn) WakeWarden();
		if (C.bBook && P.State != EPlayer::Dead) P.Focus = std::min(std::max(P.Focus, MaxFocus()), P.Focus + C.T.SpellRegen * Step);
		const double World = Step * (P.Breath > 0 ? C.T.BreathSlow : P.Perfect > 0 ? C.T.PerfectSlow : 1);
		if (P.Slowed > 0) P.Slowed -= Step;
		if (C.Foe == EFoe::Vesna || C.Foe == EFoe::Oracle) UpdateFire(World);
		if (C.Foe == EFoe::Corvane || C.Foe == EFoe::Oracle) UpdateGrave(World);
		if (C.Foe == EFoe::Oracle) UpdateBolts(World);
		UpdateBoss(World * (B.Chill > 0 ? C.T.ChillSlow : 1));
		UpdateWaves(World);
		if (C.Map.bOn) { if (C.Foe != EFoe::Vesna) UpdateFire(World); B.Braced = std::max(0.0, B.Braced - World); UpdateFoes(World); }
	}
}
#include "BoaRoute.inl"

