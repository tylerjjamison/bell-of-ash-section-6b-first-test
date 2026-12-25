#pragma once
// Plays a filmed performance on a jointed fighter and swings the rope dart in their hand. Plain C++, no Unreal types.
// The movements are in Private/EvoMotion.inl. Tools/Motion makes that file from a video.
#include "EvoScene.h"

namespace EvoScene
{
	// Which way each part of the body points, in the fighter's own space
	enum EDir { D_Hips, D_Spine, D_Shoulders, D_HeadUp, D_Face, D_UpperArmL, D_ForearmL, D_UpperArmR, D_ForearmR, D_ThighL, D_ShinL, D_ThighR, D_ShinR, NumDirs };
	struct FBody { FV3 Dir[NumDirs]; };
	struct FClip { const char* Name; int First, Count, Fps, BlowFrom, BlowTo; };

	const FClip* FindClip(const std::string& Name);
	FBody ClipFrame(const FClip& Clip, float Frame);
	// The filmed blow is stretched to fit the move, so it lands exactly when the rules say it does
	float StrikeFrame(const FClip& Clip, float T, float WindUp, float Active, float Recover);
	void PlaceBody(const FBody& Body, FPose& Pose);

	// A dodge, from 0 to 1. Way is 0 ahead, 1 left, 2 right, 3 back, 4 crawls into Ossric and 5 is a death. Each fighter has their own four, in EvoMotion.cpp.
	struct FDodgeCue { bool bOn = false, bMirror = false; std::string Class; int Way = 0; float K = 0; };
	void DodgePose(const FDodgeCue& Cue, bool bJointed, FPose& Pose);

	// How one fighter walks and runs, from DT_BoaGaits, and how they stand to fight
	struct FGait { float Stride = 30, Knee = 60, Bob = 3, Sway = 4, Twist = 7, Lean = -8, Arm = 24, Elbow = 40, Cadence = 1, Phase = .5f, Head = 0; };
	struct FStance
	{
		bool bOn = false;				// off, the old walk is used
		float Along = 0;				// which way they move against the way they face, in radians
		float Sprint = 0, Crouch = 0;	// 0 to 1
		float Lunge = 0;				// above 0 the front knee bends into a blow, below 0 they load the back leg
		float Twist = 0, Pull = 9;		// degrees the shoulders turn, and how bent the weapon arm is
		FTurn Off; float Elbow = 25, OffShare = 0;	// where the free hand is wanted, and how much of it
		float Second = 0;				// a lower pair of arms repeats the blow: 1 raised, 0 to -1 landing
		bool bSecond = false;
	};
	float StepRate(const FGait& G, float Speed);	// radians of stride for each cm, so feet do not slide
	void GaitPose(const FGait& G, const FStance& S, FPose& Pose);

	// What the fighter is doing now. WindUp above 0 makes it a blow.
	struct FCue { const char* Clip = "Idle"; float T = 0, WindUp = 0, Active = 0, Recover = 0, Reach = 0; bool bRope = false; };

	struct FMover
	{
		void Step(FPose& Pose, const FCue& Cue, float Dt);

	private:
		FBody Now, From;
		std::string Playing;
		float LastT = 0, Fade = 1, Circle = 0, Throw = 0, Wide = 0;
		FV3 Tip, Bow;
		bool bBegun = false;
	};
}
