// Checks the touch controls without Unreal.
// g++ -std=c++17 -I Plugins/BellOfAshEvolution/Source/BellOfAshEvolution/Public Tests/touch_test.cpp -o touch_test && ./touch_test
#include "BoaTouch.h"
#include <cstdio>
using namespace Boa;
static int Fails = 0, Checks = 0;
static void Check(bool bOk, const char* What) { ++Checks; if (!bOk) { ++Fails; std::printf("FAILED: %s\n", What); } }
static bool Near(float A, float B) { return std::fabs(A - B) < 0.001f; }
int main()
{
	const unsigned Lantern = FightTouches | Bit(ETouch::Rest) | Bit(ETouch::Class) | Bit(ETouch::Build) | Bit(ETouch::Evolve) | Bit(ETouch::Boss) | Bit(ETouch::Watch);
	const unsigned Evolved = FightTouches | Bit(ETouch::Magic2) | Bit(ETouch::Switch), Ring = Bit(ETouch::Take) | Bit(ETouch::Vow) | Bit(ETouch::Forget) | Bit(ETouch::Close);
	// Every set of buttons fits every screen shape, from an iPad to a long phone, without overlapping
	for (const float Wide : { 1440.f, 1920.f, 2340.f, 2520.f }) for (const float Margin : { 0.f, 150.f }) for (const unsigned Shown : { FightTouches, Lantern, Evolved, Ring })
		for (int A = 0; A < Touches; ++A)
		{
			if (!(Shown & (1u << A))) continue;
			const FTouchSpot P = FTouchPad::Spot(ETouch(A), Wide, Margin); char Name[96];
			std::snprintf(Name, sizeof Name, "button %d on the screen, width %.0f, margin %.0f", A, Wide, Margin); Check(P.R >= 60 && P.X - P.R >= 0 && P.X + P.R <= Wide && P.Y - P.R >= 0 && P.Y + P.R <= 1080, Name);
			for (int C = A + 1; C < Touches; ++C) if (Shown & (1u << C))
			{ const FTouchSpot Q = FTouchPad::Spot(ETouch(C), Wide, Margin); std::snprintf(Name, sizeof Name, "buttons %d and %d apart, width %.0f, margin %.0f", A, C, Wide, Margin); Check(std::hypot(P.X - Q.X, P.Y - Q.Y) >= P.R + Q.R, Name); }
		}
	const float W = 2340, M = 100; FTouchPad T; std::vector<FFinger> F(2);
	const auto Step = [&](unsigned Shown = FightTouches, bool bMoves = true) { T.Step(F, W, M, Shown, bMoves); };
	const auto Put = [&](int I, ETouch B) { const FTouchSpot S = FTouchPad::Spot(B, W, M); F[size_t(I)] = { true, S.X, S.Y }; };
	Put(0, ETouch::Light); Step(); Check(T.Pressed(ETouch::Light) && T.Held(ETouch::Light) && !T.bTapped, "a touch presses");
	Step(); Check(!T.Pressed(ETouch::Light) && T.Held(ETouch::Light), "holding does not press again");
	F[0].X -= 700; Step(); Check(T.Held(ETouch::Light) && Near(T.Yaw, 0) && !T.Held(ETouch::Roll), "sliding off keeps the button");
	F[0].bDown = false; Step(); Check(!T.Held(ETouch::Light), "lifting lets go");
	F[0] = { true, 400, 800 }; Step(); Check(T.bStick && Near(T.Side, 0) && Near(T.Ahead, 0), "the stick starts where the thumb lands");
	F[0].Y -= 65; Step(); Check(Near(T.Ahead, 0.5f) && Near(T.Side, 0), "up is ahead");
	F[0] = { true, 1400, 800 }; Step(); Check(Near(T.Side, 1) && Near(T.Ahead, 0) && Near(T.KnobX, 530), "the stick stops at full push");
	Put(1, ETouch::Roll); Step(); Check(T.Pressed(ETouch::Roll) && Near(T.Side, 1), "move and roll together");
	Step(); Check(T.Held(ETouch::Roll), "roll can be held to sprint");
	F[1] = {}; Step(); F[1] = { true, 1300, 400 }; Step(); Check(Near(T.Yaw, 0), "a new drag does not jump");
	F[1].X += 100; F[1].Y += 10; Step(); Check(Near(T.Yaw, 0.25f) && Near(T.Pitch, 0.018f) && Near(T.Side, 1), "look while moving");
	Step(); Check(Near(T.Yaw, 0), "a still finger does not turn");
	F[0] = {}; F[1] = {}; Step(); Check(!T.bStick && Near(T.Side, 0), "all fingers up");
	Put(0, ETouch::Evolve); Step(Lantern); Check(T.Pressed(ETouch::Evolve), "evolve opens the ring");
	Step(Ring, false); Check(!T.Held(ETouch::Evolve), "a button that left lets go");
	Put(0, ETouch::Take); Step(Ring, false); Check(!T.Held(ETouch::Take), "a held finger cannot press the next screen");
	F[0] = {}; Step(Ring, false); Put(0, ETouch::Take); Step(Ring, false); Check(T.Pressed(ETouch::Take), "a new touch can");
	F[0] = {}; Step(Ring, false); F[0] = { true, 700, 500 }; Step(Ring, false); Check(T.bTapped && Near(T.TapX, 700) && !T.bStick, "taps on the ring are passed on");
	Step(Ring, false); Check(!T.bTapped, "once"); Step(); Check(!T.bStick && !T.bTapped, "and do not become a stick");
	// One magic button. A tap casts, a hold shoots until it is let go, and never both
	Check(!(FightTouches & Bit(ETouch::Shoot)), "there is no second magic button"); F[0] = F[1] = {}; Step();
	Put(0, ETouch::Magic); int Spells = 0, Shots = 0; const auto Count = [&] { Spells += T.Pressed(ETouch::Magic); Shots += T.Pressed(ETouch::Shoot); };
	for (int I = 0; I < 8; ++I) { Step(); Count(); } Check(!Spells && !Shots, "nothing while the thumb is still down"); F[0] = {}; Step(); Count(); Step(); Count(); Check(Spells == 1 && !Shots, "a tap casts once");
	Put(0, ETouch::Magic); Spells = 0; for (int I = 0; I < 66; ++I) { Step(); Count(); } F[0] = {}; Step(); Count(); Check(!Spells && Shots == 3, "a held second shoots three times and does not cast");
	for (const float Wide : { 1440.f, 1920.f, 2340.f }) for (int Own = 0; Own < 8; ++Own) for (int I = 0; I < 8; ++I)
	{ const FTouchSpot S = RingSpot(I, Own, Wide); Check(RingAt(S.X + 60, S.Y - 30, 8, Own, Wide) == I && S.X > RingHalfWide, "each power on the ring can be tapped"); }
	Check(RingAt(1920 * 0.3f, 560, 8, 0, 1920) == -1, "the middle of the ring is empty");
	std::printf("%d checks, %d failed\n", Checks, Fails); return Fails;
}
