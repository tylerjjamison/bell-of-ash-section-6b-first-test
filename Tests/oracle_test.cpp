// Checks the Glutted Oracle's own tricks without Unreal.
// g++ -std=c++17 -I Tests/boa_parity -I Plugins/BellOfAshEvolution/Source/BellOfAshEvolution/Public Tests/oracle_test.cpp Plugins/BellOfAshEvolution/Source/BellOfAshEvolution/Private/BoaRules.cpp -o oracle_test && ./oracle_test Plugins/BellOfAshEvolution/Data
#include "load.h"
#include <cmath>
using namespace Boa;
static int Fails = 0, Checks = 0;
static void Check(bool bOk, const char* What) { ++Checks; if (!bOk) { ++Fails; std::printf("FAILED: %s\n", What); } }
int main(int, char** Arg)
{
	const std::string Dir = Arg[1]; FSim S; int Count[200] = {};
	const auto Set = [&](EBoss State, int Phase = 1) { S = FSim(); S.C = LoadBoa(Dir, 2, "Unbroken", "Glutton"); S.C.bBook = true; S.Reset(5); S.B.bActive = true; S.B.Phase = Phase; S.B.State = State; S.B.T = 0; S.P.X = S.B.X - 70; S.P.Y = S.B.Y; S.P.Face = 0; S.B.Face = 3.14159; for (int& N : Count) N = 0; };
	const auto Run = [&](int Steps) { for (int I = 0; I < Steps; ++I) { S.Tick(); for (const FEvent& E : S.Events) ++Count[int(E.Kind)]; S.Events.clear(); } };
	const auto Saw = [&](EEvent E) { return Count[int(E)]; };
	const auto Serve = [&](int Food, int Phase = 1) { Set(EBoss::Idle, Phase); S.P.X = S.B.X - 250; S.P.Y = S.B.Y + 120; S.B.Eaten = S.B.Serving = Food;
		for (const char* Name : { "Course", FoodName(Food) }) for (const FCombo& Meal : S.C.Strings) if (Meal.Memory == Name) S.B.String = Meal.Strikes;
		S.B.Index = 0; S.B.State = EBoss::String; };

	Set(EBoss::Idle); Check(S.C.T.BossRadius == 34 && S.B.MaxHP == S.C.T.BossHealth * S.C.Level.EnemyHealth, "his own size and health"); Check(S.C.Strings.size() == 16, "only his own strings");

	// He eats the last thing you used, even if you change your mind late
	Set(EBoss::Inhale); S.P.X = S.B.X - 300; S.Press(EAct::Light); Run(50); const double Far = S.B.X - S.P.X; Check(Far < 290, "his breath drags you in"); S.Press(EAct::Heavy); Run(45); Check(Saw(EEvent::Ate) == 1 && S.B.Eaten == HeavyFood, "he eats the last attack you used");
	for (int Art = 0; Art < int(S.Book().size()); ++Art) { Set(EBoss::Inhale); S.P.X = S.B.X - 300; S.Pick(S.Book()[size_t(Art)]); const int Want = int(S.Book()[size_t(Art)].Which); S.Press(EAct::Magic); for (int I = 0; I < 600 && !Saw(EEvent::Ate); ++I) Run(1); Check(S.B.Eaten == Want, "he eats each of your spells"); }
	Set(EBoss::Inhale); Run(90); Check(S.B.Eaten == LightFood, "with nothing to smell he takes your light attack");

	// What he has eaten hurts him less, and three blows to the belly bring it back up
	const auto Blow = [&](int Eaten) { Set(EBoss::Rest); S.B.Rest = 99; S.B.Eaten = Eaten; const double Was = S.B.HP; S.Press(EAct::Light); Run(40); return Was - S.B.HP; };
	const double Whole = Blow(NoFood), Half = Blow(LightFood), Other = Blow(HeavyFood); Check(Whole > 0 && std::fabs(Half - Whole * S.C.T.OracleResist) < 1e-9 && Other == Whole, "what he ate hurts him half as much");
	Set(EBoss::Rest); S.B.Rest = 99; S.B.Eaten = LightFood; for (int I = 0; I < 3; ++I) { S.P.Stamina = 100; S.Press(EAct::Light); Run(45); if (I < 2) Check(S.B.Eaten == LightFood, "not before the third"); } Check(Saw(EEvent::SpitUp) == 1 && S.B.Eaten == NoFood && S.B.FullUntil > S.Now, "three blows to the belly make him give it back");
	Set(EBoss::Rest); S.B.Rest = 99; S.B.Eaten = LightFood; S.B.Face = 0; for (int I = 0; I < 3; ++I) { S.P.Stamina = 100; S.Press(EAct::Light); Run(45); } Check(Saw(EEvent::SpitUp) == 0, "his back is not his belly");

	// Each thing he serves
	Serve(LightFood); Check(S.B.String.size() == 3, "three quick blows for your light attack"); Serve(HeavyFood); Check(S.B.String.size() == 1, "one great one for your heavy"); Serve(int(EPrinciple::Wind)); Check(S.B.String.size() == 2, "two rushes for wind"); Serve(int(EPrinciple::Essentialism)); Check(S.B.String.size() == 1 && S.Strike()->Length == 300, "one long cut for essentialism");
	Serve(int(EPrinciple::Fire)); Run(50); Check(Saw(EEvent::Course) == 1 && S.Fires.size() >= 5, "lines of fire");
	Serve(int(EPrinciple::Heat)); Run(46); Check(S.Bolts.size() == 5, "five sunshots"); S.Bolts = { { S.P.X + 60, S.P.Y, -400, 0, 1 } }; Run(20); Check(Saw(EEvent::Hurt) == 1 && S.Bolts.empty(), "that hurt once and are gone");
	Serve(int(EPrinciple::Anger)); Run(46); Check(S.Waves.size() == 2, "two rings of rage");
	Serve(int(EPrinciple::Water)); S.B.HP = S.B.MaxHP * .8; Run(46); Check(S.B.HP > S.B.MaxHP * .8 && S.Waves.size() == 1, "he drinks your tide"); Serve(int(EPrinciple::Water), 2); S.B.HP = S.B.MaxHP * S.C.T.Phase2At; Run(46); Check(S.B.HP <= S.B.MaxHP * S.C.T.Phase2At, "but never past the last phase");
	Serve(int(EPrinciple::Cold)); Run(46); Check(S.Bones.size() > 20, "three rings of ice");
	Serve(int(EPrinciple::Stillness)); Run(46); Check(S.P.Slowed > 2, "he holds your breath"); S.B.State = EBoss::Rest; S.B.T = 0; S.B.Rest = 99; Run(160); Check(S.P.Slowed <= 0, "and lets it go");

	Set(EBoss::Idle, 3); S.P.HP = 1e6; for (int I = 0; I < 6000 && !Saw(EEvent::Choke); ++I) { S.P.X = S.B.X - 250; S.P.Y = S.B.Y; Run(1); } Check(Saw(EEvent::Choke) == 1 && S.B.State == EBoss::Broken && S.P.Riposte > 0, "in phase 3 he chokes on what he stole");
	Set(EBoss::Shift, 2); S.P.X = S.B.X - 250; Run(120); Check(S.B.State == EBoss::Rest || S.B.State == EBoss::Idle, "his phases end");
	Set(EBoss::Idle); S.Bolts.push_back({ 0, 0, 1, 1, 9 }); S.Fires.push_back({ 0, 0, 9, 9, 0 }); S.Points = 1; S.B.HP = 1; S.B.Phase = 3; S.B.State = EBoss::Broken; S.Press(EAct::Light); Run(60);
	Check(!S.B.bAlive && S.Bolts.empty() && S.Fires.empty(), "everything of his ends with him");
	std::printf("%d checks, %d failed\n", Checks, Fails); return Fails;
}
