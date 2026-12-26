#include "EvoMotion.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace EvoScene
{
#include "EvoMotion.inl"
#include "EvoActs.inl"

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

	// ---------- Dodges ----------
	// One moment of a dodge. Angles are in degrees, and right-hand: a dodge to the left is the same one in a mirror.
	// Pitch below 0 tips forward, Roll above 0 tips to the right. Legs and Knees swing forward above 0. Hop is cm off the floor.
	struct FKey { float T, Pitch, Roll, Yaw, LegL, LegR, Spread, KneeL, KneeR, Neck, ArmYaw, ArmPitch, Hop, Size, Trail; };
	struct FDodgeAnim { const char* Class; int Way; std::vector<FKey> Keys; };
	static const std::vector<FDodgeAnim>& Dodges()
	{
		static const std::vector<FDodgeAnim> All =
		{
			// Everyone: down on hands and knees into the bell, then up on their feet under its heart. This one is not a dodge
			{ "Any", 4, {
				{ 0,	-34, 0, 0,		50, 30, 0,		-70, -80,	10,		20, 20,		0, 1, 10 },
				{ .2f,	-74, 7, 0,		98, 54, 6,		-90, -90,	46,		40, 78,		0, 1, 16 },
				{ .4f,	-76, -7, 0,		54, 98, 6,		-90, -90,	46,		10, 84,		0, 1, 16 },
				{ .6f,	-76, 7, 0,		98, 54, 6,		-90, -90,	46,		40, 78,		0, 1, 16 },
				{ .78f,	-34, 0, 0,		44, 20, 4,		-46, -40,	10,		10, 20,		0, 1, 14 },
				{ 1,	-3, 0, 0,		13, -9, 5,		-8, -4,		-12,	0, 0,		0, 1, 14 } } },
			// Everyone: the knees go first, then the rest. This one is not a dodge either
			{ "Any", 5, {
				{ 0,	12, 0, 0,		10, -20, 4,		-10, -20,	14,		20, 30,		0, 1, 0 },
				{ .22f,	-6, 0, 4,		30, 14, 6,		-78, -70,	-14,	10, -30,	0, 1, 4 },
				{ .42f,	-10, 3, 6,		22, 6, 8,		-108, -98,	-32,	10, -50,	0, 1, 4 },
				{ .6f,	-14, 6, 8,		20, 4, 8,		-108, -96,	-38,	14, -54,	0, 1, 0 },
				{ .84f,	-78, 12, 12,	4, -8, 10,		-30, -22,	-10,	30, 30,		0, 1, -10 },
				{ 1,	-88, 8, 12,		2, -10, 10,		-6, -4,		14,		36, 50,		0, 1, 0 } } },
			// Everyone, at a bell: a hand on the metal, then down beside it with one knee up
			{ "Any", 6, {
				{ 0,	0, 0, 0,		3, -3, 4,		-4, -4,		0,		0, 0,		0, 1, 8 },
				{ .3f,	-9, 0, 0,		16, -10, 6,		-14, -10,	8,		0, 10,		0, 1, 8 },
				{ .55f,	-7, 0, 0,		18, -12, 6,		-20, -12,	12,		0, 10,		0, 1, 6 },
				{ .8f,	-16, 0, 0,		74, 40, 10,		-96, -92,	14,		0, 6,		0, 1, 4 },
				{ 1,	4, 0, 0,		112, 82, 15,	-112, -64,	16,		0, 0,		0, 1, 2 } } },
			// The Unbroken: weight. He throws a shoulder at the floor and lets the armor carry him over.
			{ "Unbroken", 0, {
				{ 0,	-14, 0, 0,		24, -26, 0,		0, 0,		-10,	10, -8,		0, 1, 20 },
				{ .14f,	-62, 16, -10,	50, 8, 4,		-50, -30,	-50,	44, -28,	0, .97f, 46 },
				{ .34f,	-158, 26, -16,	98, 84, 6,		-100, -95,	-58,	64, -40,	0, .9f, 60 },
				{ .56f,	-262, 14, -8,	104, 92, 6,		-105, -100,	-52,	58, -34,	0, .9f, 50 },
				{ .76f,	-330, 4, 0,		62, 4, 4,		-70, -40,	-26,	30, -14,	0, .97f, 30 },
				{ 1,	-360, 0, 0,		6, -6, 0,		0, 0,		0,		0, 0,		0, 1, 8 } } },
			{ "Unbroken", 2, {
				{ 0,	-10, 8, 0,		8, -8, 8,		0, 0,		-6,		8, 0,		0, 1, 14 },
				{ .16f,	-24, 74, 0,		40, 30, 10,		-50, -40,	-24,	30, -20,	0, .97f, 26 },
				{ .4f,	-30, 190, 0,	84, 78, 8,		-95, -90,	-40,	56, -34,	0, .92f, 30 },
				{ .64f,	-26, 292, 0,	72, 60, 10,		-80, -70,	-30,	40, -24,	0, .94f, 24 },
				{ .84f,	-20, 346, 0,	30, -8, 14,		-30, -20,	-10,	14, -8,		0, 1, 14 },
				{ 1,	0, 360, 0,		0, 0, 0,		0, 0,		0,		0, 0,		0, 1, 6 } } },
			{ "Unbroken", 3, {
				{ 0,	-12, 0, 0,		10, -14, 0,		0, 0,		4,		-40, 26,	0, 1, 0 },
				{ .3f,	-20, 0, -14,	40, -20, 4,		-24, -30,	12,		-84, 54,	17, 1, -22 },
				{ .62f,	-16, 0, -16,	34, -34, 6,		-20, -36,	12,		-84, 50,	8, 1, -26 },
				{ .8f,	-24, 0, -12,	36, -40, 8,		-34, -20,	14,		-76, 44,	0, .97f, -8 },
				{ 1,	0, 0, 0,		0, 0, 0,		0, 0,		0,		0, 0,		0, 1, 4 } } },
			// Zenks: under it, over it, gone. He never puts his whole weight anywhere.
			{ "Zenks", 0, {
				{ 0,	-20, 0, 0,		34, -30, 0,		-10, -30,	0,		20, 0,		0, 1, 26 },
				{ .2f,	46, 8, -24,		36, 14, 6,		0, -70,		-34,	72, 20,		0, 1, 34 },
				{ .5f,	62, 10, -32,	28, 2, 8,		0, -84,		-46,	96, 28,		0, 1, 30 },
				{ .74f,	44, 6, -22,		30, 6, 6,		-10, -70,	-32,	66, 14,		0, 1, 26 },
				{ 1,	0, 0, 0,		6, -6, 0,		0, 0,		0,		0, 0,		0, 1, 16 } } },
			{ "Zenks", 2, {
				{ 0,	0, 10, 0,		0, 0, 14,		0, 0,		0,		20, -20,	0, 1, 16 },
				{ .22f,	-6, 86, 0,		0, 0, 44,		0, 0,		-10,	-40, 30,	6, 1, 24 },
				{ .5f,	-8, 184, 0,		0, 0, 56,		0, 0,		-14,	-60, 40,	12, 1, 34 },
				{ .76f,	-4, 282, 0,		0, 0, 40,		0, 0,		-6,		-30, 20,	6, 1, 24 },
				{ 1,	0, 360, 0,		0, 0, 0,		0, 0,		0,		0, 0,		0, 1, 10 } } },
			{ "Zenks", 3, {
				{ 0,	-14, 0, 0,		14, 14, 0,		-30, -30,	0,		10, 10,		0, 1, -6 },
				{ .24f,	72, 0, 0,		-20, -26, 2,	-20, -30,	34,		-20, 70,	20, 1, -30 },
				{ .5f,	182, 0, 0,		-14, 24, 2,		-6, -10,	30,		-10, 90,	10, 1, -36 },
				{ .76f,	286, 0, 0,		34, 52, 2,		-14, -14,	10,		10, 40,		8, 1, -20 },
				{ 1,	360, 0, 0,		0, 0, 0,		0, 0,		0,		0, 0,		0, 1, 4 } } },
			// The Religious Shrimp: it does not flee. It bows, turns aside like water, or snaps its tail and is elsewhere.
			{ "Shrimp", 0, {
				{ 0,	-10, 0, 0,		8, -8, 0,		0, 0,		-10,	0, 10,		0, 1, 20 },
				{ .22f,	-64, 0, 0,		50, 30, 4,		-60, -40,	24,		34, 74,		0, .98f, 40 },
				{ .55f,	-74, 0, 0,		56, 26, 4,		-66, -44,	34,		40, 86,		3, .97f, 46 },
				{ .8f,	-40, 0, 0,		36, 6, 2,		-40, -20,	14,		20, 44,		0, .99f, 26 },
				{ 1,	0, 0, 0,		0, 0, 0,		0, 0,		0,		0, 0,		0, 1, 8 } } },
			{ "Shrimp", 2, {
				{ 0,	0, 0, 0,		0, 0, 4,		0, 0,		0,		0, 0,		0, 1, 20 },
				{ .3f,	-8, 20, 118,	16, -14, 12,	-20, -20,	-4,		40, 30,		5, 1, 66 },
				{ .62f,	-8, 22, 254,	-12, 16, 14,	-20, -20,	-4,		50, 34,		6, 1, 72 },
				{ .86f,	-3, 8, 336,		6, -4, 6,		-8, -8,		0,		16, 10,		0, 1, 40 },
				{ 1,	0, 0, 360,		0, 0, 0,		0, 0,		0,		0, 0,		0, 1, 10 } } },
			{ "Shrimp", 3, {
				{ 0,	-20, 0, 0,		20, 20, 0,		-20, -20,	-20,	10, 0,		0, 1, 0 },
				{ .16f,	-58, 0, 0,		102, 96, 4,		-60, -60,	-56,	30, 30,		8, .96f, -30 },
				{ .44f,	-46, 0, 0,		112, 106, 6,	-20, -20,	-52,	38, 40,		34, .96f, -46 },
				{ .72f,	-20, 0, 0,		56, 40, 6,		-20, -20,	-16,	16, 18,		12, 1, -24 },
				{ 1,	0, 0, 0,		0, 0, 0,		0, 0,		0,		0, 0,		0, 1, 4 } } },
			// The Curseborn: a kid with quick hands who has jumped off every roof in the city.
			{ "Curseborn", 0, {
				{ 0,	-24, 0, 0,		50, -34, 0,		-40, -40,	0,		-10, 30,	0, 1, 14 },
				{ .2f,	-84, 0, 0,		-8, -20, 4,		-10, -20,	10,		-70, 96,	24, 1, 26 },
				{ .44f,	-190, 6, 0,		96, 90, 8,		-116, -110,	-46,	40, 50,		0, 1, 34 },
				{ .68f,	-296, 4, 0,		110, 96, 8,		-124, -116,	-40,	40, 40,		0, 1, 30 },
				{ .86f,	-344, 0, 0,		84, 0, 4,		-96, -60,	-12,	10, 10,		0, 1, 18 },
				{ 1,	-360, 0, 0,		10, -10, 0,		-14, -10,	0,		0, 0,		0, 1, 8 } } },
			{ "Curseborn", 2, {
				{ 0,	-8, 10, 0,		20, -20, 6,		-30, -30,	0,		0, 0,		0, 1, 10 },
				{ .24f,	-18, 88, 20,	40, -40, 26,	-10, -30,	0,		50, 20,		26, 1, 20 },
				{ .5f,	-14, 182, 34,	52, -52, 34,	-6, -20,	0,		70, 30,		40, 1, 26 },
				{ .76f,	-10, 280, 20,	30, -30, 22,	-20, -20,	0,		40, 10,		20, 1, 18 },
				{ 1,	0, 360, 0,		8, -8, 0,		-14, -14,	0,		0, 0,		0, 1, 8 } } },
			{ "Curseborn", 3, {
				{ 0,	6, 0, 0,		36, 36, 4,		-70, -70,	0,		-20, 60,	0, 1, -4 },
				{ .24f,	82, 0, 0,		84, 84, 8,		-100, -100,	-16,	20, 70,		44, 1, -20 },
				{ .5f,	196, 0, 0,		116, 116, 10,	-126, -126,	-34,	50, 40,		60, 1, -26 },
				{ .74f,	300, 0, 0,		70, 70, 6,		-70, -70,	-10,	20, 30,		32, 1, -16 },
				{ .88f,	350, 0, 0,		44, 26, 4,		-66, -60,	0,		10, 10,		0, 1, 0 },
				{ 1,	360, 0, 0,		0, 0, 0,		0, 0,		0,		0, 0,		0, 1, 4 } } },
		};
		return All;
	}
#include "EvoCastDodges.inl"
	static FKey KeyAt(const std::vector<FKey>& Keys, float T)
	{
		size_t B = 1; while (B + 1 < Keys.size() && Keys[B].T < T) ++B;
		const FKey& L = Keys[B - 1]; const FKey& H = Keys[B]; const FKey& LL = Keys[B > 1 ? B - 2 : 0]; const FKey& HH = Keys[std::min(Keys.size() - 1, B + 1)];
		const float D = H.T - L.T, K = Clamp01((T - L.T) / D), K2 = K * K, K3 = K2 * K;
		// A smooth curve through every key, so nothing stops and starts on the way round
		const auto Curve = [&](float FKey::* M) { const float M0 = B > 1 ? (H.*M - LL.*M) / (H.T - LL.T) * D : H.*M - L.*M, M1 = B + 1 < Keys.size() ? (HH.*M - L.*M) / (HH.T - L.T) * D : 0; return (2 * K3 - 3 * K2 + 1) * (L.*M) + (K3 - 2 * K2 + K) * M0 + (3 * K2 - 2 * K3) * (H.*M) + (K3 - K2) * M1; };
		FKey O{}; for (float FKey::* M : { &FKey::Pitch, &FKey::Roll, &FKey::Yaw, &FKey::LegL, &FKey::LegR, &FKey::Spread, &FKey::KneeL, &FKey::KneeR, &FKey::Neck, &FKey::ArmYaw, &FKey::ArmPitch, &FKey::Hop, &FKey::Size, &FKey::Trail }) O.*M = Curve(M);
		return O;
	}
	void DodgePose(const FDodgeCue& Cue, bool bJointed, FPose& Pose)
	{
		const int Way = Cue.Way == 1 ? 2 : Cue.Way; const FDodgeAnim* Anim = nullptr;
		for (const auto* All : { &Dodges(), &CastDodges() }) for (const FDodgeAnim& A : *All) if (A.Way == Way && (!Anim || Cue.Class == A.Class)) Anim = &A;
		FKey Q = KeyAt(Anim->Keys, Clamp01(Cue.K));
		if (Cue.Way == 1 || (Way != 2 && Cue.bMirror)) { Q.Roll *= -1; Q.Yaw *= -1; std::swap(Q.LegL, Q.LegR); std::swap(Q.KneeL, Q.KneeR); }
		Pose.bDodge = true; Pose.Run = 0; Pose.Lean = Pose.Spin = 0; Pose.Trail = Q.Trail; Pose.Neck = { Q.Neck, 0, 0 };
		Pose.SwingYaw += Q.ArmYaw; Pose.SwingPitch += Q.ArmPitch;
		Pose.Legs[0] = { Q.LegL, 0, Q.Spread }; Pose.Legs[1] = { Q.LegR, 0, -Q.Spread };

		Pose.Knees[0] = std::min(0.f, Q.KneeL); Pose.Knees[1] = std::min(0.f, Q.KneeR); Pose.Pull = 8;
		// The free arm balances the turn, tucks in a roll and reaches for the floor in a crawl
		const float Tuck = Clamp01((std::fabs(Q.KneeL) + std::fabs(Q.KneeR)) / 180);
		for (int I = 0; I < 3; ++I) { Pose.Offs[I] = { (Way == 4 ? 78 : 26 + 40 * Tuck) + float(I) * 8 + Q.ArmPitch * .25f, 0, (1 - Tuck) * 44 * (I == 2 ? -1.f : 1.f) }; Pose.Elbows[I] = Way == 4 ? 12 : 30 + 70 * Tuck; }
		if (Way == 6) { const float Touch = Clamp01(Cue.K / .3f) * (1 - Clamp01((Cue.K - .5f) / .25f)), Down = Clamp01((Cue.K - .5f) / .4f); for (int I = 0; I < 3; ++I) { Pose.Offs[I] = { 12 + 72 * Touch + 34 * Down, 0, 8 * (1 - Touch) }; Pose.Elbows[I] = 22 - 8 * Touch + 26 * Down; } }

		// Where the body reaches, to rest it on the floor whichever way up it is
		std::vector<FV3> Ends;
		if (bJointed)
		{
			const auto Way3 = [](float Deg, float Out) { const FV3 V = Rotate({ Deg, 0, Out }, { 0, 0, -1 }); return Unit(V); };
			FBody B; const float Curl = std::min(70.f, std::fabs(Q.Neck) + std::max(0.f, (Q.LegL + Q.LegR) * .2f)); const FV3 Spine3 = Unit(Rotate({ -Curl * .5f, 0, 0 }, { 0, 0, 1 }));
			B.Dir[D_Hips] = B.Dir[D_Shoulders] = { 0, 1, 0 }; B.Dir[D_Spine] = Spine3; B.Dir[D_HeadUp] = Unit(Rotate({ -Curl, 0, 0 }, { 0, 0, 1 })); B.Dir[D_Face] = Unit(Rotate({ -Curl, 0, 0 }, { 1, 0, 0 }));
			B.Dir[D_ThighL] = Way3(Q.LegL, Q.Spread); B.Dir[D_ThighR] = Way3(Q.LegR, -Q.Spread); B.Dir[D_ShinL] = Way3(Q.LegL + Q.KneeL, Q.Spread); B.Dir[D_ShinR] = Way3(Q.LegR + Q.KneeR, -Q.Spread);
			for (int I = 0; I < 2; ++I) { const float Side = I ? 1.f : -1.f, Up = Q.ArmPitch * (I ? 1.f : .85f); B.Dir[I ? D_UpperArmR : D_UpperArmL] = Unit(Rotate({ Up, 0, 0 }, { .15f, Side * (.4f + Q.Spread * .014f), -1 })); B.Dir[I ? D_ForearmR : D_ForearmL] = Unit(Rotate({ Up + 46, 0, 0 }, { .2f, Side * .1f, -1 })); }
			PlaceBody(B, Pose);
			const FPlace* J = Pose.Bones; Ends = { J[B_Head].Apply({ 0, 0, 30 }), J[B_Chest].Apply({ -14, 0, 0 }), J[B_Chest].Apply({ -13, 0, -22 }), J[B_Pelvis].Apply({ -13, 0, 0 }), J[B_Pelvis].Apply({ 0, 15, 0 }), J[B_Pelvis].Apply({ 0, -15, 0 }), J[B_ShinL].Apply({ 0, 0, Shin + Sole }), J[B_ShinR].Apply({ 0, 0, Shin + Sole }), J[B_ShinL].Apply({ 4, 0, 0 }), J[B_ShinR].Apply({ 4, 0, 0 }), J[B_UpperArmL].At, J[B_UpperArmR].At, J[B_ForearmL].Apply({ 0, 0, Forearm + 8 }), J[B_ForearmR].Apply({ 0, 0, Forearm + 8 }) };
		}
		else
		{
			const FV3 Neck{ 1, 0, 138 }; Ends = { Neck + Rotate(Pose.Neck, { 0, 0, 40 }), Neck + Rotate(Pose.Neck, { 16, 0, 20 }), Neck + Rotate(Pose.Neck, { -16, 0, 24 }), { 0, 34, 124 }, { 0, -34, 124 }, { -21, 0, 112 }, { 21, 0, 112 }, { -20, 0, 62 }, { 18, 0, 66 }, { 0, 24, 66 }, { 0, -24, 66 } };
			for (int I = 0; I < 2; ++I) { const FV3 Hip{ 0, I ? 11.f : -11.f, 73 }; const FV3 Joint = Hip + Rotate(Pose.Legs[I], { 0, 0, -KneeDrop }); Ends.push_back(Joint + Rotate(Pose.Legs[I], { 7, 0, 0 }));
				for (const FV3& Toe : { FV3{ 14, 0, -37 }, FV3{ -7, 0, -37 } }) Ends.push_back(Joint + Rotate(Pose.Legs[I], Rotate({ Pose.Knees[I], 0, 0 }, Toe))); }
		}
		FPlace& B = Pose.Body; B.Scale = std::max(.88f, Q.Size); B.Turn = { Q.Pitch, Q.Yaw, Q.Roll }; B.At = {};
		// Turn about the belly, not the feet
		const FV3 Middle = B.Apply({ 0, 0, 84 }); B.At = { -Middle.X, -Middle.Y, 0 };
		float Low = 1e9f; for (const FV3& E : Ends) Low = std::min(Low, B.Apply(E).Z);
		B.At.Z = Q.Hop - Low;
	}

	// ---------- Weapon arts ----------
	static float Between(float A, float B, float K) { return A + std::remainder(B - A, 360.f) * K; }
	static FTurn Between(FTurn A, FTurn B, float K) { return { Between(A.Pitch, B.Pitch, K), Between(A.Yaw, B.Yaw, K), Between(A.Roll, B.Roll, K) }; }
	static bool ActFrame(const FActCue& Cue, float (&Out)[ActChannels])
	{
		for (const auto& A : Acts)
		{
			if (Cue.Name != A.Name) continue;
			const float F = std::min(float(A.Count - 1), std::max(0.f, Cue.T * ActFps)); const int I = std::min(A.Count - 2, int(F)); const float K = F - float(I); const short* const L = ActFrames[A.First + I]; const short* const H = ActFrames[A.First + I + 1];
			for (int C = 0; C < ActChannels; ++C) { const bool bPlace = C < 3 || C == 19 || C > 37; Out[C] = bPlace ? (L[C] + (H[C] - L[C]) * K) * .1f : Between(L[C] * .1f, H[C] * .1f, K); }
			return true;
		}
		return false;
	}
	bool HasAct(const std::string& Name) { for (const auto& A : Acts) if (Name == A.Name) return true; return false; }
	void ActPose(const FActCue& Cue, FPose& P)
	{
		float V[ActChannels]; if (!ActFrame(Cue, V)) return;
		const float K = Smooth(Cue.Share); const auto Mix1 = [&](float& To, float Want) { To += (Want - To) * K; }; const auto Turn = [&](FTurn& To, const float* Q) { To = Between(To, { Q[0], Q[1], Q[2] }, K); };
		if (!P.bDodge) { P.Body = FPlace(); P.bDodge = true; }
		const FTurn Arm{ P.SwingPitch, P.SwingYaw, 0 }; P.bAct = true; P.Blade = Between(Arm, { V[20], V[21], V[22] }, K); P.Hips = Between(FTurn(), { V[35], V[36], V[37] }, K);
		Mix1(P.Body.At.X, V[0]); Mix1(P.Body.At.Y, V[1]); Mix1(P.Body.At.Z, V[2]); Mix1(P.Body.Scale, 1); Turn(P.Body.Turn, V + 3);
		for (int I = 0; I < 2; ++I) { Turn(P.Legs[I], V + 6 + I * 4); Mix1(P.Knees[I], V[9 + I * 4]); }
		Turn(P.Neck, V + 14); P.SwingYaw = Between(P.SwingYaw, V[17], K); P.SwingPitch = Between(P.SwingPitch, V[18], K); Mix1(P.Pull, V[19]);
		for (int I = 0; I < 3; ++I) { Turn(P.Offs[I], V + 23 + I * 4); Mix1(P.Elbows[I], V[26 + I * 4]); }
		Mix1(P.Trail, V[38]); P.Lean = P.Spin = 0; if (V[39] > 0) { P.Reach = V[39]; P.Fly = std::max(P.Fly * (1 - K), K * Clamp01(V[39] / 60)); }
	}
	bool ActBody(const FActCue& Cue, FBody& B, FPose& P)
	{
		float V[ActChannels]; if (!ActFrame(Cue, V)) return false;
		// The rig is a little shorter than this body, so what it stands on is stretched to match
		const float Tall = (Thigh + Shin + Sole) / HipHeight; const FTurn Trunk{ V[3], V[4], V[5] }, Hip{ V[35], V[36], V[37] }; const auto Out = [&](FV3 D) { return Unit(Rotate(Trunk, D)); };
		B.Dir[D_Shoulders] = Out({ 0, 1, 0 }); B.Dir[D_Hips] = Out(Rotate(Hip, { 0, 1, 0 })); B.Dir[D_Spine] = Out({ 0, 0, 1 }); const FTurn Neck{ V[14], V[15], V[16] }; B.Dir[D_HeadUp] = Out(Rotate(Neck, { 0, 0, 1 })); B.Dir[D_Face] = Out(Rotate(Neck, { 1, 0, 0 }));
		for (int I = 0; I < 2; ++I) { const FTurn Leg{ V[6 + I * 4], V[7 + I * 4], V[8 + I * 4] }; B.Dir[I ? D_ThighR : D_ThighL] = Out(Rotate(Leg, { 0, 0, -1 })); B.Dir[I ? D_ShinR : D_ShinL] = Out(Rotate(Leg, Rotate({ V[9 + I * 4], 0, 0 }, { 0, 0, -1 }))); }
		const FTurn Off{ V[23], V[24], V[25] }; B.Dir[D_UpperArmL] = Out(Rotate(Off, { 0, 0, -1 })); B.Dir[D_ForearmL] = Out(Rotate(Off, Rotate({ V[26], 0, 0 }, { 0, 0, -1 })));
		const FV3 Way = Rotate({ V[18], V[17], 0 }, { 1, 0, 0 }), Down{ -.35f, .55f, -1 }, Pole = Unit(Down - Way * Dot(Down, Way)); const float D = std::max(12.f, (UpperArm + Forearm) * .98f - V[19]), A = (UpperArm * UpperArm - Forearm * Forearm + D * D) / (2 * D);
		const FV3 Elbow = Way * A + Pole * std::sqrt(std::max(0.f, UpperArm * UpperArm - A * A)); B.Dir[D_UpperArmR] = Out(Elbow); B.Dir[D_ForearmR] = Out(Way * D - Elbow);
		const FV3 HipAt = (FV3{ V[0], V[1], V[2] } + Rotate(Trunk, { 0, 0, HipHeight })) * Tall; P.Body = FPlace(); P.Body.At = HipAt; P.Trail = V[38];
		P.SwingYaw = V[21]; P.SwingPitch = V[20]; P.Blade = Trunk; P.bAct = true; return true;
	}

	// ---------- Walking, running and standing to fight ----------
	float StepRate(const FGait& G, float Speed)
	{
		const float Run = Clamp01(Speed / 340), Swing = std::max(8.f, G.Stride * std::sqrt(std::max(.05f, Run))) / 57.29578f;
		return 6.28318f * G.Cadence / (4 * HipHeight * std::sin(Swing) * (1 + .35f * Run));
	}
	// Quick looks: held still, then somewhere else at once
	static float Dart(float Time, float Seed)
	{
		const float N = std::floor(Time * 1.4f), K = std::min(1.f, (Time * 1.4f - N) * 9), A = std::sin((N - 1) * 12.99f + Seed) * 43758.5f, B = std::sin(N * 12.99f + Seed) * 43758.5f;
		return ((A - std::floor(A)) * (1 - K) + (B - std::floor(B)) * K) * 2 - 1;
	}
	void GaitPose(const FGait& G, const FStance& S, FPose& Pose)
	{
		const float Run = std::sqrt(Clamp01(Pose.Run * 1.32f)), Go = Clamp01(Pose.Run * 1.6f), Fast = 1 + .22f * S.Sprint, Ahead = std::cos(S.Along), Across = std::sin(S.Along);
		const float Lean = Pose.Lean + G.Lean * Go * std::max(-.25f, Ahead) * (1 + .5f * S.Sprint) + G.Stoop * (1 - Go) * (S.Lunge == 0 ? 1.f : 0.f), Roll = G.Sway * Go * std::sin(Pose.Phase) + 7 * Go * Across, Yaw = S.Twist + G.Twist * Go * std::sin(Pose.Phase) * Ahead, Rad = 57.29578f;
		float Low = 1e9f, Hop = 0;
		for (int I = 0; I < 2; ++I)
		{
			// The leg swings through with a bent knee, reaches, takes the weight and pushes off
			const float Side = I ? 1.f : -1.f, A = Pose.Phase + (I ? 6.28318f * G.Phase : 0), Swing = std::sin(A) * G.Stride * Run * Fast, Fold = std::max(0.f, std::cos(A - .3f));
			float Thigh = Swing * Ahead + (Fold * G.Knee * .3f + 4) * Go, Knee = -(G.Knee * std::pow(Fold, 1.3f) + 11 * std::max(0.f, -std::cos(A)) + 7) * Go;
			const float Tilt = 4 * (1 - Go) + Across * Swing * Side * .85f;	// legs open sideways when they strafe
			// Standing ready: weight low, one foot ahead
			const float Still = 1 - Go, Deep = 9 + 26 * S.Crouch; Thigh += Still * (I ? -5 + Deep * .4f : 9 + Deep * .8f); Knee -= Still * Deep;
			if (S.Lunge > 0) { Thigh = Thigh * (1 - S.Lunge) + S.Lunge * (I ? -34.f : 52.f); Knee = Knee * (1 - S.Lunge) - S.Lunge * (I ? 12.f : 58.f); }
			else if (S.Lunge < 0) { const float K = -S.Lunge; Thigh = Thigh * (1 - K) + K * (I ? 6.f : 26.f); Knee = Knee * (1 - K) - K * (I ? 40.f : 20.f); }
			Knee = std::min(0.f, Knee);
			const FV3 Joint = Rotate({ Thigh, 0, 0 }, { 0, 0, -KneeDrop }), Heel = Joint + Rotate({ Thigh + Knee, 0, 0 }, { 0, 0, -KneeDrop - 1 }), Toe = Joint + Rotate({ Thigh + Knee, 0, 0 }, { 13, 0, -KneeDrop - 1 });
			Pose.Feet[I] = std::min(Heel.Z, Toe.Z) * std::cos(Tilt / Rad); Low = std::min(Low, Pose.Feet[I]); Hop += .5f * std::fabs(std::sin(A));
			Pose.Legs[I] = { Thigh - Lean, -Yaw * .8f, -Side * Tilt - Roll }; Pose.Knees[I] = Knee;
		}
		// Bodies turn about the hips. The lower foot stands on the floor, and a run leaves it for a moment
		FPlace& B = Pose.Body; B.Scale = 1; B.Turn = { Lean, Yaw, Roll }; const float Up = -Low + G.Bob * Go * Hop * 1.5f * Fast + std::sin(Pose.Time * G.Pace) * G.Breath * (1 - Go);
		B.At = FV3{ 0, 0, Up } - Rotate(B.Turn, FV3{ 0, 0, HipHeight }); Pose.bDodge = true;
		Pose.Neck = { -Lean * .75f + G.Head * Go, -Yaw * .8f + (std::sin(Pose.Time * .32f * G.Pace) * 4 * std::min(1.f, G.Breath) + Dart(Pose.Time, 0) * G.Twitch) * (1 - Go), -Roll * .8f + Dart(Pose.Time, 40) * G.Twitch * .5f * (1 - Go) };
		Pose.SwingYaw -= Yaw; Pose.SwingPitch += std::sin(Pose.Phase * 2) * G.Arm * .16f * Go * (S.Lunge == 0 ? 1.f : 0.f) - Lean * .35f; Pose.Pull = S.Pull;
		for (int I = 0; I < 3; ++I)
		{
			const float Side = I == 2 ? -1.f : 1.f, A = Pose.Phase + 6.28318f * G.Phase + float(I) * .5f + (I == 2 ? 3.14159f : 0), K = I ? S.OffShare * .45f : S.OffShare;
			const FTurn Free{ 6 + std::sin(A) * G.Arm * Go * Ahead + std::sin(Pose.Time * .77f * G.Pace + float(I) * (1 + G.Breath)) * 2.9f * G.Breath * (1 - Go) - Lean * .5f, 0, (9 + 5 * Go) * Side };
			Pose.Offs[I] = { Free.Pitch + (S.Off.Pitch - Free.Pitch) * K, Free.Yaw + (S.Off.Yaw * Side - Free.Yaw) * K, Free.Roll + (S.Off.Roll * Side - Free.Roll) * K };
			const float Bend = 16 + G.Elbow * Go; Pose.Elbows[I] = Bend + (S.Elbow - Bend) * K;
			if (I && S.bSecond) { const float Raise = S.Second > 0 ? S.Second : 0, Land = S.Second < 0 ? -S.Second : 0; Pose.Offs[I] = { 60 + 50 * Raise - 30 * Land, (I == 1 ? 1.f : -1.f) * (-62 * Raise + 58 * Land), 12 * Side }; Pose.Elbows[I] = 34 * Raise + 6; }
		}
	}

	void FMover::Step(FPose& Pose, const FCue& Cue, float Dt, const FBody* Act)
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
		if (Act) Want = *Act;
		Fade = std::min(1.f, Fade + Dt / (bBlow ? .06f : .14f));
		const float K = Smooth(Fade);
		for (int I = 0; I < NumDirs; ++I) Now.Dir[I] = K >= 1 ? Want.Dir[I] : Unit(Mix(From.Dir[I], Want.Dir[I], K));
		if (bBlow) Pose.Lean = 0;	// the performance leans by itself
		PlaceBody(Now, Pose);
		if (Act) { Pose.Body.At = { Pose.Body.At.X, Pose.Body.At.Y, std::max(0.f, Pose.Body.At.Z - Pose.Bones[B_Pelvis].At.Z) }; Pose.bDodge = true; }

		// The dart circles at their side, and flies out along the same sweep a sword would take
		const float ToThrow = !Cue.bRope ? 0.f : bBlow && Cue.T > Cue.WindUp + Cue.Active + Cue.Recover * .3f ? .1f : 1.f;
		Throw += (ToThrow - Throw) * (1 - std::exp(-(ToThrow > Throw ? 26.f : 9.f) * Dt)); Wide += ((bRoutine ? 1.f : 0.f) - Wide) * (1 - std::exp(-4 * Dt));
		Circle += Dt * 8.5f;
		const FPlace& Arm = Pose.Bones[B_ForearmR]; const FV3 Hand = Arm.Apply({ 0, 0, Forearm + 6 });
		const FV3 Side = FV3{ 14, 40, 92 } + FV3{ std::cos(Circle), .12f * std::sin(Circle * .5f), -std::sin(Circle) } * 46;
		const FV3 Front = FV3{ 34, 10, 118 } + FV3{ .2f * std::sin(Circle), std::cos(Circle), std::sin(Circle) } * 96;	// as filmed: great wheels in front of them
		const float Out = bBlow ? Smooth((Cue.T - Cue.WindUp * .5f) / (Cue.WindUp * .5f + Cue.Active * .4f)) : 1.f;
		const FV3 Flung = FV3{ 0, 8, 120 } + Rotate({ Pose.SwingPitch, Pose.SwingYaw, 0 }, { 95 + (std::max(100.f, Cue.Reach) - 95) * Out, 0, 0 });
		FV3 Next = Mix(Mix(Side, Front, Wide), Flung, Throw);
		// In an art it flies out from the hand, a little behind the turn
		if (Act) Next = Hand + Rotate(Pose.Blade, Rotate({ Pose.SwingPitch, Pose.SwingYaw, 0 }, { 60 + std::max(0.f, Cue.Reach - 60) * Smooth((Cue.T - Cue.WindUp * .6f) / .25f), 0, 0 }));
		Next.Z = std::max(5.f, Next.Z);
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
