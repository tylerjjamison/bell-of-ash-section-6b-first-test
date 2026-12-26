// Plays the whole way from the first ember to the silver gate with a simple player, and checks the rules of the world. Usage: route_test <Data folder>
// g++ -std=c++20 -I Tests/boa_parity -I Plugins/BellOfAshEvolution/Source/BellOfAshEvolution/Public Tests/route_test.cpp Plugins/BellOfAshEvolution/Source/BellOfAshEvolution/Private/BoaRules.cpp -o route_test && ./route_test Plugins/BellOfAshEvolution/Data
#include "boa_parity/load.h"
#include <cmath>
using namespace Boa;
static int Checks = 0, Failed = 0;
static void Check(bool bOk, const std::string& What) { ++Checks; if (!bOk) { ++Failed; std::printf("FAILED: %s\n", What.c_str()); } }
static double Far(double X, double Y) { return std::hypot(X, Y); }
struct FRun { int Deaths = 0, Killed = 0, Steps = 0; double Hurt = 0; bool bStuck = false; };
// Walks to a point, stopping to fight whoever is awake. Returns false if it takes far too long
static bool WalkTo(FSim& S, double X, double Y, FRun& R, bool bFight = true)
{
	const int Most = 60 * 150; double Last = 1e9; int Still = 0;
	for (int I = 0; I < Most; ++I)
	{
		++R.Steps; S.MoveX = S.MoveY = 0; S.Guard(false); S.Dodge(false); FBoss* E = nullptr; double Near = 230;
		for (FBoss& F : S.Foes) if (F.bAlive && F.bActive && Far(F.X - S.P.X, F.Y - S.P.Y) < Near) { Near = Far(F.X - S.P.X, F.Y - S.P.Y); E = &F; }
		if (S.P.HP < S.MaxHP() * .45 && S.P.Flasks > 0 && Near > 80) S.Press(EAct::Flask);
		if (bFight && E)
		{
			if (!S.bLock) S.ToggleLock();
			const bool bComing = E->State == EBoss::String && E->T > S.StrikeWindUp(*E) - .16 && E->T < S.StrikeWindUp(*E) + .05;
			if (bComing && Near < 95) { S.MoveX = -(E->Y - S.P.Y) / Near; S.MoveY = (E->X - S.P.X) / Near; S.Dodge(true); }
			else if (Near > 62) { S.MoveX = (E->X - S.P.X) / Near; S.MoveY = (E->Y - S.P.Y) / Near; }
			else if (S.P.State == EPlayer::Idle && S.P.Stamina > 30) S.Press(I % 5 == 0 ? EAct::Heavy : I % 7 == 0 ? EAct::Art : EAct::Light);
		}
		else
		{
			const double D = Far(X - S.P.X, Y - S.P.Y); if (D < 26) { S.MoveX = S.MoveY = 0; return true; }
			double A = std::atan2(Y - S.P.Y, X - S.P.X); if (Still > 20) A += Still % 160 < 80 ? 1.2 : -1.2; S.MoveX = std::cos(A); S.MoveY = std::sin(A);
			if (I % 30 == 0) { Still = D > Last - 20 ? Still + 30 : 0; Last = D; }
		}
		S.Tick(); for (const FEvent& V : S.Events) { R.Killed += V.Kind == EEvent::FoeDown; if (V.Kind == EEvent::Died) { ++R.Deaths; S.Events.clear(); return false; } } S.Events.clear();
	}
	R.bStuck = true; for (FBoss& F : S.Foes) if (F.bAlive && Far(F.X - S.P.X, F.Y - S.P.Y) < 400) std::printf("  near %s %d at %.0f %.0f state %d active %d lock %d\n", S.KindOf(F).Name.c_str(), F.Spawn, F.X, F.Y, int(F.State), F.bActive, S.LockOn); return false;
}
static FSim World(const char* Dir, const std::string& Who = "Unbroken", int Level = 1) { FSim S; S.C = LoadBoa(Dir, Level, Who, "Jailer", true); S.C.bBook = true; S.Reset(7); S.Events.clear(); return S; }
int main(int, char** Arg)
{
	const char* D = Arg[1];
	{
		FSim S = World(D); Check(S.AreaNow() && S.AreaNow()->Name == "Graves", "you wake in the graves"); Check(S.EmberNear() == 0, "beside an ember"); Check(!S.B.bActive, "the Jailer waits");
		for (const FBoss& F : S.Foes) Check(S.Open(F.X, F.Y, F.Radius), "enemy " + std::to_string(F.Spawn) + " stands on open ground");
		for (auto* L : { &S.C.Map.Embers, &S.C.Map.Souls, &S.C.Map.Flasks }) for (const FSpot& P : *L) Check(S.Open(P.X, P.Y, 14), P.Name + " can be reached");
		FRun R; Check(!WalkTo(S, -1080, 510, R, false) || S.P.X < -1190, "the iron gate is shut"); 
	}
	{
		// The shield, the flank, and the back
		FSim S = World(D); S.Foes.resize(1); FBoss& F = S.Foes[0]; F.Kind = 2; F.Radius = 13; F.HP = F.MaxHP = 200; F.X = S.P.X + 60; F.Y = S.P.Y; F.bActive = true; F.Face = 3.14159; F.State = EBoss::Rest; F.Rest = 99; F.T = 0; S.P.Face = 0;
		S.Press(EAct::Light); for (int I = 0; I < 40; ++I) S.Tick(); Check(S.Foes[0].HP == 200, "a raised shield takes a blow from the front");
		S.Foes[0].Face = 0; S.Press(EAct::Light); for (int I = 0; I < 40; ++I) S.Tick(); Check(S.Foes[0].HP < 200, "and none from behind");
	}
	{
		// One swing, several enemies
		FSim S = World(D); S.Foes.resize(3); for (int I = 0; I < 3; ++I) { FBoss& F = S.Foes[size_t(I)]; F.Kind = 0; F.HP = F.MaxHP = 200; F.X = S.P.X + 48; F.Y = S.P.Y + (I - 1) * 30; F.bActive = true; F.State = EBoss::Rest; F.Rest = 99; F.T = 0; } S.P.Face = 0;
		S.Press(EAct::Heavy); double Was = 200; for (int I = 0; I < 70; ++I) S.Tick(); for (const FBoss& F : S.Foes) Check(F.HP < Was, "a wide swing hits everyone in it");
		Check(S.B.Kind < 0 && S.B.HP == S.B.MaxHP && S.C.T.BossRadius > 20, "and the warden is still himself");
	}
	{
		// Essence: earned, lost, found again. Levels cost what they should
		FSim S = World(D); S.J.Essence = 200; Check(S.J.Cost() == 60 && S.LevelUp(2) && S.J.Essence == 140 && S.J.Cost() == 120 && S.LevelUp(0) && !S.LevelUp(0), "levels cost 60, 120, 180"); S.J.Essence = 77; S.P.X += 200; S.P.HP = 1;
		S.Foes.resize(1); FBoss& F = S.Foes[0]; F.X = S.P.X + 40; F.Y = S.P.Y; F.bActive = true; F.Wait = 0; for (int I = 0; I < 900 && S.P.State != EPlayer::Dead; ++I) S.Tick();
		Check(S.P.State == EPlayer::Dead && S.Dropped == 77 && S.J.Essence == 0, "you drop what you carry"); for (int I = 0; I < 300; ++I) S.Tick(); Check(S.P.State != EPlayer::Dead && S.EmberNear() == 0, "and wake at the ember"); Check(S.Foes.size() > 10, "with everyone back on their feet");
		S.P.X = S.DropX; S.P.Y = S.DropY; S.Tick(); Check(S.J.Essence >= 77 && S.Dropped == 0, "it is where you fell");
	}
	for (const std::string& Who : RowNames(std::string(D) + "/DT_BoaClasses.csv"))
	{
		// Every weapon art goes off, and hurts someone it should
		FSim S = World(D, Who); const bool bArt = S.C.WeaponArt >= 0; for (const FSpell& P : S.Book()) Check(P.Art != EArt::Sign || P.Sign != S.C.WeaponArt, Who + ": the art is not in the book");
		S.Foes.resize(1); FBoss& F = S.Foes[0]; F.Kind = 0; F.HP = F.MaxHP = 900; F.X = S.P.X + 62; F.Y = S.P.Y; F.bActive = true; F.Wait = 0; S.P.Face = 0; S.ToggleLock(); const bool bStance = bArt && S.C.Signs[size_t(S.C.WeaponArt)].Kind == EKind::Stance;
		if (bStance) for (int I = 0; I < 400 && !(S.Foes[0].State == EBoss::String && S.Foes[0].T > S.StrikeWindUp(S.Foes[0]) - .3); ++I) { S.Tick(); } else { S.Foes[0].State = EBoss::Rest; S.Foes[0].Rest = 99; }
		const double Was = S.Foes[0].HP; S.Press(EAct::Art); bool bNo = false, bDone = false; for (int I = 0; I < 130; ++I) { S.Tick(); for (const FEvent& E : S.Events) { bNo |= E.Kind == EEvent::NoArt; bDone |= E.Kind == EEvent::ArtBeat || E.Kind == EEvent::Stance; } S.Events.clear(); }
		Check(bArt ? bDone && S.Foes[0].HP < Was - 30 : bNo, Who + (bArt ? ": their weapon art lands" : ": no art, and it says so")); Check(S.P.State != EPlayer::Cast, Who + " gets out of it"); if (bArt) std::printf("%-14s %-14s %.0f\n", Who.c_str(), S.C.Signs[size_t(S.C.WeaponArt)].Name.c_str(), Was - S.Foes[0].HP);
	}
	{
		// The Jailer reads you
		FSim S = World(D); S.P.X = S.B.X - 60; S.P.Y = S.B.Y; S.B.bActive = true; S.B.State = EBoss::Rest; S.B.Rest = 999; S.P.Face = 0; bool bRead = false, bOff = false; double Was = 0;
		for (int I = 0; I < 900 && !bOff; ++I) { S.B.T = 0; S.B.State = EBoss::Rest; S.B.Posture = 0; S.P.X = S.B.X - 60; S.P.Y = S.B.Y; S.P.Face = 0; S.P.Stamina = 90; if (S.P.State == EPlayer::Idle) S.Press(EAct::Light); S.Tick(); for (const FEvent& E : S.Events) { if (E.Kind == EEvent::Braced) { bRead = true; Was = S.B.HP; } if (E.Kind == EEvent::Deflected) bOff = true; } S.Events.clear(); }
		Check(bRead && bOff && S.B.HP == Was, "the Jailer turns aside the blow you repeat"); for (int I = 0; I < 90; ++I) { S.B.T = 0; S.B.State = EBoss::Rest; if (S.P.State == EPlayer::Idle && I < 30) S.Press(EAct::Heavy); S.Tick(); } Check(S.B.HP < Was, "but not another one");
	}
	const double Way[][2] = { { -1760, 520 }, { -1970, 300 }, { -1970, 60 }, { -1970, -90 }, { -2050, -420 }, { -1880, -640 }, { -1560, -420 }, { -1380, -680 }, { -1100, -680 }, { -760, -560 }, { -380, -500 }, { -560, -20 }, { -560, 300 }, { -300, 500 }, { 200, 500 }, { 800, 500 }, { 1250, 500 }, { 1510, 490 } };
	for (const char* Who : { "Unbroken", "Zenks", "Hundredweight", "Curseborn" })
	{
		FSim S = World(D, Who); FRun R; int Tries = 0; size_t At = 0;
		while (At < std::size(Way) && Tries < 25 && !R.bStuck) { if (WalkTo(S, Way[At][0], Way[At][1], R)) { if (++At == 12) Check(S.Use() == EUse::Bell && S.J.bBell, "the bell rings"); } else { ++Tries; At = 0; for (int I = 0; I < 260; ++I) S.Tick(); S.Events.clear(); if (S.J.bBell) At = 13; if (S.J.bBell) WalkTo(S, -1700, 520, R); if (S.J.bBell) WalkTo(S, -1080, 510, R); } }
		Check(At == std::size(Way), std::string(Who) + " reaches the last ember"); Check(S.Use() == EUse::Ember && S.J.Ember == 1, "and rests there");
		std::printf("%s: %d deaths, %d killed, %.0f s, %d essence, stuck %d at %zu (%.0f %.0f)\n", Who, R.Deaths, R.Killed, R.Steps / 60., S.J.Essence, R.bStuck, At, S.P.X, S.P.Y);
		// A saved journey is the same journey
		FSim N; N.C = LoadBoa(D, 1, Who, "Jailer", true); N.Resume(S.J); N.Reset(9); Check(N.EmberNear() == 1 && N.J.bBell && N.J.Essence == S.J.Essence, "it can be picked up again");
		S.B.bActive = true; S.B.Phase = 3; S.B.HP = 1; S.P.X = S.B.X - 70; S.P.Y = S.B.Y; S.P.Face = 0; for (int I = 0; I < 400 && S.B.bAlive; ++I) { S.P.HP = 100; if (S.P.State == EPlayer::Idle) S.Press(EAct::Light); S.Tick(); } Check(S.J.bWon, "the Jailer falls"); S.Foes.clear(); S.Events.clear(); FRun Q; Check(WalkTo(S, 2470, 500, Q, false) && S.J.bEnd, "and the way to the silver gate is open");
	}
	{
		// Oru: he waits, he asks, he lies, and he can be fought, paid or spared
		FSim S = World(D); const auto Go = [&](FSim& Q, double X, double Y) { Q.P.X = X; Q.P.Y = Y; Q.P.HP = Q.MaxHP(); for (int I = 0; I < 3; ++I) Q.Tick(); Q.Events.clear(); };
		const auto Clear = [](FSim& Q) { std::vector<FBoss> Left; for (const FBoss& F : Q.Foes) if (Q.KindOf(F).Manner == EManner::Waits) Left.push_back(F); Q.Foes = Left; Q.LockOn = -1; };
		const auto Slay = [&](FSim& Q, const char* Name) { double Least = 1e9; int Rose = 0; bool bSwung = false; for (int I = 0; I < 6000 && Q.Met(Name); ++I) { FBoss& F = Q.Foes.back(); Q.P.HP = Q.MaxHP(); Q.P.Stamina = 99; if (Q.P.State == EPlayer::Idle && I > 200) { const double A = std::atan2(F.Y - Q.P.Y, F.X - Q.P.X); Q.P.Face = A; if (std::hypot(F.X - Q.P.X, F.Y - Q.P.Y) > 60) { Q.MoveX = std::cos(A); Q.MoveY = std::sin(A); } else Q.MoveX = Q.MoveY = 0; Q.Press(EAct::Light); } Q.Tick(); for (const FEvent& E : Q.Events) { Rose += E.Kind == EEvent::Undying; bSwung |= E.Kind == EEvent::BossSwing; } Q.Events.clear(); Least = std::min(Least, F.HP); } Q.MoveX = Q.MoveY = 0; Check(!Q.Met(Name), std::string(Name) + " can be beaten"); Check(bSwung, std::string(Name) + " fights back"); return Rose; };
		Clear(S); Go(S, -1960, 60); Check(S.TaleNow() == ETale::Oru && S.Use() == EUse::Tale, "Oru stands at the arch"); for (int I = 0; I < 300; ++I) S.Tick(); Check(S.P.HP == S.MaxHP(), "and leaves you alone"); S.Answer(EAnswer::Met);
		Check(!S.Answer(EAnswer::FightElder) && !S.Answer(EAnswer::PayOru) && !S.Answer(EAnswer::SpareOru) && !S.Answer(EAnswer::OpenBox), "nothing can be answered before it is asked");
		for (int I = 0; I < 3; ++I) { Go(S, S.C.Map.Tales[size_t(I)].X + 30, S.C.Map.Tales[size_t(I)].Y); Check(S.Use() == EUse::Tale && (S.J.Deeds & (D_Paper1 << I)), "a contract is found"); Check(S.TaleNow() == ETale::None, "once"); }
		Check(S.J.Essence == 180, "each pays a little"); S.Reset(3); Clear(S); Check(!S.Met("Oru"), "he has gone ahead"); Go(S, 1000, 500); Check(S.TaleNow() == ETale::Betrayal, "and is waiting past the bridge");
		{ FSim Q = S; Check(!Q.Answer(EAnswer::PayOru), "he is not cheap"); Q.J.Essence = 350; Check(Q.Answer(EAnswer::PayOru) && Q.J.Essence == 50 && Q.TaleNow() == ETale::None, "but he can be paid"); }
		Check(S.Answer(EAnswer::FightOru) && S.TaleNow() == ETale::None, "or fought"); Slay(S, "Oru"); Check(S.J.Deeds & D_OruDone, "it is remembered"); Check(S.Answer(EAnswer::SpareOru) && S.B.HP < S.B.MaxHP, "sparing him costs the Jailer"); S.Reset(3); Check(!S.Met("Oru") && S.B.HP < S.B.MaxHP && S.TaleNow() == ETale::None, "for good");
		// The other Squirrel, who gets up once
		for (const char* Who : { "Unbroken", "Squirrel" }) { FSim Q = World(D, Who); Clear(Q); Go(Q, 80, -760); Check(Q.TaleNow() == ETale::Box && Q.Answer(EAnswer::OpenBox) && Q.TaleNow() == ETale::None, "the box opens"); const int Brew = Q.Brew; Check(Slay(Q, "Rival") == 1, "he gets up once"); Check(Q.Brew == Brew + 1 && Q.J.Essence >= 400 && Q.TaleNow() == ETale::None, "and pays for it"); }
		{ FSim Q = World(D); Clear(Q); Go(Q, 80, -760); Q.Answer(EAnswer::OpenBox); Q.Reset(3); Check(!Q.Met("Rival"), "a fall puts him back"); Go(Q, 80, -760); Check(Q.TaleNow() == ETale::Box, "and he can be tried again"); }
		// The one who kept count speaks to his own kind and to nobody else
		{ FSim Q = World(D); Check(!Q.Met("Elder"), "nobody else sees him"); } FSim Q = World(D, "Shrimp"); Clear(Q); Go(Q, -2480, 440); Check(Q.TaleNow() == ETale::Elder, "the old one is in the well"); { FSim N = Q; Check(N.Answer(EAnswer::LeaveElder) && !N.Met("Elder") && (N.J.Deeds & D_ElderDone) && N.J.Essence == 120, "he can be left"); }
		Q.Foes = { Q.Foes[0].Kind == 6 ? Q.Foes[0] : Q.Foes[1] }; Check(Q.Answer(EAnswer::FightElder), "or answered"); Slay(Q, "Elder"); Check(Q.J.Deeds & D_ElderDone, "and that is remembered");
	}
	{
		// Borrowed Time: once between rests
		FSim S = World(D, "Squirrel"); const auto Wait = [&](int N) { for (int I = 0; I < N; ++I) S.Tick(); }; Wait(300); const double X = S.P.X, HP = S.P.HP; S.MoveX = 1; Wait(60); S.MoveX = 0; Check(S.P.X > X + 60, "he runs"); FBoss F = S.Foes[0]; F.X = S.P.X + 30; F.Y = S.P.Y; F.bActive = true; F.Wait = 0; S.Foes = { F };
		S.P.HP = 1; bool bBack = false; for (int I = 0; I < 900 && !bBack; ++I) { S.Events.clear(); S.P.HP = std::min(S.P.HP, 1.); S.Tick(); for (const FEvent& E : S.Events) bBack |= E.Kind == EEvent::Rewound; } Check(bBack && S.P.State != EPlayer::Dead && S.P.HP >= S.MaxHP() * S.C.T.BorrowedLeast - .01, "death is taken back"); (void)HP;
		for (int I = 0; I < 1500 && S.P.State != EPlayer::Dead; ++I) { S.P.HP = std::min(S.P.HP, 1.); S.Foes[0].bActive = true; S.Tick(); } Check(S.P.State == EPlayer::Dead, "once");
	}
	{
		// Seven stats, each worth raising, and three paths that need not be the same one
		FSim S = World(D, "Unbroken"); S.J.Essence = 99999; S.Owed(); S.Owed(); Check(S.Points == 1, "one power waits at the first ember, and only one"); const double Art = S.ArtPower(), Might = S.Might(), Flask = S.FlaskHeal(), Parry = S.ParryWindow();
		for (int I = 0; I < 7; ++I) for (int K = 0; K < 4; ++K) Check(S.LevelUp(I), "a stat goes up"); Check(!S.LevelUp(7), "there is no eighth"); Check(S.J.Level() == 29, "every point counts as a level");
		Check(S.ArtPower() > Art && S.Might() > Might && S.FlaskHeal() > Flask && S.ParryWindow() > Parry, "and each does something");
		S.J.bBell = true; S.J.Ember = 1; for (int I = 0; I < 5; ++I) S.Owed(); Check(S.Points == 3, "three in all"); S.J.Ember = 0;
		for (const EPrinciple Way : { EPrinciple::Fire, EPrinciple::Wind, EPrinciple::Cold }) Check(S.Evolve(Way, false) && S.Has(Way), "a third different power can be taken"); Check(S.Stage() == 3 && !S.MayEvolve(EPrinciple::Fire), "and then no more"); Check(S.Second() == EPrinciple::Fire, "the first one stays in the fused art");
	}
	for (const std::string& Who : RowNames(std::string(D) + "/DT_BoaClasses.csv"))
	{
		FSim S; S.C = LoadBoa(D, 1, Who); S.C.bBook = true; S.Reset(3); const FSpell H = S.Held(); bool bInBook = false; for (const FSpell& O : S.Book()) bInBook |= O.Art == H.Art && (H.Art == EArt::Sign ? O.Sign == H.Sign : O.Which == H.Which); Check(bInBook, std::string(Who) + " starts with a spell from their own book in hand");
	}
	for (const char* Who : { "Unbroken", "Shrimp", "Zenks" })
	{
		// The letters: a point goes further where the weapon asks for it
		FConfig C = LoadBoa(D, 1, Who); FSim S; S.C = C; const double Was = S.Might(); S.C.Strength += 5; const double Str = S.Might() - Was; S.C = C; S.C.Luck += 5; const double Luck = S.Might() - Was;
		Check(std::fabs(Str - 5 * C.Weapon.Strength) < 1e-9 && std::fabs(Luck - 5 * C.Weapon.Luck) < 1e-9, std::string(Who) + " gets what the letters say");
	}
	std::printf("%d checks, %d failed\n", Checks, Failed); return Failed != 0;
}
