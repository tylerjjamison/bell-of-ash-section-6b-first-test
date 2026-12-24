// Plays the combat rules without Unreal, using the real tables.
// g++ -std=c++17 -I Plugins/BellOfAshEvolution/Source/BellOfAshEvolution/Public Tests/rules_test.cpp Plugins/BellOfAshEvolution/Source/BellOfAshEvolution/Private/EvoRules.cpp -o rules_test && ./rules_test
#include "EvoRules.h"
#include <cmath>
#include <cstdio>
#include <fstream>
#include <functional>
#include <map>
using namespace Evo;
using Row = std::map<std::string, std::string>;
using Table = std::map<std::string, Row>;
static int Fails = 0;
#define CHECK(c) do { bool ok_ = (c); printf("%s  %s\n", ok_ ? "ok  " : "FAIL", #c); if (!ok_) ++Fails; } while (0)

static std::vector<std::string> Split(const std::string& L) { std::vector<std::string> O(1); bool Q = false; for (char c : L) { if (c == '"') Q = !Q; else if (c == ',' && !Q) O.emplace_back(); else if (c != '\r') O.back() += c; } return O; }
static Table Load(const std::string& N) { std::ifstream F("Plugins/BellOfAshEvolution/Data/DT_" + N + ".csv"); std::string L; std::getline(F, L); auto H = Split(L); Table T; while (std::getline(F, L)) { auto V = Split(L); if (V.size() != H.size()) { printf("FAIL %s: bad column count: %s\n", N.c_str(), L.c_str()); ++Fails; continue; } for (size_t i = 1; i < H.size(); ++i) T[V[0]][H[i]] = V[i]; } return T; }
static float N(const Row& R, const char* K) { auto It = R.find(K); if (It == R.end()) { printf("FAIL missing column %s\n", K); ++Fails; return 0; } return std::stof(It->second); }
static FAttackNums Atk(const Row& R) { FAttackNums A; A.WindUp=N(R,"WindUp");A.Active=N(R,"Active");A.Recovery=N(R,"Recovery");A.Hits=int(N(R,"Hits"));A.HitGap=N(R,"HitGap");A.DamageMult=N(R,"DamageMult");A.Reach=N(R,"Reach");A.HalfAngle=N(R,"HalfAngle");A.StaminaCost=N(R,"StaminaCost");A.Lunge=N(R,"Lunge");A.Knockback=N(R,"Knockback");A.FreezeFrames=N(R,"FreezeFrames");A.StaggerTime=N(R,"StaggerTime");A.bParryable=R.at("bParryable")=="True"; return A; }
static FTechNums Tec(const Row& R) { FTechNums T; T.StaminaCost=N(R,"StaminaCost");T.MagicCost=N(R,"MagicCost");T.Cooldown=N(R,"Cooldown");T.CastTime=N(R,"CastTime");T.Duration=N(R,"Duration");T.Distance=N(R,"Distance");T.ChargeTime=N(R,"ChargeTime");T.KeepTime=N(R,"KeepTime");T.DamageMult=N(R,"DamageMult");T.BurnMult=N(R,"BurnMult"); return T; }
static FConfig Cfg; static FResonance Base;
static int Prin(const std::string& S) { return S == "Stillness" ? Stillness : S == "Wind" ? Wind : S == "Fire" ? Fire : -1; }
static void LoadAll()
{
	auto Tu = Load("Tuning"); for (auto& K : FTuning::Names()) if (!Tu.count(K)) { printf("FAIL tuning row missing: %s\n", K.c_str()); ++Fails; }
	for (auto& [K, R] : Tu) if (!Cfg.T.Set(K, N(R, "Value"))) { printf("FAIL unused tuning row: %s\n", K.c_str()); ++Fails; }
	auto Cl = Load("Class")["Nameless"]; Cfg.Class = { N(Cl,"Vitality"), N(Cl,"Stamina"), N(Cl,"Power"), N(Cl,"Magic"), int(N(Cl,"HealCharges")) };
	auto En = Load("Enemies")["Hollow"]; Cfg.Enemy = { N(En,"Health"),N(En,"Damage"),N(En,"Speed"),N(En,"Radius"),N(En,"AttackRange"),N(En,"HoldRange"),N(En,"IntentTime"),N(En,"CooldownMin"),N(En,"CooldownMax"),N(En,"OverheadChance"),N(En,"TurnRate"),N(En,"WindUpTurnRate") };
	auto A = Load("Attacks"); Cfg.Light=Atk(A["Light"]);Cfg.Heavy=Atk(A["Heavy"]);Cfg.Reave=Atk(A["Reave"]);Cfg.FoeSwing=Atk(A["HollowSwing"]);Cfg.FoeOverhead=Atk(A["HollowOverhead"]);
	auto T = Load("Techniques"); Cfg.HeldBreath=Tec(T["HeldBreath"]);Cfg.Gone=Tec(T["Gone"]);Cfg.Kindle=Tec(T["Kindle"]);
	for (auto& [K, R] : Load("Principles")) { int P = Prin(R["Principle"]); Base.bUsed[P]=true; Base.Cap[P]=int(N(Cl,("Cap"+R["Principle"]).c_str())); Base.TechRank[P]=int(N(R,"TechniqueRank")); Base.XPPerEvent[P]=N(R,"XPPerEvent"); }
	for (auto& [K, R] : Load("PrincipleRanks")) { int P = Prin(R["Principle"]), I = int(N(R,"Rank")); Base.bHasRank[P][I]=true; Base.Nums[P][I]={N(R,"TotalXP"),N(R,"TellLead"),N(R,"ParryWindowBonus"),N(R,"CounterBonus"),N(R,"SpeedBonus"),N(R,"ReachBonus"),N(R,"StaminaSave"),N(R,"BurnPerSecond"),N(R,"BurnTime"),N(R,"BurstDamage"),N(R,"BurstRadius")}; }
	auto Me = Load("Messages"); for (auto K : {"NoStamina","NoMagic","NoTarget","Rested","YouDied","NoTechnique","NotReady","KindleMagic","NoHeals","BreathHeld","Wave","SwapNone","AtEmber"}) if (!Me.count(K)) { printf("FAIL message missing: %s\n", K); ++Fails; }
}
struct Rig
{
	FResonance R = Base; FSim S; std::map<EEv, int> Count; std::vector<std::string> Said;
	Rig(unsigned Seed = 1) { S.C = Cfg; S.Res = &R; S.Start(Seed); }
	void Go(FInput In = {}, float Time = 1.f / 120) { bool First = true; for (float T = 0; T < Time - 1e-5f; T += 1.f / 120) { FInput I = In; if (!First) { I.bLight=I.bHeavy=I.bRoll=I.bParry=I.bMagic=I.bHeal=I.bGone=I.bKindle=I.bLock=I.bUse=I.bSwap=false; } First = false; S.Step(1.f / 120, I); for (auto& E : S.Events) { ++Count[E.Type]; if (E.Type == EEv::Message) Said.push_back(E.Text); } S.Events.clear(); } }
	// One passive dummy in front of the player.
	FFoe& Dummy(float Dist = 150) { S.Foes.clear(); FFoe F; F.Id = 999; F.Radius = Cfg.Enemy.Radius; F.HP = F.MaxHP = 1000; F.Pos = S.P.Pos + FV2{ Dist, 0 }; F.Face = 3.14159f; F.Cooldown = 9999; S.Foes.push_back(F); S.P.Face = 0; return S.Foes[0]; }
	void Swing(bool Over) { FFoe& F = S.Foes[0]; F.State = EFS::WindUp; F.T = 0; F.bOverhead = Over; F.bHitDone = false; }
};
static FInput Press(bool FInput::* B) { FInput I; I.*B = true; return I; }
static float Hurt(Rig& R) { return Cfg.Class.Vitality - R.S.P.HP; }

