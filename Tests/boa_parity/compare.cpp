// Replays the recorded fights through the C++ rules and stops at the first frame that differs.
#include "load.h"
#include <cmath>
// Usage: compare <Data folder> <recording> [class]
int main(int Args, char** Arg)
{
	std::ifstream In(Arg[2]); std::string Word; int Fights = 0, Bad = 0, Won = 0, Lost = 0; long Frames = 0; double Worst = 0;
	std::map<std::string, int> Seen;
	static const char* const PS[] = { "idle", "block", "roll", "light", "heavy", "cast", "heal", "hurt", "gbreak", "dead" };
	static const char* const BS[] = { "idle", "str", "rec", "reel", "broken", "shift", "toll", "dead" };
	while (In >> Word)
	{
		int Level, Count; unsigned Seed; In >> Level >> Seed >> Count; ++Fights;
		Boa::FSim S; S.C = LoadBoa(Arg[1], Level, Args > 3 ? Arg[3] : "Unbroken"); S.Reset(Seed); bool bOk = true;
		for (int I = 0; I < Count; ++I)
		{
			std::string Keys, PState, BState; double WX, WY, V[7], BV[6]; int Flasks, Phase, Waves, Shots; double Random;
			In >> Keys >> WX >> WY; for (double& X : V) In >> X; In >> PState >> Flasks; for (double& X : BV) In >> X; In >> BState >> Phase >> Waves >> Shots >> Random;
			if (!bOk) continue;
			for (char K : Keys) switch (K) { case 'L': S.ToggleLock(); break; case 'G': S.Guard(true); break; case 'g': S.Guard(false); break; case 'D': S.Dodge(true); break; case 'd': S.Dodge(false); break;
				case '1': S.Press(Boa::EAct::Light); break; case '2': S.Press(Boa::EAct::Heavy); break; case '3': S.Press(Boa::EAct::Magic); break; case '4': S.Press(Boa::EAct::Shot); break; case '5': S.Press(Boa::EAct::Flask); break; }
			S.MoveX = WX; S.MoveY = WY; S.Tick(); ++Frames;
			for (auto& E : S.Events) ++Seen[std::to_string(int(E.Kind))];
			S.Events.clear();
			const double Mine[] = { S.P.X, S.P.Y, S.P.Face, S.P.HP, S.P.Stamina, S.P.Focus, S.P.T, S.B.X, S.B.Y, S.B.Face, S.B.HP, S.B.Posture, S.B.T };
			static const char* const Name[] = { "x", "y", "face", "hp", "stamina", "focus", "t", "bx", "by", "bface", "bhp", "posture", "bt" };
			for (int J = 0; J < 13; ++J)
			{
				if (J == 12 && BState == "dead") continue;	// only a corpse timer, which the browser never reads
				const double D = std::fabs(Mine[J] - (J < 7 ? V[J] : BV[J - 7])); Worst = std::max(Worst, D);
				if (D > 1e-6 && bOk) { bOk = false; std::printf("fight %d/%u frame %d %s: mine %.6f browser %.6f (browser %s/%s, mine %s/%s, keys %s)\n", Level, Seed, I, Name[J], Mine[J], J < 7 ? V[J] : BV[J - 7], PState.c_str(), BState.c_str(), PS[int(S.P.State)], BS[int(S.B.State)], Keys.c_str()); }
			}
			if (bOk && (PState != PS[int(S.P.State)] || BState != BS[int(S.B.State)] || Flasks != S.P.Flasks || Phase != S.B.Phase || Waves != int(S.Waves.size()) || Shots != int(S.Shots.size())))
			{ bOk = false; std::printf("fight %d/%u frame %d state: browser %s/%s fl%d ph%d w%d s%d, mine %s/%s fl%d ph%d w%d s%d\n", Level, Seed, I, PState.c_str(), BState.c_str(), Flasks, Phase, Waves, Shots, PS[int(S.P.State)], BS[int(S.B.State)], S.P.Flasks, S.B.Phase, int(S.Waves.size()), int(S.Shots.size())); }
			if (I == Count - 1) { if (BState == "dead") ++Won; else if (PState == "dead") ++Lost; }
		}
		if (!bOk) ++Bad;
	}
	std::printf("%d fights, %ld frames, %d won, %d lost, %d differ, largest gap %.2g\nevents:", Fights, Frames, Won, Lost, Bad, Worst);
	for (auto& [K, N] : Seen) std::printf(" %s=%d", K.c_str(), N);
	std::printf("\n"); return Bad || !Fights;
}
