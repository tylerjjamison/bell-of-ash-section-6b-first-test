// Checks Vesna's own tricks without Unreal.
// g++ -std=c++17 -I Tests/boa_parity -I Plugins/BellOfAshEvolution/Source/BellOfAshEvolution/Public Tests/vesna_test.cpp Plugins/BellOfAshEvolution/Source/BellOfAshEvolution/Private/BoaRules.cpp -o vesna_test && ./vesna_test Plugins/BellOfAshEvolution/Data
#include "load.h"
#include <cmath>
using namespace Boa;
static int Fails = 0, Checks = 0;
static void Check(bool bOk, const char* What) { ++Checks; if (!bOk) { ++Fails; std::printf("FAILED: %s\n", What); } }
int main(int, char** Arg)
{
	const std::string Dir = Arg[1]; FSim S; int Count[64] = {};
	const auto Set = [&](EBoss State, int Phase = 1) { S = FSim(); S.C = LoadBoa(Dir, 2, "Unbroken", "Vesna"); S.Reset(5); S.B.bActive = true; S.B.Phase = Phase; S.B.State = State; S.B.T = 0; S.P.X = S.B.X - 60; S.P.Y = S.B.Y; S.P.Face = 0; S.B.Face = 3.14159; for (int& N : Count) N = 0; };
	const auto Run = [&](int Steps) { for (int I = 0; I < Steps; ++I) { S.Tick(); for (const FEvent& E : S.Events) ++Count[int(E.Kind)]; S.Events.clear(); } };
	const auto Saw = [&](EEvent E) { return Count[int(E)]; };
	const auto Named = [&](const char* Name) { return S.Strike() && S.Strike()->Name == Name; };

	Set(EBoss::Idle); Check(S.C.T.BossRadius == 17 && std::fabs(S.B.MaxHP - S.C.T.BossHealth * S.C.Level.EnemyHealth) < .01, "her own size and health");
	bool bHers = true; for (const FCombo& C : S.C.Strings) for (int I : C.Strikes) bHers &= S.C.Strikes[size_t(I)].BellPhase == 0; Check(bHers && S.C.Strings.size() == 14, "only her own strings");
	Set(EBoss::Bait); const double Full = S.B.HP; S.Press(EAct::Light); Run(45); Check(Saw(EEvent::Baited) == 1 && S.B.HP == Full, "hitting the raised guard does nothing"); Check(Named("Answer") || S.P.HP < S.MaxHP(), "and she answers at once");
	Set(EBoss::Bait); Run(80); Check(S.B.State == EBoss::Rest && !Saw(EEvent::Baited), "waiting it out is an opening");
	Set(EBoss::Throw); Run(30); Check(S.Bombs.size() == 1, "one lamp in phase 1"); S.P.X = S.Bombs[0].TX; S.P.Y = S.Bombs[0].TY; const double Before = S.P.HP; Run(45); Check(Saw(EEvent::Bomb) == 1 && S.P.HP < Before && !S.Fires.empty(), "it lands, hurts and leaves fire");
	Set(EBoss::Throw, 2); Run(30); Check(S.Bombs.size() == 3, "three from phase 2"); bool bIn = true; for (const FBomb& M : S.Bombs) bIn &= std::hypot(M.TX - Room.X, M.TY - Room.Y) <= Room.R; Check(bIn, "all inside the room");
	Set(EBoss::Rest); S.B.Rest = 9; S.Fires.push_back({ S.P.X, S.P.Y, 50, 1.2, 0 }); S.Guard(true); const double Hot = S.P.HP; Run(90); Check(Saw(EEvent::Burned) == 3 && std::fabs(Hot - S.P.HP - 3 * S.C.T.VesnaFireDamage * S.C.Level.DamageTaken) < 1e-9, "fire burns every half second, through a guard"); Check(S.Fires.empty(), "and goes out");
	Set(EBoss::Shift, 2); Run(45); Check(S.Fires.size() == 6 && S.B.Dark == 0, "six fires in phase 2"); Set(EBoss::Shift, 3); Run(45); Check(S.Fires.size() == 8 && S.B.Dark > 0 && Saw(EEvent::Dark), "eight and darkness in phase 3");
	Set(EBoss::Blink, 3); S.B.Blinks = 2; S.P.HP = 1e6; Run(19); const double Behind = std::cos(std::atan2(S.B.Y - S.P.Y, S.B.X - S.P.X) - S.P.Face); Check(Saw(EEvent::Appear) == 1 && Behind < 0, "she steps out behind you"); Run(12); Check(Named("BlinkCut"), "cuts"); Run(80); Check(Saw(EEvent::Appear) == 2, "and blinks again"); bool bEnd = false; for (int I = 0; I < 60; ++I) { Run(1); bEnd |= Named("BlinkEnd"); } Check(bEnd && S.B.Alpha == 1, "then finishes solid");
	Set(EBoss::Idle, 3); S.B.Dark = 1; S.B.Used = 4; Run(1); Check(S.B.State == EBoss::Relight, "after four strings in the dark she relights"); Run(70); Check(S.B.Dark == 0 && Saw(EEvent::Relit), "and the room is lit");
	Set(EBoss::Idle); S.Fires.push_back({ 0, 0, 9, 9, 9 }); S.Bombs.push_back({ 0, 0, 0, 0, 0, 9 }); S.Points = 1; S.B.HP = 1; S.B.Phase = 3; S.B.State = EBoss::Broken; S.Press(EAct::Light); Run(60); Check(!S.B.bAlive && S.Fires.empty() && S.Bombs.empty(), "her fire dies with her"); Check(S.bBossGift && S.GiftOf == EPrinciple::Fire, "and she leaves Fire");
	std::printf("%d checks, %d failed\n", Checks, Fails); return Fails;
}