struct Result { float Clear, Taken; int Deaths, S, W, F; float T1, T3; };
// Plays with human-like reaction time. Style: 0 parry, 1 sprint attacks, 2 heavy attacks, 3 plain light attacks and rolls.
static Result Play(int Style, unsigned Seed, float Seconds, int StartRank, float React)
{
	Rig G(Seed); int Focus = Style == 0 ? Stillness : Style == 1 ? Wind : Fire;
	if (StartRank && Style < 3) G.R.SetRank(Focus, StartRank);
	float T = 0, Taken = 0, LastHP = Cfg.Class.Vitality, T1 = -1, T3 = -1; int Kills = 0, Deaths = 0; unsigned Rn = Seed * 77 + 5; auto Rnd = [&] { Rn = Rn * 1664525u + 1013904223u; return ((Rn >> 8) & 0xFFFF) / 65536.f; };
	std::map<int, float> Jit; float RunFor = 0;
	while (T < Seconds)
	{
		FInput I; FSim& S = G.S; FFoe* Near = nullptr; float D = 1e9f; FFoe* Threat = nullptr;
		for (auto& F : S.Foes) { float L = (F.Pos - S.P.Pos).Len(); if (L < D) { D = L; Near = &F; } if ((F.State == EFS::WindUp) && L < 420) Threat = &F; }
		bool Free = S.P.State == EPS::Free;
		if (Near)
		{
			FV2 To = (Near->Pos - S.P.Pos).Norm(); if (!S.P.LockId) I.bLock = true;
			if (Threat)
			{
				if (!Jit.count(Threat->Id)) Jit[Threat->Id] = (Rnd() - .5f) * 2 * React;
				float Left = S.FoeAttack(*Threat).WindUp - Threat->T; bool Parry = Style == 0 && !Threat->bOverhead;
				float Lead = (Parry ? .08f : .12f) + Jit[Threat->Id];
				if (Left <= Lead && Free) { if (Parry) I.bParry = true; else { I.bRoll = true; I.Move = FV2{ -To.Y, To.X }; } Jit.erase(Threat->Id); }
				else if (Style == 0 || Left < .55f) { /* wait for it */ }
				else if (D < 200) (Style == 2 ? I.bHeavy : I.bLight) = false;
			}
			else if (S.P.Stamina > (Style == 2 ? 34 : 24) && Free)
			{
				if (Style == 1) { if (RunFor > 0) { RunFor -= 1.f / 120; I.Move = To * -1.f; I.bSprint = true; } else if (D > 210) { I.Move = To; I.bSprint = true; } else if (S.P.SprintAge < .1f) { I.bLight = true; RunFor = .5f; } else RunFor = .35f; }
				else if (D > 185) I.Move = To;
				else if (Style == 2) I.bHeavy = Near->State != EFS::Intent;
				else if (Style == 0) I.bLight = Near->bParried;
				else I.bLight = Near->State != EFS::Intent;
			}
			else if (S.P.Stamina < 20 && D < 300) I.Move = To * -1.f;
			if (S.P.HP < 40 && S.P.Heals > 0 && Free && !Threat) I.bHeal = true;
		}
		int Before = G.Count[EEv::PlayerDied]; G.Go(I);
		if (S.P.HP < LastHP) Taken += LastHP - S.P.HP;
		LastHP = S.P.HP; Kills = G.Count[EEv::FoeDied];
		if (G.Count[EEv::PlayerDied] > Before) ++Deaths;
		T += 1.f / 120; if (T1 < 0 && G.R.Rank[Focus] >= 1) T1 = T; if (T3 < 0 && G.R.Rank[Focus] >= 3) T3 = T;
	}
	return { Kills * 60.f / Seconds, Taken * 60.f / Seconds, Deaths, G.R.Rank[Stillness], G.R.Rank[Wind], G.R.Rank[Fire], T1, T3 };
}

