// Checks the spell book, the gentler tries after a fall, and the four difficulties without Unreal.
// g++ -std=c++17 -I Tests/boa_parity -I Plugins/BellOfAshEvolution/Source/BellOfAshEvolution/Public Tests/spells_test.cpp Plugins/BellOfAshEvolution/Source/BellOfAshEvolution/Private/BoaRules.cpp -o spells_test && ./spells_test Plugins/BellOfAshEvolution/Data
#include "load.h"
#include <cmath>
using namespace Boa;
static int Fails = 0, Checks = 0;
static void Check(bool bOk, const std::string& What) { ++Checks; if (!bOk) { ++Fails; std::printf("FAILED: %s\n", What.c_str()); } }
int main(int, char** Arg)
{
	const std::string Dir = Arg[1]; const EEvent Tells[] = { EEvent::Cinder, EEvent::Sun, EEvent::Rage, EEvent::Gale, EEvent::Tide, EEvent::Rime, EEvent::Breath, EEvent::Cut };
	int Known[Powers] = {}; std::map<std::string, int> Signs;
	for (const std::string& Class : RowNames(Dir + "/DT_BoaClasses.csv"))
	{
		FSim S; S.C = LoadBoa(Dir, 1, Class); S.C.bBook = true; S.Reset(3);
		Check(S.Book().size() == S.C.Spells.size() + S.C.Signs.size() - (S.C.WeaponArt >= 0) && !S.Book().empty(), Class + " knows only their own spells"); if (S.C.Trait != ETrait::Undying) { for (EPrinciple One : S.C.Spells) { ++Known[int(One)]; } } for (const FSign& K : S.C.Signs) if (&K != (S.C.WeaponArt >= 0 ? &S.C.Signs[size_t(S.C.WeaponArt)] : nullptr)) ++Signs[K.Name];
		// Each spell of their own goes off, and does what its row says
		for (int I = 0; I < int(S.C.Signs.size()) && I != S.C.WeaponArt; ++I)	// weapon arts are in route_test
		{
			const FSign K = S.C.Signs[size_t(I)]; S.Reset(3); S.B.bActive = true; S.P.X = Room.X - 60; S.P.Y = Room.Y; S.B.X = S.P.X + 74; S.B.Y = S.P.Y; S.bLock = true; S.P.Focus = 100; S.P.HP = S.MaxHP() * .7; const double Foe = S.B.HP, Mine = S.P.HP; bool bSaw = false;
			S.Pick({ EArt::Sign, K.Power, I }); S.Press(EAct::Magic); for (int T = 0; T < 200; ++T) { S.B.Wait = 99; S.Tick(); for (const FEvent& E : S.Events) bSaw |= E.Kind == EEvent::Sign; S.Events.clear(); }
			Check(bSaw, Class + " casts " + K.Name); Check(S.P.State == EPlayer::Idle, K.Name + " ends"); const bool bMends = K.Kind == EKind::Ward || K.Kind == EKind::Fury || (K.Kind == EKind::Pool && K.Damage <= 0);
			if (!bMends) Check(S.B.HP < Foe - K.Damage * .5, K.Name + " hurts: " + std::to_string(Foe - S.B.HP) + " of " + std::to_string(K.Damage)); if (K.Kind == EKind::Ward) Check(S.P.Wards == int(K.Count), K.Name + " guards"); if (K.Kind == EKind::Fury) Check(S.P.Fury > 0, K.Name + " burns"); if (K.Heal > 0 && K.Kind != EKind::Fury) Check(S.P.HP > Mine, K.Name + " mends");
			Check(K.Blood > 0 || S.P.Focus <= 100 - K.Cost + 200 / 60. * S.C.T.SpellRegen + .01, K.Name + " is paid for");
		}
		S.C.Signs.clear(); S.C.WeaponArt = -1; S.C.Trait = ETrait::None; S.C.Spells.clear(); S.C.Foe = EFoe::Ossric; S.Reset(3);	// from here on, every spell in every hand
		Check(S.Book().size() == 8 && S.Book()[0].Which == S.C.Principle && S.Lead() == S.C.Principle, Class + " opens the book at their own spell");
		for (int I = 0; I < Powers; ++I)
		{
			S.Reset(3); S.B.bActive = true; S.B.X = S.P.X + 60; S.B.Y = S.P.Y; S.B.Wait = 99; S.bLock = true; S.P.Focus = 100; bool bSaw = false; const double Before = S.B.HP;
			S.Pick({ EArt::Free, EPrinciple(I) }); S.Press(EAct::Magic); Check(S.Lead() == EPrinciple(I), "the spell picked is the one in hand");
			for (int K = 0; K < 180; ++K) { S.B.Wait = 99; S.Tick(); for (const FEvent& E : S.Events) bSaw |= E.Kind == Tells[I]; S.Events.clear(); }
			Check(bSaw, Class + " can cast " + PowerName(EPrinciple(I)));
			if (EPrinciple(I) != EPrinciple::Water && EPrinciple(I) != EPrinciple::Stillness) Check(S.B.HP < Before, Class + " hurts with " + PowerName(EPrinciple(I)));
		}
	}
	for (auto& [Name, N] : Signs) Check(N == 1, Name + " belongs to one fighter"); Check(Signs.size() == RowNames(Dir + "/DT_BoaSpells.csv").size(), "no spell is left unused");
	for (int N : Known) Check(N == 1, "every spell belongs to exactly one fighter");
	FSim S; S.C = LoadBoa(Dir, 1, "Unbroken"); S.C.Spells.clear(); S.C.bBook = true; S.Reset(3); S.P.Focus = 100;
	// Choosing in the middle of a cast does not change that cast
	S.Pick({ EArt::Free, EPrinciple::Cold }); S.Press(EAct::Magic); S.Tick(); S.Tick(); Check(S.Casting(EPrinciple::Cold), "casting cold");
	S.Pick({ EArt::Free, EPrinciple::Fire }); Check(S.Casting(EPrinciple::Cold) && S.Lead() == EPrinciple::Fire, "a new choice waits for the cast"); for (int I = 0; I < 90; ++I) S.Tick(); Check(S.Free == EPrinciple::Fire, "and is taken up after it");
	for (int I = 0; I < 8; ++I) S.PickNext(); Check(S.Lead() == EPrinciple::Fire, "eight steps go once round the book");
	S.P.Focus = 0; for (int I = 0; I < 60; ++I) S.Tick(); Check(std::fabs(S.P.Focus - S.C.T.SpellRegen) < 1e-6, "focus comes back by itself");
	S.Points = 1; Check(S.Evolve(EPrinciple::Wind, false) && S.Book().size() == 9 && S.Book()[8].Art == EArt::Fused && S.Chosen == EArt::Fused, "a fused art is a ninth spell"); S.Forget(); Check(S.Book().size() == 8 && S.Lead() == S.C.Principle, "forgetting closes it");
	FSim Plain; Plain.C = LoadBoa(Dir, 1, "Unbroken"); Plain.Reset(3); Plain.P.Focus = 0; for (int I = 0; I < 60; ++I) Plain.Tick(); Check(Plain.Chosen == EArt::Own && Plain.P.Focus == 0, "without the book the 17.3 rules stand");
	// Falls
	for (int L = 0; L < 4; ++L)
	{
		S.C = LoadBoa(Dir, L, "Unbroken"); S.Reset(3); S.Falls = 0; const double First = S.Mercy(); S.Falls = 3; const double Third = S.Mercy(); S.Falls = 50;
		Check(First == 1 && (L < 2 ? Third < 1 : Third == 1) && S.Mercy() >= .5, "only the first two difficulties soften");
		if (L) { const FConfig Low = LoadBoa(Dir, L - 1); Check(Low.Level.DamageTaken < S.C.Level.DamageTaken && Low.Level.EnemyHealth < S.C.Level.EnemyHealth && Low.Level.Flasks > S.C.Level.Flasks, "each difficulty is harder than the last"); }
	}
	std::printf("%d checks, %d failed\n", Checks, Fails); return Fails != 0;
}
