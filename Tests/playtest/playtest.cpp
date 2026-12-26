// Sends every playtester at a boss as every class and writes down what happened.
// Set BOA_BOSS to Vesna, Corvane or Oracle to fight them instead of Ossric.
// Usage: playtest <Data folder> [people per personality] [tries before giving up] [levels, builds, powers or forms] [Key=Value ...]
// levels compares difficulties, builds every row of DT_BoaBuilds, powers every second power at the first evolution,
// forms the same after all three. Key=Value tries a different number from DT_BoaTuning.
#include "../boa_parity/load.h"
#include "BoaTesters.h"
#include <algorithm>
#include <cmath>
#include <thread>
using namespace Boa;
struct FCase { std::string Class, Tester, Setting; int Level = 1; FPersona Who; FConfig C; FNotes Notes; std::vector<int> Tries; std::vector<double> Times, Left; int Fights = 0, GaveUp = 0, Stuck = 0; };
static void Run(FCase& R, int People, int Most)
{
	for (int Person = 0; Person < People; ++Person)
	{
		FTester T; T.Begin(R.Who, unsigned(Person * 7919 + 13)); bool bWon = false;
		for (int Try = 1; Try <= Most && !bWon; ++Try)
		{
			FSim S; S.C = R.C; if (!S.C.Path.empty()) S.Chosen = EArt::Fused; S.Reset(unsigned(Person * 1009 + Try * 31 + 5)); ++R.Fights; bool bOver = false;
			for (int I = 0; I < 60 * 600 && !bOver; ++I)
			{
				T.Play(S); S.Tick(); T.Watch(S);
				for (const FEvent& E : S.Events) if (E.Kind == EEvent::Won) { bWon = bOver = true; R.Tries.push_back(Try); R.Times.push_back(S.B.FightTime); } else if (E.Kind == EEvent::Died) { bOver = true; if (Try == 1) R.Left.push_back(S.B.HP / S.B.MaxHP); }
				S.Events.clear();
			}
			if (!bOver) ++R.Stuck;
		}
		if (!bWon) ++R.GaveUp;
		R.Notes.Add(T.Notes);
	}
}
static double Middle(std::vector<double> V) { if (V.empty()) return 0; std::sort(V.begin(), V.end()); return V[V.size() / 2]; }
int main(int Args, char** Arg)
{
	const std::string Dir = Arg[1], Boss = std::getenv("BOA_BOSS") ? std::getenv("BOA_BOSS") : "Ossric"; const int People = Args > 2 ? std::atoi(Arg[2]) : 100, Most = Args > 3 ? std::atoi(Arg[3]) : 25;
	const char* const Levels[] = { "Easy", "Normal", "Hard" };
	std::vector<FCase> All; const std::string Mode = Args > 4 ? Arg[4] : "levels"; const bool bBuilds = Mode == "builds", bPowers = Mode == "powers" || Mode == "forms"; std::vector<FRow> Builds = Csv(Dir + "/DT_BoaBuilds.csv");
	for (FRow& K : Csv(Dir + "/DT_BoaClasses.csv")) for (int L = 0; L < (bPowers ? Powers : bBuilds ? int(Builds.size()) : 3); ++L) for (FRow& R : Csv(Dir + "/DT_BoaTesters.csv"))
	{
		FCase C; C.Class = K["---"]; C.Tester = R["---"]; C.Level = bBuilds || bPowers ? (std::getenv("BOA_LEVEL") ? std::atoi(std::getenv("BOA_LEVEL")) : 1) : L; C.C = LoadBoa(Dir, C.Level, C.Class, Boss); C.C.bBook = std::getenv("BOA_NOBOOK") == nullptr; C.Setting = Levels[C.Level];
		for (int I = 5; I < Args; ++I) { const std::string One = Arg[I]; const size_t Cut = One.find('='); if (Cut == std::string::npos || !C.C.T.Set(One.substr(0, Cut), std::atof(One.c_str() + Cut + 1))) { std::printf("unknown tuning %s\n", Arg[I]); return 2; } }
		if (bPowers) { C.Setting = std::string(PowerName(EPrinciple(L))).substr(0, 7); C.C.Path.assign(Mode == "forms" ? 3 : 1, FEvolution{ EPrinciple(L) }); }
		if (bBuilds)
		{
			FRow& B = Builds[size_t(L)]; C.Setting = B["---"]; const auto N = [&](const char* Key) { return std::strtod(B.at(Key).c_str(), nullptr); };
			C.C.Vigor += N("Vigor"); C.C.Endurance += N("Endurance"); C.C.Strength += N("Strength"); C.C.Intelligence += N("Intelligence"); C.C.Luck += N("Luck"); C.C.Faith += N("Faith"); C.C.Still += N("Stillness");
		}
#define X(Name) C.Who.Name = std::strtod(R.at(#Name).c_str(), nullptr);
		BOA_TESTER(X)
#undef X
		All.push_back(C);
	}
	std::vector<std::thread> Pool; const unsigned Hands = std::max(1u, std::min(4u, std::thread::hardware_concurrency()));
	for (unsigned H = 0; H < Hands; ++H) Pool.emplace_back([&, H] { for (size_t I = H; I < All.size(); I += Hands) Run(All[I], People, Most); });
	for (std::thread& T : Pool) T.join();
	std::printf("%-9s %-7s %-9s %9s %9s %7s %8s %9s %6s %7s %6s\n", "class", "setting", "tester", "first try", "mid tries", "gave up", "win time", "boss left", "magic", "winded", "stuck");
	for (FCase& R : All)
	{
		std::vector<double> Tries(R.Tries.begin(), R.Tries.end()); for (int I = 0; I < R.GaveUp; ++I) Tries.push_back(Most + 1);
		const double M = Middle(Tries);
		std::printf("%-9s %-7s %-9s %8.0f%% %9s %6.0f%% %7.0fs %8.0f%% %5.0f%% %6.1f%% %6d\n", R.Class.c_str(), R.Setting.c_str(), R.Tester.c_str(), 100.0 * double(std::count(R.Tries.begin(), R.Tries.end(), 1)) / People, M > Most ? "never" : std::to_string(int(M)).c_str(), 100.0 * R.GaveUp / People, Middle(R.Times), 100 * Middle(R.Left), 100 * R.Notes.MagicDone / std::max(1.0, R.Notes.DamageDone), 100 * R.Notes.TiredTime / std::max(1.0, R.Notes.Time), R.Stuck);
	}
	if (!bBuilds && !bPowers) for (const std::string& Class : RowNames(Dir + "/DT_BoaClasses.csv"))
	{
		FNotes N; for (FCase& R : All) if (R.Class == Class && R.Level == 1) N.Add(R.Notes);
		int Kills = 0; for (auto& [K, V] : N.KilledBy) Kills += V;
		std::printf("\n%s on Normal: what hurts\n%-11s %9s %8s %8s %8s %8s\n", Class.c_str(), "blow", "seen", "hit", "blocked", "parried", "of kills");
		for (auto& [K, B] : N.Blows) std::printf("%-11s %9d %7.0f%% %7.0f%% %7.0f%% %7.0f%%\n", K.c_str(), B.Seen, 100.0 * B.Hurt / std::max(1, B.Seen), 100.0 * B.Blocked / std::max(1, B.Seen), 100.0 * B.Parried / std::max(1, B.Seen), 100.0 * N.KilledBy[K] / std::max(1, Kills));
	}
}
