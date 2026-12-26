// Ossric's flood, without Unreal: it closes in, it burns whoever stays outside, and the inside of the bell is safe.
// g++ -std=c++20 -I Tests/boa_parity -I Plugins/BellOfAshEvolution/Source/BellOfAshEvolution/Public Tests/flood_test.cpp Plugins/BellOfAshEvolution/Source/BellOfAshEvolution/Private/BoaRules.cpp -o flood_test && ./flood_test Plugins/BellOfAshEvolution/Data
#include "load.h"
#include <cmath>
using namespace Boa;
static int Fails = 0, Checks = 0;
static void Check(bool bOk, const std::string& What) { ++Checks; if (!bOk) { ++Fails; std::printf("FAILED: %s\n", What.c_str()); } }
static std::map<int, int> Seen;
static void Run(FSim& S, double Time) { for (double T = 0; T < Time; T += Step) { S.Tick(); for (auto& E : S.Events) ++Seen[int(E.Kind)]; S.Events.clear(); } }
static int Saw(EEvent E) { return Seen[int(E)]; }
static FSim Kneeling(const char* Data, const std::string& Class, double Far, double BX = 0, double BY = 0)
{
	FSim S; S.C = LoadBoa(Data, 1, Class); S.Reset(5); S.B.bActive = true; S.B.X = Room.X + BX; S.B.Y = Room.Y + BY; S.P.X = S.B.X - Far; S.P.Y = S.B.Y; S.B.Phase = 3; S.B.HP = S.B.MaxHP * .33; S.B.State = EBoss::Shift; S.B.T = 0; S.B.Did = 2; Seen.clear();
	while (S.B.State == EBoss::Shift) Run(S, Step); return S;
}
int main(int, char** Arg)
{
	for (const std::string& Class : RowNames(std::string(Arg[1]) + "/DT_BoaClasses.csv"))
	{
		const std::string Who = Class;
		{ FSim S = Kneeling(Arg[1], Class, 250); Check(S.B.State == EBoss::Flood && Saw(EEvent::Flood) == 1, Who + ": phase 3 begins with the flood"); const double Full = S.P.HP; Run(S, S.C.T.FloodTime + .2); Check(S.P.HP < Full * .45 || S.P.bRefused, Who + ": staying outside nearly kills or does"); if (S.P.State != EPlayer::Dead) Check(S.B.State == EBoss::Rest, Who + ": it drains into an opening"); }
		for (double Far : { 70., 250., 450. })
		{
			FSim S = Kneeling(Arg[1], Class, Far, Far > 300 ? 100 : 0); const double Full = S.P.HP; Run(S, .8); S.MoveX = 1; for (int I = 0; I < 400 && S.P.Inside <= 0; ++I) Run(S, Step);
			Check(S.P.Inside > 0 && Saw(EEvent::CrawlIn) == 1, Who + ": walking into him crawls inside"); Check(S.P.HP == Full, Who + ": anyone who goes at once arrives dry"); S.MoveX = 0; Run(S, 1);
			const double Boss = S.B.HP; for (int I = 0; I < 4; ++I) { S.Press(EAct::Light); Run(S, .7); } Check(Saw(EEvent::Heart) == 4 && S.B.HP < Boss, Who + ": his heart can be struck");
			Check(S.P.HP == Full, Who + ": nothing reaches you inside"); S.Press(EAct::Roll); Run(S, .4); Check(S.P.Inside > 0, Who + ": a dodge does not throw you out");
			if (!S.B.bAlive) continue; while (S.B.State == EBoss::Flood) Run(S, Step); Run(S, Step * 2); const double D = std::hypot(S.P.X - S.B.X, S.P.Y - S.B.Y);
			Check(S.P.Inside <= 0 && Saw(EEvent::CrawlOut) == 1, Who + ": you come out when it drains"); Check(D > S.C.T.BossRadius + S.C.T.BodyRadius - 1 && std::hypot(S.P.X - Room.X, S.P.Y - Room.Y) < Room.R, Who + ": out in the open"); Check(S.B.State == EBoss::Rest, Who + ": and he is spent");
		}
	}
	// Out of the bell with him against every wall
	for (int I = 0; I < 12; ++I) { const double Q = I * .5236; FSim S = Kneeling(Arg[1], "Unbroken", 60, std::cos(Q) * 370, std::sin(Q) * 370); if (std::hypot(S.P.X - Room.X, S.P.Y - Room.Y) > Room.R - 20) { S.P.X = S.B.X - std::cos(Q) * 60; S.P.Y = S.B.Y - std::sin(Q) * 60; } Run(S, .6); S.MoveX = S.B.X - S.P.X; S.MoveY = S.B.Y - S.P.Y; Run(S, 1.5); Check(S.P.Inside > 0, "in, beside a wall"); S.MoveX = S.MoveY = 0; Run(S, 9); Check(std::hypot(S.P.X - Room.X, S.P.Y - Room.Y) + S.C.T.BodyRadius <= Room.R + .01 && std::hypot(S.P.X - S.B.X, S.P.Y - S.B.Y) > 50, "out, beside a wall"); }
	// Killing him from inside lets you out
	{ FSim S = Kneeling(Arg[1], "Unbroken", 60); Run(S, .6); S.MoveX = 1; Run(S, 1.5); S.MoveX = 0; S.B.HP = 1; S.Press(EAct::Light); Run(S, .3); Check(!S.B.bAlive && Saw(EEvent::Won) == 1 && S.P.Inside <= 0, "his heart can be the last blow"); }
	// From outside he cannot be hurt while he kneels
	{ FSim S = Kneeling(Arg[1], "Unbroken", 75); const double H = S.B.HP; S.bLock = true; S.Press(EAct::Heavy); Run(S, 1); Check(S.B.HP == H, "his shell turns blows aside"); }
	// The other bosses never flood, and neither does 17.3
	{ FSim S = Kneeling(Arg[1], "Unbroken", 60); S.C.T.FloodTime = 0; S.B.State = EBoss::Shift; S.B.T = 0; Run(S, 2.4); Check(S.B.State != EBoss::Flood, "0 is no flood"); }
	// A blade that meets a wall says so once a swing
	{ FSim S; S.C = LoadBoa(Arg[1], 1); S.Reset(1); S.P.X = Room.X; S.P.Y = Room.Y - Room.R + 30; S.P.Face = -1.5708; S.B.X = Room.X; S.B.Y = Room.Y + 300; Seen.clear(); S.Press(EAct::Light); Run(S, .6); Check(Saw(EEvent::Wall) == 1, "steel on stone"); }
	// Flasks: one hidden in each room, and each boss beaten makes them stronger
	for (unsigned Seed = 1; Seed < 200; ++Seed)
	{
		FSim S; S.C = LoadBoa(Arg[1], 1); S.Reset(Seed); Check(S.bFlask && std::hypot(S.FlaskX - Room.X, S.FlaskY - Room.Y) + S.C.T.BodyRadius < Room.R, "the flask can be reached"); Check(std::hypot(S.FlaskX - S.C.T.StartX, S.FlaskY - Room.Y) > 120, "but not from the lantern"); if (Seed > 3) continue;
		const int Most = S.MaxFlasks(); const double Heal = S.FlaskHeal(); Seen.clear(); S.P.X = S.FlaskX - 60; S.P.Y = S.FlaskY; if (S.FlaskX < Room.X) S.P.X += 120; S.MoveX = S.FlaskX - S.P.X; S.B.X = S.B.Y = Room.Y; S.B.State = EBoss::Await; Run(S, .6);
		Check(Saw(EEvent::FlaskFound) == 1 && S.MaxFlasks() == Most + 1 && S.P.Flasks == Most + 1 && !S.bFlask, "found one, and carry one more"); S.MoveX = 0; S.P.State = EPlayer::Dead; S.P.T = 0; Run(S, S.C.T.DeadTime + .1); Check(S.P.State == EPlayer::Idle && S.P.Flasks == Most + 1 && !S.bFlask, "a fall does not take it back");
		S.Reset(Seed + 9); Check(S.bFlask && S.MaxFlasks() == Most + 1, "the next room hides another"); S.FlasksFound = 3; S.Reset(Seed); Check(!S.bFlask, "until you have three");
		S.B.bActive = true; S.B.X = S.P.X + 60; S.B.Y = S.P.Y; S.B.HP = 1; S.B.Phase = 3; S.B.State = EBoss::Rest; S.B.Rest = 3; S.P.Face = 0; S.Press(EAct::Light); Run(S, .5); Check(!S.B.bAlive && S.Brew == 1 && std::fabs(S.FlaskHeal() - Heal * 1.2) < 1e-6, "a boss beaten makes every flask stronger");
	}
	std::printf("%d checks, %d failed\n", Checks, Fails); return Fails != 0;
}
