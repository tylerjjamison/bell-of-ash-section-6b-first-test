#pragma once
// Which recorded sound answers which moment. The rows are DT_BoaSounds; the recordings themselves are not in this repository.
// Plain C++, so Unreal, the browser version and the tests all choose sounds the same way.
#include <map>
#include <string>
#include <vector>
#include "BoaRules.h"

namespace Boa
{
	struct FSound { std::vector<std::string> Files; double Volume = 1, Low = 1, High = 1, Cooldown = 0, Range = 0; bool bLoop = false; std::string Next; };	// Range 0 is heard everywhere
	struct FHeard { std::string File; double Volume = 1, Pitch = 1, Range = 0; };

	class FSoundBank
	{
	public:
		std::map<std::string, FSound> Rows;
		bool bOn = false;	// the recordings are here. When they are not, the sounds made in code play instead

		bool Has(const std::string& Key) const { return bOn && Rows.count(Key) > 0; }
		// True when the bank answers for this moment. Out.File is empty when it chooses to stay quiet, so nothing else should play either
		bool Pick(const std::string& Key, double Now, double A, double B, FHeard& Out)
		{
			Out = FHeard(); const auto Found = Rows.find(Key); if (!bOn || Found == Rows.end() || Found->second.Files.empty()) return false;
			const FSound& S = Found->second; FMemory& M = Memory[Key];
			if (M.Last >= 0 && Now >= M.At && Now - M.At < S.Cooldown) return true;
			const int N = int(S.Files.size()); int I = N < 2 ? 0 : M.Last < 0 ? int(A * N) % N : (M.Last + 1 + int(A * (N - 1)) % (N - 1)) % N;	// never the same one twice running
			M.Last = I; M.At = Now; Out.File = S.Files[size_t(I)]; Out.Volume = S.Volume; Out.Pitch = S.Low + (S.High - S.Low) * B; Out.Range = S.Range; return true;
		}
		void Forget() { Memory.clear(); }
		static std::vector<std::string> Split(const std::string& Text)
		{
			std::vector<std::string> Out; std::string One;
			for (char C : Text + " ") { if (C != ' ') One += C; else if (!One.empty()) { Out.push_back(One); One.clear(); } }
			return Out;
		}
	private:
		struct FMemory { double At = 0; int Last = -1; };
		std::map<std::string, FMemory> Memory;
	};

	// What a foot meets at this place, by the key of its footsteps
	inline const char* GroundAt(const FSim& Sim, double X, double Y)
	{
		if (Sim.B.State == EBoss::Flood && Sim.B.bAlive && std::hypot(X - Room.X, Y - Room.Y) < Room.R) return "Water";
		if (Sim.C.Map.bOn && std::hypot(X - Room.X, Y - Room.Y) > Room.R)
		{
			for (const FArea& A : Sim.C.Map.Areas) if (X > A.X0 && X < A.X1 && Y > A.Y0 && Y < A.Y1) return A.Name == "Graves" || A.Name == "WestGraves" ? "Ash" : "Stone";
			return "Stone";
		}
		switch (Sim.C.Floor) { case ESurface::Wet: return "Water"; case ESurface::Bronze: return "Metal"; case ESurface::Bone: case ESurface::Cloth: return "Ash"; default: return "Stone"; }
	}
	inline const char* FoeName(EFoe Foe) { switch (Foe) { case EFoe::Vesna: return "Vesna"; case EFoe::Corvane: return "Corvane"; case EFoe::Jailer: return "Jailer"; case EFoe::Oracle: return "Glutton"; default: return "Ossric"; } }

	// The music for now, or nothing while you lie dead
	inline std::string SongFor(const FSim& Sim, const FSoundBank& Bank)
	{
		if (Sim.J.bEnd) return "Music_Revelation";
		if (Sim.P.State == EPlayer::Dead) return "";
		if (Sim.B.bActive && Sim.B.bAlive) { const std::string Own = std::string("Music_") + FoeName(Sim.C.Foe); return Sim.B.Phase >= 3 && Bank.Rows.count(Own + "3") ? Own + "3" : Own; }
		return "Music_Explore";
	}
	inline int FoesAwake(const FSim& Sim) { int N = 0; for (const FBoss& F : Sim.Foes) N += F.bActive && F.bAlive; return N; }
	// The air of the place you stand in
	inline const char* AirFor(const FSim& Sim)
	{
		if (Sim.C.Map.bOn && Sim.P.X < 1700)
			for (const FArea& A : Sim.C.Map.Areas) if (Sim.P.X > A.X0 && Sim.P.X < A.X1 && Sim.P.Y > A.Y0 && Sim.P.Y < A.Y1)
				return A.Name == "Graves" || A.Name == "WestGraves" ? "Air_Ossuary" : A.Name == "Bridge" || A.Name == "Landing" ? "Air_Rookery" : "Air_Keep";
		return Sim.C.Foe == EFoe::Vesna || Sim.C.Foe == EFoe::Oracle ? "Air_Cloister" : Sim.C.Foe == EFoe::Corvane ? "Air_Ossuary" : "Air_Keep";
	}
}
