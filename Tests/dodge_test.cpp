// Presses dodge the way a person does, holding the button for a moment, and checks when a blow passes through.
// g++ -std=c++20 -I Tests/boa_parity -I Plugins/BellOfAshEvolution/Source/BellOfAshEvolution/Public Tests/dodge_test.cpp Plugins/BellOfAshEvolution/Source/BellOfAshEvolution/Private/{BoaRules,EvoScene,EvoMotion}.cpp -o dodge_test && ./dodge_test Plugins/BellOfAshEvolution/Data
#include "load.h"
#include "EvoMotion.h"
#include <cmath>
using namespace Boa;
// Does a blow landing After seconds from now pass through, when the button goes down now and comes up Held seconds later?
static bool Passes(FSim S, double Held, double After, bool bMoving, bool bSwinging)
{
	S.B.bActive = true; S.B.Wait = 99; S.B.X = S.P.X + 150; S.B.Y = S.P.Y; S.bLock = true; if (bMoving) { S.MoveY = 1; }
	for (int I = 0; I < 40; ++I) { S.B.Wait = 99; S.Tick(); }
	if (bSwinging) { S.Press(EAct::Light); for (int I = 0; I < 4; ++I) { S.B.Wait = 99; S.Tick(); } }
	S.Dodge(true); const int Up = int(Held * 60 + .5), Hit = int(After * 60 + .5);
	for (int I = 0; I <= Hit; ++I) { if (I == Up) S.Dodge(false); S.B.Wait = 99; S.Tick(); }
	return S.P.bSafe;
}
int main(int, char** Arg)
{
	FSim S; S.C = LoadBoa(Arg[1], 1); S.Reset(3);
	for (const int Case : { 0, 1, 2 }) for (const double Held : { .05, .1, .15, .25 })
	{
		std::printf("%-16s held %3.0f ms: ", Case == 0 ? "standing still" : Case == 1 ? "moving" : "mid-swing", Held * 1000);
		for (int T = 0; T <= 30; T += 2) std::printf("%c", Passes(S, Held, T / 60., Case == 1, Case == 2) ? '#' : '.');
		std::printf("   blow 0 to 500 ms after the press, # is safe\n");
	}
	int Fails = 0, Checks = 0; const auto Check = [&](bool bOk, const std::string& What) { ++Checks; if (!bOk) { ++Fails; std::printf("FAILED: %s\n", What.c_str()); } };
	for (const double Held : { .05, .15, .25 }) for (int Case = 0; Case < 3; ++Case) Check(Passes(S, Held, .05, Case == 1, Case == 2), "a dodge protects within 50 ms however long you hold the button");
	// Each way you can go is its own dodge, and only the one ahead turns your back
	const double Go[4][2] = { { 1, 0 }, { 0, -1 }, { 0, 1 }, { -1, 0 } };
	for (const char* Class : { "Unbroken", "Zenks", "Shrimp", "Curseborn" }) for (int W = 0; W < 5; ++W)
	{
		FSim D; D.C = LoadBoa(Arg[1], 1, Class); D.Reset(3); D.B.bActive = true; D.B.Wait = 99; D.P.X = Room.X; D.P.Y = Room.Y; D.B.X = D.P.X + 250; D.B.Y = D.P.Y; D.bLock = true; D.P.Face = 0;
		if (W < 4) { D.MoveX = Go[W][0]; D.MoveY = Go[W][1]; } D.Dodge(true); D.Tick(); D.Dodge(false); const int Want = W < 4 ? W : 3; const double X = D.P.X, Y = D.P.Y;
		Check(D.P.State == EPlayer::Roll && int(D.P.Way) == Want, std::string(Class) + " dodges the way they are sent"); D.MoveX = D.MoveY = 0;
		for (int K = 0; K < 15; ++K) { D.B.Wait = 99; D.Tick(); }
		Check((D.P.X - X) * Go[Want][0] + (D.P.Y - Y) * Go[Want][1] > 50, std::string(Class) + " goes that way"); Check(std::fabs(AngleBetween(D.P.Face, std::atan2(D.B.Y - D.P.Y, D.B.X - D.P.X))) < .4, std::string(Class) + " keeps facing the boss");
		// The pose: never through the floor, never squashed, and back on both feet at the end
		for (int K = 0; K <= 40; ++K)
		{
			EvoScene::FPose P; EvoScene::DodgePose({ true, K % 2 == 0, Class, Want, K / 40.f }, std::string(Class) == "Curseborn", P);
			Check(P.bDodge && P.Body.Scale > .85f && P.Body.Scale < 1.05f, "no fighter shrinks into a ball"); if (K == 40) Check(std::fabs(std::remainder(P.Body.Turn.Pitch, 360.f)) + std::fabs(std::remainder(P.Body.Turn.Roll, 360.f)) + std::fabs(std::remainder(P.Body.Turn.Yaw, 360.f)) < 1, "they end upright");
		}
	}
	// A dodge pressed a moment too early remembers where you were going
	{ FSim D; D.C = LoadBoa(Arg[1], 1); D.Reset(3); D.B.bActive = true; D.B.Wait = 99; D.B.X = D.P.X + 250; D.bLock = true; D.Tick(); D.P.State = EPlayer::Hurt; D.P.T = 0; D.MoveY = 1; D.Dodge(true); D.Tick(); D.MoveY = 0; D.Dodge(false); for (int K = 0; K < 14; ++K) { D.B.Wait = 99; D.Tick(); } Check(D.P.State == EPlayer::Roll && D.P.Way == EWay::Right, "an early press keeps its direction"); }
	std::printf("%d checks, %d failed\n", Checks, Fails); return Fails != 0;
}
