#include "EvoMotion.h"
#include <algorithm>
#include <cmath>

namespace EvoScene
{
#include "EvoMotion.inl"

	static constexpr float HipHalf = 9, Spine = 48, ShoulderHalf = 17.5f, UpperArm = 28, Forearm = 26, Thigh = 43, Shin = 40, Sole = 8, RopeStep = 9;
	static float Clamp01(float K) { return std::min(1.f, std::max(0.f, K)); }
	static float Smooth(float K) { K = Clamp01(K); return K * K * (3 - 2 * K); }
	static FV3 Mix(FV3 A, FV3 B, float K) { return A + (B - A) * K; }
	static float Length(FV3 V) { return std::sqrt(Dot(V, V)); }

	const FClip* FindClip(const std::string& Name)
	{
		for (const FClip& C : Clips) if (Name == C.Name) return &C;
		return nullptr;
	}
	FBody ClipFrame(const FClip& Clip, float Frame)
	{
		Frame = std::min(float(Clip.Count - 1), std::max(0.f, Frame));
		const int A = int(Frame), B = std::min(Clip.Count - 1, A + 1); const float K = Frame - float(A);
		FBody Out;
		for (int I = 0; I < NumDirs; ++I)
		{
			const signed char* L = Frames[Clip.First + A] + I * 3; const signed char* H = Frames[Clip.First + B] + I * 3;
			Out.Dir[I] = Unit(Mix({ float(L[0]), float(L[1]), float(L[2]) }, { float(H[0]), float(H[1]), float(H[2]) }, K));
		}
		return Out;
	}
	float StrikeFrame(const FClip& Clip, float T, float WindUp, float Active, float Recover)
	{
		const float A = float(Clip.BlowFrom), B = float(Clip.BlowTo), End = float(Clip.Count - 1);
		if (T < WindUp) return A * T / WindUp;
		if (T < WindUp + Active) return A + (B - A) * (T - WindUp) / Active;
		return B + (End - B) * Clamp01((T - WindUp - Active) / std::max(.01f, Recover));
	}

	// Unreal's pitch, yaw and roll from three axes. X is only a hint: Z keeps its direction exactly.
	static FPlace Bone(FV3 At, FV3 Z, FV3 Hint)
	{
		Z = Unit(Z); FV3 X = Hint - Z * Dot(Hint, Z);
		if (Dot(X, X) < 1e-5f) { const FV3 Other = std::fabs(Z.X) < .8f ? FV3{ 1, 0, 0 } : FV3{ 0, 1, 0 }; X = Other - Z * Dot(Other, Z); }
		X = Unit(X); const FV3 Y = Cross(Z, X); constexpr float Deg = 57.29578f;
		FPlace P; P.At = At;
		P.Turn.Pitch = std::asin(std::min(1.f, std::max(-1.f, X.Z))) * Deg; P.Turn.Yaw = std::atan2(X.Y, X.X) * Deg; P.Turn.Roll = std::atan2(-Y.Z, Z.Z) * Deg;
		return P;
	}
	void PlaceBody(const FBody& Body, FPose& Pose)
	{
		const FV3* D = Body.Dir;
		const FV3 KneeL = D[D_Hips] * -HipHalf + D[D_ThighL] * Thigh, KneeR = D[D_Hips] * HipHalf + D[D_ThighR] * Thigh;
		const FV3 FootL = KneeL + D[D_ShinL] * Shin, FootR = KneeR + D[D_ShinR] * Shin;
		const FV3 Hip{ 0, 0, Sole - std::min(FootL.Z, FootR.Z) };	// the lower foot stands on the ground
		const FV3 Chest = Hip + D[D_Spine] * Spine, PelvisX = Cross(D[D_Hips], D[D_Spine]), ChestX = Cross(D[D_Shoulders], D[D_Spine]);
		FPlace* Out = Pose.Bones;
		Out[B_Pelvis] = Bone(Hip, FV3{ 0, 0, 1 } + D[D_Spine] * .5f, PelvisX);
		Out[B_Chest] = Bone(Chest, D[D_Spine], ChestX);
		Out[B_Head] = Bone(Chest + D[D_Spine] * 7, D[D_Spine] * .6f + D[D_HeadUp] * .4f + FV3{ 0, 0, .5f }, D[D_Face] + ChestX * .35f);
		for (int I = 0; I < 2; ++I)
		{
			const float Side = I ? 1.f : -1.f; const FV3 Up = D[I ? D_UpperArmR : D_UpperArmL], Fore = D[I ? D_ForearmR : D_ForearmL], Leg = D[I ? D_ThighR : D_ThighL], Low = D[I ? D_ShinR : D_ShinL];
			const FV3 Shoulder = Chest + D[D_Shoulders] * (Side * ShoulderHalf), Knee = (Leg - Low) + PelvisX * .5f;
			Out[I ? B_UpperArmR : B_UpperArmL] = Bone(Shoulder, Up, Fore + ChestX * .3f);
			Out[I ? B_ForearmR : B_ForearmL] = Bone(Shoulder + Up * UpperArm, Fore, Up + ChestX * .3f);
			Out[I ? B_ThighR : B_ThighL] = Bone(Hip + D[D_Hips] * (Side * HipHalf), Leg, Knee);
			Out[I ? B_ShinR : B_ShinL] = Bone(Hip + (I ? KneeR : KneeL), Low, Knee);
		}
	}

