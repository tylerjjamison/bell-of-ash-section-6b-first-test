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

	// A dodge, from 0 to 1. Way is 0 ahead, 1 left, 2 right, 3 back, and 4 crawls into Ossric. Each fighter has their own four, in EvoMotion.cpp.
	struct FDodgeCue { bool bOn = false, bMirror = false; std::string Class; int Way = 0; float K = 0; };
	void DodgePose(const FDodgeCue& Cue, bool bJointed, FPose& Pose);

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
