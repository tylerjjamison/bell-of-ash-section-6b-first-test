// Checks Corvane's own tricks without Unreal.
// g++ -std=c++17 -I Tests/boa_parity -I Plugins/BellOfAshEvolution/Source/BellOfAshEvolution/Public Tests/corvane_test.cpp Plugins/BellOfAshEvolution/Source/BellOfAshEvolution/Private/BoaRules.cpp -o corvane_test && ./corvane_test Plugins/BellOfAshEvolution/Data
#include "load.h"
#include <cmath>
using namespace Boa;
static int Fails = 0, Checks = 0;
static void Check(bool bOk, const char* What) { ++Checks; if (!bOk) { ++Fails; std::printf("FAILED: %s\n", What); } }
int main(int, char** Arg)
{
	const std::string Dir = Arg[1]; FSim S; int Count[64] = {};
	const auto Set = [&](EBoss State, int Phase = 1) { S = FSim(); S.C = LoadBoa(Dir, 2, "Unbroken", "Corvane"); S.Reset(5); S.B.bActive = true; S.B.Phase = Phase; S.B.State = State; S.B.T = 0; S.P.X = S.B.X - 60; S.P.Y = S.B.Y; S.P.Face = 0; S.B.Face = 3.14159; for (int& N : Count) N = 0; };
	const auto Run = [&](int Steps) { for (int I = 0; I < Steps; ++I) { S.Tick(); for (const FEvent& E : S.Events) ++Count[int(E.Kind)]; S.Events.clear(); } };
	const auto Saw = [&](EEvent E) { return Count[int(E)]; };

	Set(EBoss::Idle); Check(S.C.T.BossRadius == 26 && std::fabs(S.B.MaxHP - S.C.T.BossHealth * S.C.Level.EnemyHealth) < .01, "his own size and health"); Check(S.C.Strings.size() == 15, "only his own strings");
	const auto Stand = [&](double X, double Y) { S.P.X = S.B.X + X; S.P.Y = S.B.Y + Y; };
	const auto Strike = [&](const char* Name, int Phase = 1) { Set(EBoss::Idle, Phase); S.B.String = { S.C.FindStrike(Name) }; S.B.Index = 0; S.B.State = EBoss::String; };

	Strike("Plant"); Stand(-250, 300); Run(38); Check(Saw(EEvent::Plant) == 1 && S.Bones.size() >= 4, "one line of bone in phase 1"); const size_t One = S.Bones.size(); const int Group = S.Bones[0].Group;
	Strike("Plant", 2); Stand(-250, 300); Run(38); bool bSame = true; for (const FBone& N : S.Bones) bSame &= N.Group == S.Bones[0].Group; Check(S.Bones.size() > One && bSame && Group > 0, "three from phase 2, and all of them count as one blow");
	Set(EBoss::Rest); S.B.Rest = 9; S.Bones = { { S.P.X, S.P.Y, 0, .5, 36, 1, false, false }, { S.P.X + 5, S.P.Y, -.2, .5, 36, 1, false, false } }; const double Whole = S.P.HP; Run(28); Check(S.P.HP == Whole, "the floor warns first"); Run(80);
	Check(Saw(EEvent::Bone) == 2 && Saw(EEvent::Hurt) == 1 && std::fabs(Whole - S.P.HP - S.C.T.CorvaneBoneDamage * S.C.Level.DamageTaken) < 1e-9, "a group of bones hurts once"); Check(S.Bones.empty(), "and the bones sink again");
	Set(EBoss::Rest); S.B.Rest = 9; S.Bones = { { S.P.X, S.P.Y, 0, .2, 90, 1, false, false } }; S.Press(EAct::Roll); const double Calm = S.P.HP; Run(20); Check(Saw(EEvent::Slip) == 1 && S.P.HP == Calm, "a roll passes through them");

	Strike("Hurl"); Stand(-250, 300); Run(45); Check(Saw(EEvent::Hurl) == 1 && S.Scythe.bOut && S.B.State == EBoss::Await, "he throws the scythe and waits"); double Far = 0; for (int I = 0; I < 100 && S.Scythe.bOut; ++I) { Far = std::max(Far, std::hypot(S.Scythe.X - S.B.X, S.Scythe.Y - S.B.Y)); Run(1); }
	Check(Far > 300 && Far < 345 && Saw(EEvent::Catch) == 1 && S.B.State == EBoss::Rest, "it flies out, comes home, and then he rests");
	Strike("Hurl"); S.P.X = S.B.X - 200; S.P.HP = 1e6; for (int I = 0; I < 200; ++I) { S.P.X = S.B.X - 200; S.P.Y = S.B.Y; Run(1); } Check(Saw(EEvent::Hurt) >= 1 && Saw(EEvent::Hurt) <= 2, "it can hit once each way");
	Set(EBoss::Await); S.Scythe.bOut = true; S.Scythe.T = .3; S.Scythe.Way = S.B.Face; S.P.X = S.B.X - 270; S.P.Y = S.B.Y; S.Guard(true); Run(12); Check(Saw(EEvent::Parry) == 1 && !S.Scythe.bOut, "it can be parried, and that ends the throw");

	Set(EBoss::Requiem, 2); Stand(-250, 300); Run(60); const size_t Two = S.Bones.size(); Set(EBoss::Requiem, 3); Stand(-250, 300); Run(60); Check(Two > 15 && S.Bones.size() > Two && Saw(EEvent::Requiem) == 1, "two rings, then three in phase 3");
	Set(EBoss::Choir, 2); Stand(-250, 300); Run(40); const size_t Four = S.Graves.size(); Set(EBoss::Choir, 3); Stand(-250, 300); Run(40); Check(Four == 4 && S.Graves.size() == 5, "four grave lights, then five");
	Set(EBoss::Rest); S.B.Rest = 9; Stand(-250, 0); S.P.Focus = 0; S.Graves = { { S.P.X + 40, S.P.Y, 0, 0, 1 } }; const double Unhurt = S.P.HP; S.Press(EAct::Light); Run(20); Check(S.Graves.empty() && S.P.Focus >= S.C.T.CorvaneGraveFocus && S.P.HP == Unhurt, "cutting one down gives focus");
	Set(EBoss::Rest); S.B.Rest = 9; Stand(-250, 0); S.Graves = { { S.P.X + 60, S.P.Y, 0, 0, 1 } }; Run(120); Check(S.Graves.empty() && Saw(EEvent::Hurt) == 1, "left alone it finds you");

	Set(EBoss::Bury, 3); Run(40); const double Buried = S.B.HP; Check(S.B.bUnder, "he goes under the floor"); S.Press(EAct::Heavy); Run(20); Check(S.B.HP == Buried, "where nothing reaches him"); S.P.HP = 1e6; Run(240); Check(Saw(EEvent::Emerge) == 3 && !S.B.bUnder && S.B.State == EBoss::Rest && S.B.Rest > 1, "he comes up three times, then stands open");
	Set(EBoss::Bury, 3); S.P.HP = 1e6; Run(36); for (int I = 0; I < 69; ++I) { if (I > 40) { S.P.X = S.B.TX + 120; S.P.Y = S.B.TY; } Run(1); } Check(Saw(EEvent::Emerge) >= 1 && Saw(EEvent::Hurt) == 0, "stepping off the marked spot is enough");
	Set(EBoss::Shift, 2); Stand(-250, 300); Run(125); Check(S.B.State == EBoss::Rest && !S.Bones.empty(), "phase 2 opens with bone"); Set(EBoss::Shift, 3); Stand(-250, 300); Run(118); Check(S.B.State == EBoss::Bury, "phase 3 sends him to ground");

	Strike("Grasp"); S.B.HP = S.B.MaxHP * .8; S.P.X = S.B.X - 90; const double Low = S.B.HP; Run(60); Check(Saw(EEvent::Drained) == 1 && S.B.HP > Low, "his grasp drinks a little health");
	Strike("Grasp", 2); S.B.HP = S.B.MaxHP * S.C.T.Phase2At; S.P.X = S.B.X - 90; Run(60); Check(S.B.HP <= S.B.MaxHP * S.C.T.Phase2At, "but never past the last phase");
	Set(EBoss::Idle); S.Graves.push_back({ 0, 0, 0, 0, -9 }); S.Bones.push_back({ 0, 0, -9, 1, 1, 1, false, false }); S.Scythe.bOut = true; S.Points = 1; S.B.HP = 1; S.B.Phase = 3; S.B.State = EBoss::Broken; S.Press(EAct::Light); Run(60);
	Check(!S.B.bAlive && S.Graves.empty() && S.Bones.empty() && !S.Scythe.bOut, "everything of his ends with him");
	std::printf("%d checks, %d failed\n", Checks, Fails); return Fails;
}