int main()
{
	LoadAll();
	puts("-- Resonance");
	{ FResonance R = Base; int Ev = 0; while (R.Rank[Fire] < 3) { R.AddEvent(Fire); if (++Ev > 99) break; } printf("     Fire rank 3 after %d heavies\n", Ev); CHECK(Ev == 15); for (int i = 0; i < 50; ++i) R.AddEvent(Fire); CHECK(R.Rank[Fire] == 3); CHECK(R.Home == Fire && R.Equip == -1);
	  R.SetRank(Wind, 1); CHECK(R.Home == Fire && R.Equip == Wind); R.SetRank(Stillness, 2); CHECK(R.Equip == Wind && !R.IsActive(Stillness)); CHECK(R.CycleEquip() && R.Equip == Stillness); CHECK(R.CycleEquip() && R.Equip == Wind); CHECK(R.AddEvent(Heat) == 0); }
	{ FResonance R = Base; R.SetRank(Fire, 1); R.SetRank(Wind, 1); R.SetRank(Wind, 2); CHECK(R.Home == Wind && R.Equip == Fire); }
	puts("-- Hits and stamina");
	{ Rig G; float HP = G.Dummy().HP; G.Go(Press(&FInput::bLight), 1); CHECK(std::fabs(HP - G.S.Foes[0].HP - 23) < .1f); CHECK(G.Count[EEv::Hit] == 1); }
	{ Rig G; G.Dummy(); G.Go(Press(&FInput::bHeavy), 2); CHECK(G.Count[EEv::HeavyHit] == 2); CHECK(G.R.XP[Fire] == 8); }
	{ Rig G; G.Dummy(); FInput I; I.Move = {1,0}; I.bSprint = true; G.S.Foes[0].Pos = G.S.P.Pos + FV2{500,0}; G.Go(I, .4f); I.bLight = true; G.Go(I, .6f); CHECK(G.R.XP[Wind] == 8); }
	{ Rig G; G.Dummy(); G.Go(Press(&FInput::bLight), 1); CHECK(G.R.XP[Wind] == 0); }
	puts("-- Defence");
	{ Rig G; G.Dummy(); G.Swing(false); G.Go({}, 1.2f); CHECK(std::fabs(Hurt(G) - 18) < .1f); }
	{ Rig G; G.Dummy(); G.Swing(false); G.Go({}, .65f); G.Go(Press(&FInput::bParry), .5f); CHECK(Hurt(G) == 0 && G.S.Foes[0].bParried); CHECK(G.R.XP[Stillness] == 10); float HP = G.S.Foes[0].HP; G.Go(Press(&FInput::bLight), .6f); CHECK(std::fabs(HP - G.S.Foes[0].HP - 46) < .1f); }
	{ Rig G; G.Dummy(); G.Swing(true); G.Go({}, .95f); G.Go(Press(&FInput::bParry), .6f); CHECK(Hurt(G) > 0); }
	{ Rig G; G.Dummy(); G.Swing(true); G.Go({}, .95f); FInput I = Press(&FInput::bRoll); I.Move = {0,1}; G.Go(I, .6f); CHECK(Hurt(G) == 0); }
	{ Rig G; G.Dummy(); G.Swing(false); FInput I; I.bGuard = true; G.Go(I, 1.2f); CHECK(Hurt(G) > 2 && Hurt(G) < 3); }
	puts("-- Rank effects");
	auto ParrySpan = [](int Rank) { int Ok = 0; for (int Ms = 0; Ms < 700; Ms += 10) { Rig G; if (Rank) G.R.SetRank(Stillness, Rank); G.Dummy(); G.Swing(false); if (Ms) G.Go({}, Ms / 1000.f); G.Go(Press(&FInput::bParry), 1.3f - Ms / 1000.f); if (Hurt(G) == 0) Ok += 10; } return Ok; };
	{ int A = ParrySpan(0), B = ParrySpan(1), C = ParrySpan(3); printf("     parry timing that works: rank 0 %d ms, rank 1 %d ms, rank 3 %d ms\n", A, B, C); CHECK(A < B && B < C); }
	{ Rig G; G.Dummy(); auto& F = G.S.Foes[0]; F.State = EFS::Intent; F.T = Cfg.Enemy.IntentTime - .1f; CHECK(!G.S.TellVisible(F)); G.R.SetRank(Stillness, 1); CHECK(G.S.TellVisible(F)); }
	{ Rig A, B; B.R.SetRank(Wind, 3); FInput I; I.Move = {1,0}; A.S.WaveT = B.S.WaveT = 99; float X = A.S.P.Pos.X; A.Go(I, 1); B.Go(I, 1); CHECK((B.S.P.Pos.X - X) > (A.S.P.Pos.X - X) * 1.14f); }
	{ Rig A, B; B.R.SetRank(Wind, 3); A.Dummy(260); B.Dummy(260); A.S.Foes[0].Pos.X += 40; B.S.Foes[0].Pos.X += 40; A.Go(Press(&FInput::bLight), .3f); B.Go(Press(&FInput::bLight), .3f); CHECK(A.Count[EEv::Hit] == 0 && B.Count[EEv::Hit] == 1); CHECK(B.S.P.Stamina > A.S.P.Stamina); }
	{ Rig G; G.R.SetRank(Fire, 1); G.Dummy(); float HP = G.S.Foes[0].HP; G.Go(Press(&FInput::bLight), 5); CHECK(std::fabs(HP - G.S.Foes[0].HP - 23 - 9) < .3f); }
	{ Rig G; G.R.SetRank(Fire, 2); G.Dummy(); FFoe O = G.S.Foes[0]; O.Id = 998; O.Pos = O.Pos + FV2{ 240, 0 }; G.S.Foes.push_back(O); G.Go(Press(&FInput::bHeavy), .6f); CHECK(G.Count[EEv::Burst] == 1 && G.S.Foes[1].HP < O.HP); }
	puts("-- Techniques");
	{ Rig G; G.R.SetRank(Wind, 2); G.Go(Press(&FInput::bGone), .1f); CHECK(G.Said.back() == "NoTechnique"); }
	{ Rig G; G.R.SetRank(Wind, 3); G.Dummy(); G.Swing(false); G.Go({}, .70f); float X = G.S.P.Pos.X; FInput I = Press(&FInput::bGone); I.Move = {1,0}; G.Go(I, .3f); CHECK(Hurt(G) == 0); CHECK(G.S.P.Pos.X > G.S.Foes[0].Pos.X && G.S.P.Pos.X - X > 550); G.Go(Press(&FInput::bGone), .1f); CHECK(G.Said.back() == "NotReady"); }
	{ Rig G; G.R.SetRank(Fire, 3); G.Dummy(); G.Go(Press(&FInput::bKindle), .6f); CHECK(G.S.P.KindleT > 7); CHECK(G.S.P.Magic == 70); float HP = G.S.Foes[0].HP; G.Go(Press(&FInput::bLight), .3f); CHECK(HP - G.S.Foes[0].HP > 27); CHECK(G.S.Foes[0].BurnRate == 12); }
	{ Rig G; G.R.SetRank(Stillness, 3); G.Dummy(); G.Go({}, 1.1f); CHECK(G.S.BreathReady()); G.Swing(false); G.Go(Press(&FInput::bParry), 1.2f); CHECK(Hurt(G) == 0 && G.Count[EEv::Parry] == 1); CHECK(!G.S.BreathReady() || G.S.P.StillT > 0); }
	{ Rig G; G.R.SetRank(Stillness, 3); G.Dummy(); G.Go({}, 1.1f); G.S.Foes[0].Pos = G.S.P.Pos + FV2{150,0}; G.S.P.Face = 0; float HP = G.S.Foes[0].HP; G.Go(Press(&FInput::bLight), .4f); printf("     breath strike dealt %.2f, player T %.2f state %d\n", HP - G.S.Foes[0].HP, G.S.P.T, int(G.S.P.State)); CHECK(std::fabs(HP - G.S.Foes[0].HP - 23 * 2.5f) < .2f); }
	{ Rig G; G.Dummy(); G.Go({}, 3); CHECK(!G.S.BreathReady()); }
	puts("-- Reave, death and ember");
	{ Rig G; G.Dummy(); G.S.P.HP = 50; G.Go(Press(&FInput::bMagic), 1); CHECK(G.S.P.HP > 60 && G.S.P.Magic == 50); G.Go(Press(&FInput::bMagic), 1); G.Go(Press(&FInput::bMagic), .1f); CHECK(G.Said.back() == "NoMagic"); }
	{ Rig G; G.R.SetRank(Fire, 2); G.Dummy(); G.S.P.HP = 1; G.Swing(false); G.Go({}, 1.2f); CHECK(G.S.P.State == EPS::Dead); G.Go({}, 3); CHECK(G.S.P.HP == 105 && G.R.Rank[Fire] == 2); }
	{ Rig G; G.S.P.HP = 5; G.S.P.Heals = 0; G.S.P.Pos = {Cfg.T.EmberX, Cfg.T.EmberY + 50}; G.Go(Press(&FInput::bUse)); CHECK(G.S.P.HP == 105 && G.S.P.Heals == 3); }
	puts("-- Mash test: 20 minutes of random keys");
	{ Rig G(3); G.R.SetRank(Fire, 3); G.R.SetRank(Wind, 3); G.R.SetRank(Stillness, 3); unsigned Rn = 9; bool Sane = true; for (int k = 0; k < 20 * 60 * 8; ++k) { auto B = [&](unsigned M) { Rn = Rn * 1664525u + 1013904223u; return (Rn >> 12) % M == 0; }; FInput I; I.Move = FV2::FromAngle(float(k % 63) * .1f) * (B(3) ? 0.f : 1.f); I.bSprint = B(2); I.bGuard = B(5); I.bLight = B(4); I.bHeavy = B(6); I.bRoll = B(8); I.bParry = B(8); I.bMagic = B(20); I.bHeal = B(40); I.bGone = B(12); I.bKindle = B(20); I.bLock = B(30); I.bUse = B(10); I.bSwap = B(10); G.Go(I, .125f); auto& P = G.S.P; if (!std::isfinite(P.Pos.X) || P.Pos.Len() > Cfg.T.ArenaRadius || P.HP < 0 || P.HP > 105.1f || P.Stamina < 0 || P.Magic < 0 || P.Heals < 0) Sane = false; } CHECK(Sane); printf("     kills %d, deaths %d\n", G.Count[EEv::FoeDied], G.Count[EEv::PlayerDied]); }
	puts("-- Styles, 6 fights of 4 minutes each (scripted player, not a human)");
	const char* Names[] = { "Stillness (parry)", "Wind (sprint)", "Fire (heavy)", "No principle" };
	for (int St = 0; St < 4; ++St) for (int Rk = 0; Rk <= (St < 3 ? 3 : 0); Rk += 3)
	{ float K = 0, Ta = 0, D = 0, A = 0, B = 0; int NA = 0, NB = 0; for (unsigned s = 1; s <= 6; ++s) { Result R = Play(St, s, 240, Rk, .06f); K += R.Clear; Ta += R.Taken; D += float(R.Deaths); if (R.T1 >= 0) { A += R.T1; ++NA; } if (R.T3 >= 0) { B += R.T3; ++NB; } }
	  printf("     %-18s start rank %d: %4.1f kills/min, %5.1f damage taken/min, %.1f deaths", Names[St], Rk, K / 6, Ta / 6, D / 6); if (!Rk && St < 3) printf(", rank 1 at %.0fs (%d/6), rank 3 at %.0fs (%d/6)", NA ? A / NA : -1, NA, NB ? B / NB : -1, NB); puts(""); }
	printf("\n%s (%d failed)\n", Fails ? "FAILED" : "ALL PASSED", Fails);
	return Fails != 0;
}