	void FMover::Step(FPose& Pose, const FCue& Cue, float Dt)
	{
		const FClip* Clip = FindClip(Cue.Clip); if (!Clip) Clip = &Clips[0];
		const bool bBlow = Cue.WindUp > 0, bIdle = Clip == &Clips[0], bRoutine = std::string(Clip->Name) == "Routine";
		if (Playing != Clip->Name || Cue.T < LastT - .001f) { From = Now; Fade = bBegun ? 0.f : 1.f; Playing = Clip->Name; }
		LastT = Cue.T; bBegun = true;

		float Frame = Cue.T * float(Clip->Fps);
		if (bBlow) Frame = StrikeFrame(*Clip, Cue.T, Cue.WindUp, Cue.Active, Cue.Recover);
		else if (!bRoutine) { const float Last = float(Clip->Count - 1); Frame = std::fmod(Pose.Time * float(Clip->Fps) * .8f, 2 * Last); if (Frame > Last) Frame = 2 * Last - Frame; }	// there and back again
		FBody Want = ClipFrame(*Clip, Frame);
		if (bIdle && Pose.Run > 0)
		{
			for (int I = 0; I < 2; ++I)
			{
				const float A = Pose.Phase + (I ? 3.14159f : 0.f), Swing = std::sin(A) * .68f - .08f, Bend = .25f + .95f * std::max(0.f, std::cos(A));
				FV3& Leg = Want.Dir[I ? D_ThighR : D_ThighL]; FV3& Low = Want.Dir[I ? D_ShinR : D_ShinL];
				Leg = Unit(Mix(Leg, { std::sin(Swing), 0, -std::cos(Swing) }, Pose.Run)); Low = Unit(Mix(Low, { std::sin(Swing - Bend), 0, -std::cos(Swing - Bend) }, Pose.Run));
			}
			Want.Dir[D_Hips] = Unit(Mix(Want.Dir[D_Hips], { std::sin(Pose.Phase) * -.15f, 1, 0 }, Pose.Run));
		}
		Fade = std::min(1.f, Fade + Dt / (bBlow ? .06f : .14f));
		const float K = Smooth(Fade);
		for (int I = 0; I < NumDirs; ++I) Now.Dir[I] = K >= 1 ? Want.Dir[I] : Unit(Mix(From.Dir[I], Want.Dir[I], K));
		if (bBlow) Pose.Lean = 0;	// the performance leans by itself
		PlaceBody(Now, Pose);

		// The dart circles at their side, and flies out along the same sweep a sword would take
		const float ToThrow = !Cue.bRope ? 0.f : bBlow && Cue.T > Cue.WindUp + Cue.Active + Cue.Recover * .3f ? .1f : 1.f;
		Throw += (ToThrow - Throw) * (1 - std::exp(-(ToThrow > Throw ? 26.f : 9.f) * Dt)); Wide += ((bRoutine ? 1.f : 0.f) - Wide) * (1 - std::exp(-4 * Dt));
		Circle += Dt * 8.5f;
		const FPlace& Arm = Pose.Bones[B_ForearmR]; const FV3 Hand = Arm.Apply({ 0, 0, Forearm + 6 });
		const FV3 Side = FV3{ 14, 40, 92 } + FV3{ std::cos(Circle), .12f * std::sin(Circle * .5f), -std::sin(Circle) } * 46;
		const FV3 Front = FV3{ 34, 10, 118 } + FV3{ .2f * std::sin(Circle), std::cos(Circle), std::sin(Circle) } * 96;	// as filmed: great wheels in front of them
		const float Out = bBlow ? Smooth((Cue.T - Cue.WindUp * .5f) / (Cue.WindUp * .5f + Cue.Active * .4f)) : 1.f;
		const FV3 Flung = FV3{ 0, 8, 120 } + Rotate({ Pose.SwingPitch, Pose.SwingYaw, 0 }, { 95 + (std::max(100.f, Cue.Reach) - 95) * Out, 0, 0 });
		FV3 Next = Mix(Mix(Side, Front, Wide), Flung, Throw); Next.Z = std::max(5.f, Next.Z);
		if (Dt > 0) { const FV3 Way = (Next - Tip) * (1 / Dt); Bow = Mix(Bow, Way * -.012f + FV3{ 0, 0, -5 }, 1 - std::exp(-18 * Dt)); }
		Tip = Next;

		// A rope a little longer than the gap it crosses, bowed by the wind of its own speed. What is not paid out stays wound in the sleeve.
		const FV3 Gap = Tip - Hand; const float Straight = Length(Gap), Long = std::min(float(NumRope) * RopeStep, Straight * 1.05f + 3);
		const FV3 Along = Unit(Gap); FV3 Off = Bow - Along * Dot(Bow, Along); Off = Unit(Off + FV3{ 0, 0, -.01f });
		const auto At = [&](float U, float H) { const FV3 Mid = Hand + Gap * .5f + Off * H; return Hand * ((1 - U) * (1 - U)) + Mid * (2 * U * (1 - U)) + Tip * (U * U); };
		float Low = 0, High = 160;
		for (int I = 0; I < 9; ++I) { const float H = (Low + High) * .5f; float Sum = 0; FV3 Last = Hand; for (int J = 1; J <= 10; ++J) { const FV3 V = At(float(J) / 10, H); Sum += Length(V - Last); Last = V; } (Sum < Long ? Low : High) = H; }
		FV3 Last = Hand; float U = 0; FV3 Way = Along;
		for (int I = 0; I < NumRope; ++I)
		{
			FPlace& Piece = Pose.Bones[B_Rope + I];
			if (U >= 1) { Piece = Arm; Piece.At = Arm.Apply({ 0, 0, 8 }); continue; }
			FV3 To = Last; while (U < 1 && Length(To - Last) < RopeStep) { U += .008f; To = At(std::min(U, 1.f), Low); }
			if (U < 1 || Length(To - Last) > 1) Way = Unit(To - Last);
			Piece = Bone(Last, Way, { 0, 0, 1 }); Last = Last + Way * RopeStep;
		}
		Pose.Bones[B_Dart] = Bone(Tip, Way, { std::cos(Circle * 2), std::sin(Circle * 2), .3f });
	}
}
