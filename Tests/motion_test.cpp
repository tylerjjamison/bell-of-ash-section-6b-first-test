// Checks the filmed fighter without Unreal: every joint, the timing of the blows and the rope.
// g++ -std=c++17 -I Plugins/BellOfAshEvolution/Source/BellOfAshEvolution/Public Tests/motion_test.cpp Plugins/BellOfAshEvolution/Source/BellOfAshEvolution/Private/Evo{Motion,Scene}.cpp -o motion_test && ./motion_test
#include "EvoMotion.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
using namespace EvoScene;
static int Fails = 0, Checks = 0;
static void Check(bool bOk, const char* What, const char* Where = "", float V = 0) { ++Checks; if (!bOk) { if (++Fails < 25) std::printf("FAILED: %s, %s %.2f\n", What, Where, V); } }
static float Len(FV3 V) { return std::sqrt(Dot(V, V)); }
static void Whole(const FPose& P, const char* Where)
{
	float Low = 1e9f;
	for (int I = 0; I < NumBones; ++I) { const FPlace& B = P.Bones[I]; Check(std::isfinite(B.At.X + B.At.Y + B.At.Z + B.Turn.Pitch + B.Turn.Yaw + B.Turn.Roll), "a bone is not a number", Where, float(I)); }
	for (int I : { B_ShinL, B_ShinR }) Low = std::min(Low, P.Bones[I].Apply({ 0, 0, 40 }).Z);
	Check(std::fabs(Low - 8) < .1f, "the standing foot is on the ground", Where, Low);
	Check(Len(P.Bones[B_ShinR].At - P.Bones[B_ThighR].Apply({ 0, 0, 43 })) < .1f && Len(P.Bones[B_ShinL].At - P.Bones[B_ThighL].Apply({ 0, 0, 43 })) < .1f, "knees hold together", Where);
	Check(Len(P.Bones[B_ForearmR].At - P.Bones[B_UpperArmR].Apply({ 0, 0, 28 })) < .1f, "elbow holds together", Where);
	const FV3 Hand = P.Bones[B_ForearmR].Apply({ 0, 0, 32 }), Dart = P.Bones[B_Dart].At;
	Check(Len(P.Bones[B_Rope].At - Hand) < .1f, "the rope starts in the hand", Where); Check(Dart.Z >= 4.9f, "the dart stays above the ground", Where, Dart.Z);
	float Near = 1e9f; for (int I = 0; I < NumRope; ++I) Near = std::min(Near, Len(P.Bones[B_Rope + I].Apply({ 0, 0, 9 }) - Dart));
	Check(Near < 11, "the rope ends at the dart", Where, Near);
}
// The Religious Shrimp runs on knees: whichever foot is down stays where it was put, and nothing goes through the floor
static FV3 InModel(const FModel& M, int I, const FPose& P, FV3 V) { for (; I >= 0; I = M.Nodes[size_t(I)].Parent) V = PoseNode(M.Nodes[size_t(I)], P).Apply(V); return V; }
static void ShrimpRuns()
{
	const FModel M = BuildHero("Shrimp"); int Feet[2] = { -1, -1 }, Tail = -1;
	for (size_t I = 0; I < M.Nodes.size(); ++I) { if (M.Nodes[I].Kind == ENode::Foot) Feet[M.Nodes[I].Index] = int(I); if (M.Nodes[I].Kind == ENode::Tail) Tail = int(I); }
	Check(Feet[0] >= 0 && Feet[1] >= 0, "the shrimp has ankles"); Check(Tail >= 0, "the shrimp's tail moves"); if (Feet[0] < 0 || Feet[1] < 0 || Tail < 0) return;
	for (const float Speed : { 350.f, 525.f })	// walking and sprinting, in cm a second
	{
		const int Steps = 360; const float Turn = 6.2831853f / Steps, Gone = Turn / .03f; FV3 Was[2]; int Planted = 0; float TailLow = 1e9f, TailHigh = -1e9f;
		for (int K = 0; K <= Steps; ++K)
		{
			FPose P; P.Phase = Turn * float(K); P.Run = std::min(1.f, Speed / 450); P.Lean = Speed > 400 ? -14.f : -5.f; P.Time = Gone * float(K) / Speed;
			for (int L = 0; L < 2; ++L)
			{
				float Low = 1e9f; for (const FPart& Q : M.Nodes[size_t(Feet[L])].Parts) for (const FV3& V : Q.Pos) Low = std::min(Low, InModel(M, Feet[L], P, V).Z);
				Check(Low > -2.5f, "a foot does not sink into the floor", "run", Low);
				const FV3 Ankle = InModel(M, Feet[L], P, {});
				if (K && Low < 1.5f && Ankle.Z < 5 && Was[L].Z < 5) { ++Planted; Check(std::fabs(Ankle.X - Was[L].X + Gone) < Gone * .25f, "a foot on the floor does not slide", "run", Ankle.X - Was[L].X + Gone); }
				Was[L] = Ankle;
			}
			const float Z = InModel(M, Tail, P, {}).Z; TailLow = std::min(TailLow, Z); TailHigh = std::max(TailHigh, Z);
		}
		Check(Planted > Steps / 5, "each stride puts a foot down", "run", float(Planted)); Check(TailHigh - TailLow > 5, "the tail follows the stride", "run", TailHigh - TailLow);
	}
	const FPose Still; for (int L : Feet) { const FV3 A = InModel(M, L, Still, {}); Check(std::fabs(A.Z - 4) < 1 && std::fabs(A.X) < 3, "standing still, both feet are under it", "rest", A.Z); }
}
int main()
{
	ShrimpRuns();
	const FModel M = BuildHero("Curseborn"); Check(M.bJointed, "the Curseborn has joints"); bool Has[NumBones] = {};
	for (const FNode& N : M.Nodes) if (N.Kind == ENode::Bone) { Check(N.Index >= 0 && N.Index < NumBones, "a real bone"); Has[N.Index] = true; }
	for (int I = 0; I < NumBones; ++I) Check(Has[I], "every bone has a shape", "", float(I));
	for (const char* C : { "Unbroken", "Zenks", "Shrimp" }) Check(!BuildHero(C).bJointed, "the other heroes keep their own motion");
	for (const char* Name : { "Idle", "Light1", "Light2", "Light3", "Heavy", "Cast", "Guard", "Drink", "Hurt", "Routine" })
	{
		const FClip* C = FindClip(Name); Check(C != nullptr, "the clip exists", Name); if (!C) continue;
		const bool bBlow = C->BlowTo > 0; FMover Mv; FCue Cue; Cue.Clip = Name; if (bBlow) { Cue.WindUp = .2f; Cue.Active = .1f; Cue.Recover = .3f; Cue.Reach = 200; Cue.bRope = true; }
		for (float T = 0; T < (bBlow ? .6f : Name[0] == 'R' ? 91.f : 4.f); T += 1 / 60.f) { FPose P; P.Time = T; P.SwingYaw = 60 - T * 200; Cue.T = T; Mv.Step(P, Cue, 1 / 60.f); Whole(P, Name); }
		if (bBlow) { Check(std::fabs(StrikeFrame(*C, .2f, .2f, .1f, .3f) - float(C->BlowFrom)) < .01f && std::fabs(StrikeFrame(*C, .3f, .2f, .1f, .3f) - float(C->BlowTo)) < .01f, "the filmed blow lands with the rules", Name); }
	}
	for (const char* Name : { "Light3", "Heavy" })	// a kick goes forward, and high
	{
		const FClip* C = FindClip(Name); float Far = -1e9f, High = 0;
		for (int I = C->BlowFrom; I <= C->BlowTo + 3; ++I) { FPose P; PlaceBody(ClipFrame(*C, float(I)), P); const FV3 F = P.Bones[B_ShinR].Apply({ 0, 0, 40 }); if (F.X > Far) Far = F.X; High = std::max(High, F.Z); }
		std::printf("%s: foot reaches %.0f ahead and %.0f up\n", Name, Far, High); Check(Far > 45, "the kick goes forward", Name, Far); Check(High > 80, "the kick is high", Name, High);
	}
	{	// every hero change, frame rate and pause
		FMover Mv; const char* Order[] = { "Idle", "Light1", "Light2", "Light3", "Heavy", "Hurt", "Cast", "Guard", "Idle", "Routine", "Drink", "Nothing" };
		for (float Dt : { 0.f, 1 / 144.f, 1 / 30.f, .25f }) for (const char* Name : Order) for (int I = 0; I < 5; ++I) { FPose P; P.Run = float(I) / 4; P.Phase = float(I); FCue Cue; Cue.Clip = Name; Cue.T = float(I) * Dt; Mv.Step(P, Cue, Dt); Whole(P, Name); }
	}
	std::printf("%d checks, %d failed\n", Checks, Fails); return Fails != 0;
}
