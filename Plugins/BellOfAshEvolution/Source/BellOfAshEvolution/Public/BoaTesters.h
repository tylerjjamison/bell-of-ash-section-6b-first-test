#pragma once
// Playtesters with personalities. Each one plays through the same buttons a person has, sees each blow late,
// mistimes it a little, makes mistakes and gets better with every death. Habits come from DT_BoaTesters.
// Plain C++, so Tests/playtest can run thousands of fights, and the game can let you watch one.
#include "BoaRules.h"
#include <map>

#define BOA_TESTER(X) \
	X(Reaction) X(Timing) X(Miss) X(Learns) X(Nerve) X(Parry) X(Hush) X(HealAt) X(Magic) X(Shoot) X(Heavy) X(Chain) X(Reserve) X(Distance)

namespace Boa
{
	struct FPersona
	{
#define X(Name) double Name = 0;
		BOA_TESTER(X)
#undef X
	};
	struct FBlow { int Seen = 0, Hurt = 0, Blocked = 0, Parried = 0; double Damage = 0; };
	struct FNotes
	{
		std::map<std::string, FBlow> Blows;	// by strike, plus "Bell ring", "Fire" and "Thrown lamp"
		std::map<std::string, int> KilledBy;
		double DamageDone = 0, MagicDone = 0, TiredTime = 0, Time = 0;
		int Heals = 0, Rolls = 0, Hushes = 0;
		void Add(const FNotes& O);
	};
	class FTester
	{
	public:
		FPersona Who;
		FNotes Notes;
		int Deaths = 0;
		void Begin(const FPersona& InWho, unsigned Seed);
		void Play(FSim& S);		// before each Tick
		void Watch(FSim& S);	// after each Tick, before the events are cleared
	private:
		enum class EAnswer { None, Parry, Roll };
		unsigned Seed_ = 1;
		EAnswer Answer = EAnswer::None;
		double AnswerAt = 0, LetGoAt = 0, ThinkAt = 0, RollWay = 0, Side = 1, HealthWas = 0, BossWas = 0;
		int Swings = 0, SeenIndex = -1;
		double SeenT = 0;
		EBoss SeenState = EBoss::Idle;
		bool bHolding = false, bTryAgain = false;
		double TrueHit = 0, RingWobble = 0, RingBusy = 0, LastNow = 0;
		int Rings = 0, RingKey = -1;
		bool bTempted = false;
		bool bWary = false, bSlow = false;	// about to hit a raised guard
		bool Flee(FSim& S);		// out of fire, and from under a thrown lamp. True when it rolled
		std::string Now_;
		double Rand();
		double Wobble();		// bell curve around 0, about -2 to 2
		double Skill() const;	// 1 on the first try, falling with each death
		void Meet(FSim& S);
		bool WorthCasting(const FSim& S, double D) const;
		double NextRing(const FSim& S, double& FromX, double& FromY) const;	// seconds until a bell ring reaches the player
	};
}
