#pragma once
#include "BoaRules.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
using FRow = std::map<std::string, std::string>;
inline std::vector<FRow> Csv(const std::string& Path)
{
	std::ifstream In(Path); if (!In) { std::printf("missing %s\n", Path.c_str()); std::exit(2); }
	std::vector<std::vector<std::string>> Cells; std::string Line;
	while (std::getline(In, Line))
	{
		std::vector<std::string> Row(1); bool bQuote = false;
		for (char Ch : Line) { if (Ch == '"') bQuote = !bQuote; else if (Ch == ',' && !bQuote) Row.emplace_back(); else if (Ch != '\r') Row.back() += Ch; }
		Cells.push_back(Row);
	}
	std::vector<FRow> Out;
	for (size_t I = 1; I < Cells.size(); ++I) { FRow R; for (size_t J = 0; J < Cells[0].size(); ++J) R[Cells[0][J]] = J < Cells[I].size() ? Cells[I][J] : ""; Out.push_back(R); }
	return Out;
}
// Every row of a table, in order
inline std::vector<std::string> RowNames(const std::string& Path) { std::vector<std::string> O; for (FRow& R : Csv(Path)) O.push_back(R["---"]); return O; }
inline Boa::FConfig LoadBoa(const std::string& Dir, int Level, const std::string& Class = "Unbroken", const std::string& Boss = "Ossric", int Map = 0)	// Map is 0 for none, or a place of DT_BoaMap counted from 1
{
	Boa::FConfig C; const auto N = [](FRow& R, const char* K) { return std::strtod(R.at(K).c_str(), nullptr); };
	std::set<std::string> Need; for (auto& K : Boa::FTuning::Names()) Need.insert(K);
	for (FRow R : Csv(Dir + "/DT_BoaTuning.csv")) { if (!C.T.Set(R["---"], N(R, "Value"))) { std::printf("unused tuning %s\n", R["---"].c_str()); std::exit(2); } Need.erase(R["---"]); }
	if (!Need.empty()) { std::printf("tuning missing %s\n", Need.begin()->c_str()); std::exit(2); }
	FRow Foe; for (FRow& R : Csv(Dir + "/DT_BoaBosses.csv")) if (R["---"] == Boss) Foe = R;
	if (Foe.empty() || !Boa::FindFoe(Boss, C.Foe) || !Boa::FindPower(Foe["Gift"], C.Gift) || !Boa::SetAll(C.T, Foe["Tuning"])) { std::printf("bad boss %s\n", Boss.c_str()); std::exit(2); }
	bool bMade = Boa::FindSurface(Foe["Body"], C.Body); for (FRow& R : Csv(Dir + "/DT_BoaPlaces.csv")) if (R["---"] == Boss) bMade &= Boa::FindSurface(R["Walls"], C.Walls) && Boa::FindSurface(R["Floor"], C.Floor);
	if (!bMade) { std::printf("bad surface\n"); std::exit(2); }
	FRow K; for (FRow& R : Csv(Dir + "/DT_BoaClasses.csv")) if (R["---"] == Class) K = R;
	if (K.empty()) { std::printf("no class %s\n", Class.c_str()); std::exit(2); }
	C.Vigor = N(K, "Vigor"); C.Endurance = N(K, "Endurance"); C.Strength = N(K, "Strength"); C.Intelligence = N(K, "Intelligence"); C.Spells = Boa::FindPowers(K["Spells"]); if (!Boa::FindTrait(K["Trait"], C.Trait)) { std::printf("no trait %s\n", K["Trait"].c_str()); std::exit(2); } if (!Boa::FindPower(K["Principle"], C.Principle)) { std::printf("no power %s\n", K["Principle"].c_str()); std::exit(2); }
	const auto Learn = [&](const std::string& Names, const char* Table)
	{
		std::stringstream Known(Names); std::string One; auto All = Csv(Dir + Table);
		while (Known >> One)
		{
			bool bFound = false;
			for (FRow& R : All) if (R["---"] == One) { Boa::FSign Q; Q.Name = One; bFound = Boa::FindKind(R["Kind"], Q.Kind) && Boa::FindPower(R["Power"], Q.Power); Q.Cost = N(R, "Cost"); Q.Blood = N(R, "Blood"); Q.CastAt = N(R, "CastAt"); Q.CastTime = N(R, "CastTime"); Q.Reach = N(R, "Reach"); Q.Width = N(R, "Width"); Q.Speed = N(R, "Speed"); Q.Time = N(R, "Time"); Q.Count = N(R, "Count"); Q.Damage = N(R, "Damage"); Q.Posture = N(R, "Posture"); Q.Heal = N(R, "Heal"); Q.Chill = N(R, "Chill"); Q.Burn = N(R, "Burn"); Q.Turn = N(R, "Turn"); C.Signs.push_back(Q); }
			if (!bFound) { std::printf("bad spell %s\n", One.c_str()); std::exit(2); }
		}
	};
	Learn(K["Signs"], "/DT_BoaSpells.csv");
	for (FRow& R : Csv(Dir + "/DT_BoaWeapons.csv")) if (R["---"] == K["Weapon"] && !R["Art"].empty()) { C.WeaponArt = int(C.Signs.size()); Learn(R["Art"], "/DT_BoaArts.csv"); }
	for (FRow& R : Csv(Dir + "/DT_BoaWeapons.csv")) if (R["---"] == K["Weapon"]) C.Weapon = { N(R, "Damage"), N(R, "Posture"), N(R, "Riposte"), N(R, "Behind"), N(R, "Metal"), N(R, "Tone"), Boa::Grade(R["Strength"][0]), Boa::Grade(R["Intelligence"][0]), Boa::Grade(R["Faith"][0]), Boa::Grade(R["Luck"][0]) };
	const char* const Ways[] = { "Ahead", "Left", "Right", "Back" };
	for (FRow& R : Csv(Dir + "/DT_BoaDodges.csv")) for (int W = 0; W < 4; ++W) if (R["---"] == Class + Ways[W]) { C.Dodges[W] = { N(R, "Time"), N(R, "Fast"), N(R, "Slow"), N(R, "FastTime"), N(R, "SafeTo"), N(R, "Cost") }; }
	int I = 0;
	for (FRow R : Csv(Dir + "/DT_BoaMoves.csv")) { if (R["---"].rfind(K["Weapon"], 0) != 0) continue; Boa::FMove& M = I < 3 ? C.Light[I] : C.Heavy; ++I; M = { N(R, "WindUp"), N(R, "Active"), N(R, "Recover"), N(R, "Stamina"), N(R, "Reach"), N(R, "Arc"), N(R, "Lunge"), N(R, "Damage"), R["bBig"] == "true", R["bHop"] == "true" }; }
	for (FRow R : Csv(Dir + "/DT_BoaStrikes.csv"))
	{
		Boa::FStrike S; S.Name = R["---"]; S.Pose = R["Pose"]; const std::string Sh = R["Shape"]; S.Shape = Sh == "Arc" ? Boa::EShape::Arc : Sh == "Circle" ? Boa::EShape::Circle : Sh == "Leap" ? Boa::EShape::Leap : Sh == "Cast" ? Boa::EShape::Cast : Boa::EShape::Dash;
		S.WindUp = N(R, "WindUp"); S.Active = N(R, "Active"); S.Reach = N(R, "Reach"); S.Arc = N(R, "Arc"); S.Damage = N(R, "Damage"); S.Lunge = N(R, "Lunge"); S.Side = N(R, "Side"); S.Delay = N(R, "Delay"); S.Recover = N(R, "Recover"); S.Gap = N(R, "Gap");
		S.Offset = N(R, "Offset"); S.Radius = N(R, "Radius"); S.Length = N(R, "Length"); S.Width = N(R, "Width"); S.TurnRate = N(R, "TurnRate"); S.AimLock = N(R, "AimLock"); S.BellPhase = int(N(R, "BellPhase")); S.bParryable = R["bParryable"] == "true"; S.Chase = N(R, "Chase"); S.FirePhase = int(N(R, "FirePhase")); S.bBlinks = R["bBlinks"] == "true"; S.bDrains = R["bDrains"] == "true"; if (!Boa::FindSpell(R["Casts"], S.Casts)) { std::printf("no spell %s\n", R["Casts"].c_str()); std::exit(2); } C.Strikes.push_back(S);
	}
	const auto Taught = [&](const std::string& Who, std::vector<Boa::FCombo>& To) { for (FRow R : Csv(Dir + "/DT_BoaStrings.csv"))
	{
		if (R["Boss"] != Who) continue;
		Boa::FCombo S; S.Memory = R["Memory"]; std::stringstream W(R["Strikes"]); std::string One;
		while (W >> One) { const int F = C.FindStrike(One); if (F < 0) { std::printf("no strike %s\n", One.c_str()); std::exit(2); } S.Strikes.push_back(F); }
		if (S.Strikes.empty() && !Boa::FindDeed(S.Memory, S.Does)) { std::printf("no deed %s\n", S.Memory.c_str()); std::exit(2); }
		S.Blocks = N(R, "Blocks"); S.Near = N(R, "Near"); S.Far = N(R, "Far"); S.Behind = N(R, "Behind"); S.MinPhase = int(N(R, "MinPhase")); S.MaxPhase = int(N(R, "MaxPhase")); S.bPunishHeal = R["bPunishHeal"] == "true"; S.Rush = N(R, "Rush"); S.Drinks = N(R, "Drinks"); S.Close = N(R, "Close"); S.MidRange = N(R, "Mid"); S.Distant = N(R, "Distant"); To.push_back(S);
	} };
	Taught(Boss, C.Strings);
	if (Map)
	{
		C.bTide = Class == "Shrimp";
		for (FRow& R : Csv(Dir + "/DT_BoaFoes.csv"))
		{
			Boa::FFoeKind F; F.Name = R["---"]; F.Model = R["Model"]; F.Health = N(R, "Health"); F.Radius = N(R, "Radius"); F.Speed = N(R, "Speed"); F.TurnRate = N(R, "TurnRate"); F.Sees = N(R, "Sees"); F.Near = N(R, "Near"); F.Poise = N(R, "Poise"); F.Wait = N(R, "Wait"); F.Essence = int(N(R, "Essence")); F.Rises = N(R, "Rises");
			if (!Boa::FindManner(R["Manner"], F.Manner) || !Boa::FindSurface(R["Body"], F.Body)) { std::printf("bad manner\n"); std::exit(2); } Taught(F.Name, F.Strings); C.Foes.push_back(F);
		}
		C.Map.bOn = true; C.Map.Zone = Map - 1; C.Map.GateX = -9999;
		for (FRow& R : Csv(Dir + "/DT_BoaMap.csv"))
		{
			if (int(N(R, "Zone")) != C.Map.Zone) continue;
			const std::string What = R["Kind"]; const Boa::FSpot At{ R["---"], N(R, "X"), N(R, "Y"), N(R, "X1") }; Boa::FMap& M = C.Map;
			if (What == "Area") M.Areas.push_back({ R["---"], At.X, At.Y, N(R, "X1"), N(R, "Y1"), R["Look"] });
			else if (What == "Door") M.Doors.push_back({ R["---"], At.X, At.Y, N(R, "Face") / 57.29578, int(N(R, "To")), int(N(R, "Needs")) });
			else if (What == "Gate") M.GateX = At.X; else if (What == "Bell") M.Bell = At;
			else if (What == "Foe") { Boa::FSpawn P; P.Kind = -1; for (size_t Q = 0; Q < C.Foes.size(); ++Q) if (C.Foes[Q].Name == R["Title"]) P.Kind = int(Q); if (P.Kind < 0) { std::printf("no foe %s\n", R["Title"].c_str()); std::exit(2); } P.X = At.X; P.Y = At.Y; P.Face = N(R, "Face") / 57.29578; P.bBell = R["Text"] == "Bell"; M.Spawns.push_back(P); }
			else (What == "Block" ? M.Blocks : What == "Ember" ? M.Embers : What == "Note" ? M.Notes : What == "Soul" ? M.Souls : What == "Tale" ? M.Tales : What == "Lamp" ? M.Lamps : M.Flasks).push_back(At);
		}
	}
	FRow L = Csv(Dir + "/DT_BoaDifficulty.csv").at(size_t(Level)); C.Level = { N(L, "DamageTaken"), N(L, "EnemyHealth"), N(L, "ParryWindow"), N(L, "BossRest"), int(N(L, "Flasks")), N(L, "Mercy"), N(L, "Tricks"), N(L, "Warn") };
	return C;
}
