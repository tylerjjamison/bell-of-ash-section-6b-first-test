#include "EvoScene.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <tuple>

namespace EvoScene
{
	static constexpr float Tau = 6.2831853f;
	static float ToRad(float Deg) { return Deg * Tau / 360.f; }
	static float Hash(float N) { const float V = std::sin(N * 127.1f + 11.7f) * 43758.547f; return V - std::floor(V); }

	const char* SlotName(int Slot)
	{
		static const char* const All[] = {
#define X(Name) #Name,
			EVO_PALETTE(X)
#undef X
		};
		return All[Slot];
	}
	bool FLook::Set(const std::string& Key, float Value)
	{
#define X(Name) if (Key == #Name) { Name = Value; return true; }
		EVO_LOOK(X)
#undef X
		return false;
	}
	std::vector<std::string> FLook::Names()
	{
		std::vector<std::string> Out;
#define X(Name) Out.push_back(#Name);
		EVO_LOOK(X)
#undef X
		return Out;
	}

	float Dot(FV3 A, FV3 B) { return A.X * B.X + A.Y * B.Y + A.Z * B.Z; }
	FV3 Cross(FV3 A, FV3 B) { return { A.Y * B.Z - A.Z * B.Y, A.Z * B.X - A.X * B.Z, A.X * B.Y - A.Y * B.X }; }
	FV3 Unit(FV3 A) { const float L = std::sqrt(Dot(A, A)); return L > 1e-6f ? A * (1 / L) : FV3{ 0, 0, 1 }; }
	FV3 Rotate(FTurn R, FV3 V)
	{
		const float SP = std::sin(ToRad(R.Pitch)), CP = std::cos(ToRad(R.Pitch)), SY = std::sin(ToRad(R.Yaw)), CY = std::cos(ToRad(R.Yaw)),
			SR = std::sin(ToRad(R.Roll)), CR = std::cos(ToRad(R.Roll));
		return FV3{ CP * CY, CP * SY, SP } * V.X + FV3{ SR * SP * CY - CR * SY, SR * SP * SY + CR * CY, -SR * CP } * V.Y
			+ FV3{ -(CR * SP * CY + SR * SY), CY * SR - CR * SP * SY, CR * CP } * V.Z;
	}

	// ---------- Building blocks ----------
	void FPart::Tri(FV3 A, FV3 B, FV3 C, FV3 Outward)
	{
		FV3 N = Cross(B - A, C - A);
		if (Dot(N, N) < 1e-8f) return;
		N = Unit(N);
		if (Dot(N, Outward) > 0) std::swap(B, C); else N = N * -1.f;	// Unreal's front faces run the other way round
		const int First = int(Pos.size());
		for (FV3 V : { A, B, C }) { Pos.push_back(V); Normal.push_back(N); }
		for (int I = 0; I < 3; ++I) Tris.push_back(First + I);
	}
	void FPart::Face(const std::vector<FV3>& Loop, FV3 Outward)
	{
		for (size_t I = 2; I < Loop.size(); ++I) Tri(Loop[0], Loop[I - 1], Loop[I], Outward);
	}
	void FPart::Prism(const FPlace& P, int Sides, float X0, float Y0, float X1, float Y1, float Height, float Spin)
	{
		std::vector<FV3> Low, High;
		for (int I = 0; I < Sides; ++I)
		{
			const float A = Tau * (float(I) + .5f) / float(Sides) + ToRad(Spin);
			Low.push_back(P.Apply({ std::cos(A) * X0, std::sin(A) * Y0, 0 }));
			High.push_back(P.Apply({ std::cos(A) * X1, std::sin(A) * Y1, Height }));
		}
		const FV3 Mid = P.Apply({ 0, 0, Height * .5f });
		for (int I = 0; I < Sides; ++I)
		{
			const int J = (I + 1) % Sides;
			const FV3 Out = (Low[I] + Low[J] + High[I] + High[J]) * .25f - Mid;
			Tri(Low[I], Low[J], High[J], Out); Tri(Low[I], High[J], High[I], Out);
		}
		Face(Low, Low[0] * 0.f + (P.Apply({}) - Mid)); Face(High, P.Apply({ 0, 0, Height }) - Mid);
	}
	void FPart::Box(const FPlace& P, FV3 Size, float TopScale)
	{
		const float K = 1.41421356f * .5f;
		Prism(P, 4, Size.X * K, Size.Y * K, Size.X * K * TopScale, Size.Y * K * TopScale, Size.Z);
	}
	void FPart::Gem(FV3 At, FV3 Half, FTurn Turn)
	{
		const FPlace P{ At, Turn, 1 };
		const FV3 V[6] = { P.Apply({ Half.X, 0, 0 }), P.Apply({ 0, Half.Y, 0 }), P.Apply({ -Half.X, 0, 0 }), P.Apply({ 0, -Half.Y, 0 }), P.Apply({ 0, 0, Half.Z }), P.Apply({ 0, 0, -Half.Z }) };
		for (int I = 0; I < 4; ++I) for (int E = 4; E < 6; ++E) { const FV3 B = V[(I + 1) % 4]; Tri(V[I], B, V[E], (V[I] + B + V[E]) * (1.f / 3) - At); }
	}
	void FPart::Sheet(const std::vector<FV3>& Loop)
	{
		const FV3 N = Cross(Loop[1] - Loop[0], Loop[2] - Loop[0]);
		Face(Loop, N); Face(Loop, N * -1.f);
	}
	void FPart::Ring(FV3 C, float Inner, float Outer, float From, float To, int Segments)
	{
		for (int I = 0; I < Segments; ++I)
		{
			const float A = From + (To - From) * float(I) / float(Segments), B = From + (To - From) * float(I + 1) / float(Segments);
			const FV3 DA{ std::cos(A), std::sin(A), 0 }, DB{ std::cos(B), std::sin(B), 0 };
			Face({ C + DA * Inner, C + DA * Outer, C + DB * Outer, C + DB * Inner }, { 0, 0, 1 });
		}
	}
	void FPart::Ribbon(FV3 A0, FV3 A1, FV3 B0, FV3 B1)
	{
		const FV3 N = Cross(A1 - A0, B1 - A0);
		Face({ A0, A1, B1, B0 }, N); Face({ A0, A1, B1, B0 }, N * -1.f);
	}

	static FNode& Node(FModel& M, ENode Kind, int Parent, FV3 Pivot, int Index = 0, FTurn Rest = {})
	{
		M.Nodes.emplace_back();
		FNode& N = M.Nodes.back();
		N.Kind = Kind; N.Parent = Parent; N.Pivot = Pivot; N.Index = Index; N.Rest = Rest;
		return N;
	}
	static FPlace Put(float X, float Y, float Z, float Pitch = 0, float Yaw = 0, float Roll = 0) { return { { X, Y, Z }, { Pitch, Yaw, Roll }, 1 }; }
	// A torn strip of cloth hanging from the origin
	static void Rag(FPart& P, float Width, float Length, float Seed)
	{
		const float W = Width * .5f, T1 = Length * (.82f + .18f * Hash(Seed)), T2 = Length * (.7f + .3f * Hash(Seed + 3));
		P.Sheet({ { 0, -W, 0 }, { 0, W, 0 }, { -5, W * 1.15f, -Length * .5f }, { -5, -W * 1.15f, -Length * .5f } });
		P.Sheet({ { -5, -W * 1.15f, -Length * .5f }, { -5, W * 1.15f, -Length * .5f }, { -2, W * .9f, -T2 }, { -4, W * .2f, -T1 * .8f }, { -2, -W * .3f, -T1 }, { -3, -W * .95f, -T2 * .85f } });
	}

	// ---------- Motion ----------
	FPlace PoseNode(const FNode& N, const FPose& P)
	{
		FPlace O; O.At = N.Pivot; O.Turn = N.Rest;
		const float I = float(N.Index);
		switch (N.Kind)
		{
		case ENode::Fixed:
			if (N.Parent < 0 && N.Index == 1)	// a fighter's body
			{
				if (P.bDodge) { O = P.Body; O.Scale *= P.Tall; O.At = O.At * P.Tall; break; }
				O.Turn = { P.Lean + P.Spin, 0, 0 };
				if (P.Spin != 0) { O.Scale = .55f; O.At = FV3{ 0, 0, 50 } - Rotate(O.Turn, FV3{ 0, 0, 50 }); }
				else O.At.Z += std::fabs(std::sin(P.Phase)) * 5 * P.Run + std::sin(P.Time * 2.2f) * .8f * (1 - P.Run);
				O.Scale *= P.Tall; O.At = O.At * P.Tall;
			}
			break;
		case ENode::Head: if (P.bDodge) { O.Turn = { O.Turn.Pitch + P.Neck.Pitch, P.Neck.Yaw, P.Neck.Roll }; break; } O.Turn.Pitch -= P.Lean * .6f; O.Turn.Yaw += std::sin(P.Time * .7f) * 4 * (1 - P.Run) - P.Sway; break;
		case ENode::Shin: O.Turn = { P.Knees[N.Index ? 1 : 0], 0, 0 }; break;
		case ENode::Leg: if (P.bDodge) { O.Turn = P.Legs[N.Index ? 1 : 0]; break; } O.Turn.Pitch += std::sin(P.Phase + (N.Index ? Tau * .5f : 0)) * 38 * P.Run - P.Lean * .7f; break;
		case ENode::Strip:	// cloth lags behind movement and ripples; positive trail lifts it backward
			O.Turn.Pitch -= P.Trail * (.75f + .25f * Hash(I)) + std::sin(P.Time * (2.1f + 5 * P.Run) + I * 1.3f) * (2.5f + 6 * P.Run);
			O.Turn.Roll += std::sin(P.Time * 1.7f + I * 2.1f) * 3;
			break;
		case ENode::Arm:	// the sword arm, the arm that raises Vesna's lamp, and the lamp itself, which always hangs straight
			if (N.Index == 1) O.Turn.Pitch = P.Reach; else if (N.Index == 2) O.Turn.Pitch = -P.Reach; else
			{
				O.Turn = { P.SwingPitch, P.SwingYaw, 0 };
				if (P.bAct) { O.At = O.At + Rotate(O.Turn, FV3{ N.Long - P.Pull, 0, 0 }) - Rotate(P.Blade, FV3{ N.Long, 0, 0 }); O.Turn = P.Blade; }
				else if (P.Pull > 0) O.At = O.At - Rotate(O.Turn, FV3{ P.Pull, 0, 0 });
			}
			break;
		case ENode::Sleeve:
		{
			// Two bones from the shoulder to the hand, with the elbow hanging down and out
			const FV3 Way = Rotate({ P.SwingPitch, P.SwingYaw, 0 }, { 1, 0, 0 }), Down = FV3{ -.35f, .55f, -1 }; const float D = N.Long - P.Pull, Half = N.Long * .5f;
			const FV3 Pole = Unit(Down - Way * Dot(Down, Way)), Joint = Way * (D * .5f) + Pole * std::sqrt(std::max(0.f, Half * Half - D * D * .25f)), Along = Unit(N.Index ? Way * D - Joint : Joint);
			if (N.Index) O.At = O.At + Joint;
			O.Turn = { std::asin(std::min(1.f, std::max(-1.f, Along.Z))) * 57.29578f, std::atan2(Along.Y, Along.X) * 57.29578f, 0 };
			break;
		}
		case ENode::Off: { const FTurn& T = P.Offs[std::min(2, N.Index)]; O.Turn = { T.Pitch + N.Rest.Pitch, T.Yaw + N.Rest.Yaw, T.Roll + N.Rest.Roll }; break; }
		case ENode::Elbow: O.Turn = { P.Elbows[std::min(2, N.Index)], 0, 0 }; break;
		case ENode::Tail: O.Turn.Pitch -= P.Trail * .3f; O.Turn.Yaw += std::sin(P.Phase - I * .9f) * 13 * P.Run + std::sin(P.Time * 1.6f - I * .8f) * 6; O.Turn.Pitch += std::sin(P.Time * 1.1f - I) * 3; break;
		case ENode::Fly:
		{
			// It keeps to its own side of him until he points, then goes where he points
			const float K = P.Fly * P.Fly * (3 - 2 * P.Fly); const FTurn Aim{ P.SwingPitch, P.SwingYaw, 0 };
			const FV3 Home = N.Pivot + FV3{ std::sin(P.Time * .8f) * 3, std::sin(P.Time * 1.3f) * 3, std::sin(P.Time * 1.9f) * 4 }, Out = FV3{ 0, 4, 112 } + Rotate(Aim, { 34 + P.Reach * K, 0, 0 });
			O.At = Home + (Out - Home) * K;
			const FV3 A = Unit(Rotate(N.Rest, { 1, 0, 0 }) * (1 - K) + Rotate(Aim, { 1, 0, 0 }) * K + FV3{ 0, 0, .0001f });
			O.Turn = { std::asin(std::min(1.f, std::max(-1.f, A.Z))) * 57.29578f, std::atan2(A.Y, A.X) * 57.29578f, std::sin(P.Time * 1.1f) * 14 * (1 - K) };
			break;
		}
		case ENode::Shard:
			O.At = O.At + FV3{ 0, std::sin(P.Time * 3 + I * 1.9f) * 1.6f, std::cos(P.Time * 2.4f + I * 1.3f) * 1.6f };
			O.Turn.Roll += std::sin(P.Time * 1.6f + I) * 12;
			break;
		case ENode::Banner: O.Turn.Pitch += P.Trail * std::sin(P.Time * 1.1f + I * 1.7f) + P.Trail * .4f * std::sin(P.Time * 2.7f + I); break;
		case ENode::Link: O.At = { P.Reach * I / 8, 0, 0 }; if (N.Index == 8) O.Turn.Pitch -= P.SwingPitch; break;	// a chain, with the bell at its end
		case ENode::Grip: O.Turn = { P.Grip, 0, P.GripRoll }; if (P.bBare) O.Scale = .001f; break;	// an empty hand
		case ENode::Halo: O.Turn.Roll += P.Time * 16; break;
		case ENode::Belly: O.Scale = .92f + .13f * P.Full + .012f * std::sin(P.Time * (2 + 4 * P.Full)); break;	// empty, it lies inside his skin
		case ENode::Bone: O = P.Bones[N.Index]; break;
		case ENode::Gate: if (N.Index > 1) O.Turn.Pitch += P.Ring; else if (N.Index) O.Turn.Pitch += P.Sway; else O.At.Z += P.Reach; break;	// 0 the iron gate, which lifts, 1 the great bell, which swings, 2 the small ones you rest at
		case ENode::BigBell: O.Turn.Pitch += std::sin(P.Time * .8f) * P.Trail * .5f; break;
		}
		return O;
	}

	// ---------- Turning one-piece limbs into jointed ones ----------
	static void Pour(FPart& From, FPart& To, const std::vector<char>& Take, FV3 Origin, FV3 Along)
	{
		// Along is where the limb points as modelled. It is turned to hang straight down from Origin
		const FV3 D = Unit(Along), Z = D * -1.f; FV3 Y = Cross(Z, { 1, 0, 0 }); if (Dot(Y, Y) < .001f) Y = { 0, 1, 0 }; Y = Unit(Y); const FV3 X = Cross(Y, Z); FPart Left;
		const auto Local = [&](FV3 V) { return FV3{ Dot(V, X), Dot(V, Y), Dot(V, Z) }; };
		for (size_t T = 0; T + 2 < From.Tris.size(); T += 3)
		{
			const bool bTake = Take[T / 3] != 0; FPart& Q = bTake ? To : Left;
			for (int K = 0; K < 3; ++K) { const size_t I = size_t(From.Tris[T + size_t(K)]); Q.Tris.push_back(int(Q.Pos.size())); Q.Pos.push_back(bTake ? Local(From.Pos[I] - Origin) : From.Pos[I]); Q.Normal.push_back(bTake ? Local(From.Normal[I]) : From.Normal[I]); }
		}
		From = Left;
	}
	// Which separate piece each triangle belongs to, and the middle of that piece
	static std::vector<FV3> Middles(const FPart& P)
	{
		std::vector<int> Root(P.Pos.size()); for (size_t I = 0; I < Root.size(); ++I) Root[I] = int(I);
		const auto Find = [&](int I) { while (Root[size_t(I)] != I) I = Root[size_t(I)] = Root[size_t(Root[size_t(I)])]; return I; };
		for (size_t A = 0; A < P.Pos.size(); ++A) for (size_t B = 0; B < A; ++B) { const FV3 D = P.Pos[A] - P.Pos[B]; if (Dot(D, D) < .0004f) { Root[size_t(Find(int(A)))] = Find(int(B)); break; } }
		for (size_t T = 0; T + 2 < P.Tris.size(); T += 3) for (int K = 1; K < 3; ++K) Root[size_t(Find(P.Tris[T]))] = Find(P.Tris[T + size_t(K)]);
		std::vector<FV3> Low(P.Pos.size(), FV3{ 1e9f, 1e9f, 1e9f }), High(P.Pos.size(), FV3{ -1e9f, -1e9f, -1e9f }), Out;
		for (size_t I = 0; I < P.Pos.size(); ++I) { const size_t R = size_t(Find(int(I))); const FV3 V = P.Pos[I]; Low[R] = { std::min(Low[R].X, V.X), std::min(Low[R].Y, V.Y), std::min(Low[R].Z, V.Z) }; High[R] = { std::max(High[R].X, V.X), std::max(High[R].Y, V.Y), std::max(High[R].Z, V.Z) }; }
		for (size_t T = 0; T + 2 < P.Tris.size(); T += 3) { const size_t R = size_t(Find(P.Tris[T])); Out.push_back((Low[R] + High[R]) * .5f); }
		return Out;
	}
	static void SplitKnees(FModel& M)
	{
		const size_t Count = M.Nodes.size(); M.bKnees = true;
		for (size_t N = 0; N < Count; ++N)
		{
			if (M.Nodes[N].Kind != ENode::Leg) continue;
			Node(M, ENode::Shin, int(N), { 0, 0, -KneeDrop }, M.Nodes[N].Index); FNode& Leg = M.Nodes[N]; FNode& Low = M.Nodes.back();
			for (int S = 0; S < NumSlots; ++S) { if (Leg.Parts[S].Tris.empty()) continue; std::vector<char> Take; for (const FV3& V : Middles(Leg.Parts[S])) Take.push_back(V.Z < -KneeDrop); Pour(Leg.Parts[S], Low.Parts[S], Take, { 0, 0, -KneeDrop }, { 0, 0, -1 }); }
		}
	}
	// An arm drawn in place, turned into one that hangs from the shoulder and bends at the elbow
	static void HangArm(FModel& M, FPart* Drawn, FV3 Shoulder, FV3 ElbowAt, FV3 Hand)
	{
		const FV3 Up = ElbowAt - Shoulder, Low = Hand - ElbowAt; const float Long = std::sqrt(Dot(Up, Up)), Reach = std::sqrt(Dot(Low, Low));
		Node(M, ENode::Off, 0, Shoulder, 0); const int U = int(M.Nodes.size()) - 1; Node(M, ENode::Elbow, U, { 0, 0, -Long }, 0); FNode& Upper = M.Nodes[size_t(U)]; FNode& Fore = M.Nodes.back();
		for (int S = 0; S < NumSlots; ++S)
		{
			if (Drawn[S].Tris.empty()) continue; std::vector<char> High, All;
			for (const FV3& V : Middles(Drawn[S])) High.push_back(Dot(V - ElbowAt, Unit(Up)) * .5f + Dot(V - ElbowAt, Unit(Low)) * -.5f > 0 ? 0 : 1);	// 1 is below the elbow
			Pour(Drawn[S], Fore.Parts[S], High, ElbowAt, Low); All.assign(Drawn[S].Tris.size() / 3, 1); Pour(Drawn[S], Upper.Parts[S], All, Shoulder, Up);
		}
		(void)Reach;
	}
	// The sleeve behind the weapon hand, drawn straight along X
	static void BendArm(FModel& M, FPart* Drawn, FV3 Shoulder)
	{
		for (int L = 0; L < 2; ++L)
		{
			FNode& N = Node(M, ENode::Sleeve, 0, Shoulder, L); const float From = L ? 18.5f : 0.f;
			for (int S = 0; S < NumSlots; ++S)
			{
				FPart& P = Drawn[S]; if (P.Tris.empty()) continue; std::vector<char> Take; for (const FV3& V : Middles(P)) Take.push_back(L || V.X < 20);
				FPart Got; Pour(P, Got, Take, { From, 0, 0 }, { 0, 0, -1 }); N.Parts[S].Append(Got);
			}
		}
	}

	// ---------- Fighters ----------
	FModel BuildNameless()
	{
		FModel M; M.BladeLength = 172;
		{
			FNode& B = Node(M, ENode::Fixed, -1, {}, 1);
			B.Parts[S_Cloth].Prism(Put(0, 0, 62), 7, 20, 25, 15, 19, 40);			// tunic
			B.Parts[S_Dark].Prism(Put(0, 0, 97), 7, 16, 20, 16, 20, 6);				// belt
			B.Parts[S_Gold].Box(Put(16, 0, 96), { 4, 8, 8 });
			B.Parts[S_Cloth].Prism(Put(0, 0, 101), 7, 15, 19, 19, 27, 32);			// chest
			B.Parts[S_Bone].Prism(Put(-1, 0, 126), 8, 27, 37, 11, 13, 21, 10);		// mantle
			B.Parts[S_Bone].Sheet({ { 19, -9, 100 }, { 19, 9, 100 }, { 23, 11, 66 }, { 25, 1, 48 }, { 22, -10, 60 } });
			B.Parts[S_Cloth].Prism(Put(4, -28, 128, -158, 20), 5, 7, 7, 5, 5, 29);	// left arm
			B.Parts[S_Dark].Prism(Put(14, -23, 101, -115, -30), 5, 6, 6, 4, 4, 20);
		}
		{
			FNode& H = Node(M, ENode::Head, 0, { 1, 0, 143 });
			H.Parts[S_Bone].Prism(Put(-4, 0, 0, 6), 7, 15, 15, 19, 18, 16);
			H.Parts[S_Bone].Prism(Put(-5, 0, 16, 10), 7, 19, 18, 5, 5, 21);
			H.Parts[S_Bone].Prism(Put(-9, 0, 34, 48), 5, 6, 6, 0, 0, 20);				// drooping point
			H.Parts[S_Dark].Prism(Put(8, 0, 4), 6, 8, 10, 5, 7, 18);					// empty face
			for (float Side : { -1.f, 1.f }) H.Parts[S_Shard].Gem({ 15.5f, Side * 4.2f, 14 }, { 1.5f, 2.4f, 1.1f }, {});
		}
		for (int I = 0; I < 2; ++I)
		{
			FNode& L = Node(M, ENode::Leg, 0, { 0, I ? 11.f : -11.f, 70 }, I);
			L.Parts[S_Dark].Prism(Put(0, 0, -36), 5, 7, 7, 9, 9, 36);
			L.Parts[S_Cloth].Prism(Put(0, 0, -66), 5, 6, 6, 8, 8, 32);
			L.Parts[S_Dark].Box(Put(5, 0, -70), { 25, 11, 9 }, .75f);
		}
		for (int I = 0; I < 7; ++I)
		{
			const float A = (float(I) - 3) * 24;
			const FV3 At = FV3{ -4, 0, 134 } + Rotate({ 0, 180 + A, 0 }, { 22, 0, 0 });
			Rag(Node(M, ENode::Strip, 0, At, I, { 0, A, 0 }).Parts[I % 2 ? S_Cloth : S_Bone], 19, 104 + 16 * Hash(float(I)), float(I));
		}
		{
			FNode& A = Node(M, ENode::Arm, 0, { 6, 29, 124 });
			A.Parts[S_Cloth].Prism(Put(0, 0, 0, -90), 5, 7, 7, 5, 5, 26);
			A.Parts[S_Dark].Prism(Put(24, 0, 0, -90), 5, 5, 5, 5, 5, 11);
			A.Parts[S_Dark].Prism(Put(30, 0, 0, -90), 5, 2.4f, 2.4f, 2.4f, 2.4f, 24);
			A.Parts[S_Gold].Box(Put(52, 0, 0, -90), { 6, 28, 4 });
		}
		const int Arm = int(M.Nodes.size()) - 1;
		const float Start[] = { 62, 84, 103, 123, 141, 158 }, Len[] = { 11, 9.5f, 10.5f, 9, 9.5f, 13 };
		for (int I = 0; I < 6; ++I)
		{
			FNode& Sh = Node(M, ENode::Shard, Arm, { Start[I], (I % 2 ? 2.2f : -1.8f), 0 }, I, { I % 2 ? 7.f : -6.f, 0, 0 });
			Sh.Parts[S_Shard].Gem({}, { Len[I] + 1.5f, 1.7f, 7.5f - float(I) * .7f }, {});
		}
		return M;
	}

	FModel BuildHollow()
	{
		FModel M; M.BladeLength = 158;
		{
			FNode& B = Node(M, ENode::Fixed, -1, {}, 1);
			B.Parts[S_FoeIron].Prism(Put(0, 0, 74), 6, 17, 23, 13, 17, 20);
			B.Parts[S_FoeSkin].Prism(Put(0, 0, 92), 6, 11, 15, 12, 17, 12);
			B.Parts[S_FoeIron].Prism(Put(-2, 0, 102, -8), 6, 15, 21, 23, 33, 32);			// cuirass
			for (int I = 0; I < 3; ++I) B.Parts[S_FoeSkin].Box(Put(17.f + float(I) * 1.6f, 0, 106.f + float(I) * 8, -8), { 5, 26.f + float(I) * 5, 3 });	// ribs
			B.Parts[S_FoeIron].Prism(Put(0, -33, 126, 0, 0, 22), 5, 17, 15, 5, 5, 16);		// pauldrons
			B.Parts[S_FoeIron].Prism(Put(0, 33, 126, 0, 0, -22), 5, 17, 15, 5, 5, 16);
			B.Parts[S_FoeIron].Prism(Put(0, -38, 138, 0, 0, 25), 4, 4, 4, 0, 0, 20);
			B.Parts[S_FoeSkin].Prism(Put(4, -34, 128, -165), 5, 7, 7, 5, 5, 34);
			B.Parts[S_FoeSkin].Prism(Put(12, -34, 97, -130), 5, 5, 5, 4, 4, 28);
		}
		{
			FNode& H = Node(M, ENode::Head, 0, { 4, 0, 136 });
			H.Parts[S_FoeSkin].Prism(Put(0, 0, 0), 5, 7, 7, 8, 8, 10);
			H.Parts[S_FoeIron].Prism(Put(2, 0, 7), 6, 13, 12, 17, 15, 18);
			H.Parts[S_FoeIron].Prism(Put(2, 0, 25), 6, 17, 15, 5, 5, 13);
			H.Parts[S_Dark].Box(Put(15, 0, 15), { 7, 23, 6 });
			for (float Side : { -1.f, 1.f }) { H.Parts[S_FoeEye].Gem({ 19, Side * 5, 18 }, { 1.6f, 3.2f, 1.5f }, {}); H.Parts[S_FoeIron].Prism(Put(0, Side * 11, 28, 14, 0, Side * -24), 4, 3.5f, 3.5f, 0, 0, 20); }
			H.Parts[S_FoeIron].Prism(Put(-1, 0, 34, 16), 4, 4, 4, 0, 0, 24);
		}
		for (int I = 0; I < 2; ++I)
		{
			FNode& L = Node(M, ENode::Leg, 0, { 0, I ? 13.f : -13.f, 78 }, I);
			L.Parts[S_FoeSkin].Prism(Put(0, 0, -40), 5, 6, 6, 9, 9, 40);
			L.Parts[S_FoeIron].Prism(Put(0, 0, -74), 5, 7, 7, 10, 10, 37);
			L.Parts[S_FoeIron].Box(Put(6, 0, -78), { 28, 13, 9 }, .7f);
		}
		for (int I = 0; I < 4; ++I) Rag(Node(M, ENode::Strip, 0, { -19, (float(I) - 1.5f) * 15, 130 }, I, { 0, (float(I) - 1.5f) * 9, 0 }).Parts[S_FoeCloth], 17, 82 + 22 * Hash(float(I) + 8), float(I) + 20);
		Rag(Node(M, ENode::Strip, 0, { 19, 0, 92 }, 7, { 14, 0, 0 }).Parts[S_FoeCloth], 21, 50, 31);
		{
			FNode& A = Node(M, ENode::Arm, 0, { 8, 36, 126 });
			A.Parts[S_FoeSkin].Prism(Put(0, 0, 0, -90), 5, 7, 7, 5, 5, 30);
			A.Parts[S_FoeIron].Prism(Put(26, 0, 0, -90), 5, 7, 7, 6, 6, 12);
			A.Parts[S_Dark].Prism(Put(32, 0, 0, -90), 5, 2.6f, 2.6f, 2.6f, 2.6f, 22);
			A.Parts[S_FoeIron].Box(Put(52, 0, 0, -90), { 7, 34, 5 });
			FPart& Blade = A.Parts[S_StoneLight];
			Blade.Prism(Put(56, 0, 0, -90), 4, 9, 2, 7, 1.6f, 78, 45); Blade.Prism(Put(134, 0, 0, -90), 4, 7, 1.6f, 0, 0, 24, 45);
		}
		return M;
	}

	// ---------- 17.3: The Unbroken and Ossric ----------
	struct FBand { float Z, X, Y, Shift; };
	// A curved plate or cloth built from stacked bands. A full turn is closed; anything less is an open shell seen from both sides.
	static void Shell(FPart& Q, const FPlace& P, int Sides, const std::vector<FBand>& Bands, float From = 0, float To = 360)
	{
		const bool bClosed = To - From >= 359.9f;
		const auto At = [&](const FBand& B, int I) { const float A = ToRad(From + (To - From) * float(I) / float(Sides)); return P.Apply({ std::cos(A) * B.X + B.Shift, std::sin(A) * B.Y, B.Z }); };
		for (size_t K = 1; K < Bands.size(); ++K)
		{
			const FBand& L = Bands[K - 1]; const FBand& H = Bands[K];
			const FV3 Mid = P.Apply({ (L.Shift + H.Shift) * .5f, 0, (L.Z + H.Z) * .5f });
			for (int I = 0; I < Sides; ++I)
			{
				const FV3 A = At(L, I), B = At(L, I + 1), C = At(H, I + 1), D = At(H, I), Out = (A + B + C + D) * .25f - Mid;
				Q.Tri(A, B, C, Out); Q.Tri(A, C, D, Out);
				if (!bClosed) { Q.Tri(A, B, C, Out * -1.f); Q.Tri(A, C, D, Out * -1.f); }
			}
		}
		if (!bClosed) return;
		for (const bool bTop : { false, true })
		{
			const FBand& B = bTop ? Bands.back() : Bands.front();
			std::vector<FV3> Loop; for (int I = 0; I < Sides; ++I) Loop.push_back(At(B, I));
			Q.Face(Loop, P.Apply({ 0, 0, bTop ? 1.f : -1.f }) - P.Apply({}));
		}
	}
	// One chain link: a long hexagon of iron
	static void ChainLink(FPart& Q, FV3 At, FTurn Turn, float Long, float Wide, float Thick)
	{
		const FPlace P{ At, Turn, 1 };
		const std::vector<FV3> L = { { Long, -Wide * .45f, 0 }, { Long, Wide * .45f, 0 }, { Long * .5f, Wide, 0 }, { -Long * .5f, Wide, 0 }, { -Long, Wide * .45f, 0 }, { -Long, -Wide * .45f, 0 }, { -Long * .5f, -Wide, 0 }, { Long * .5f, -Wide, 0 } };
		for (size_t I = 0; I < L.size(); ++I)
		{
			const FV3 A = L[I], B = L[(I + 1) % L.size()], D = B - A; const float Len = std::sqrt(D.X * D.X + D.Y * D.Y);
			const FV3 Mid = P.Apply(A + D * .5f), X = Unit(P.Apply(B) - P.Apply(A)), Z = Unit(P.Apply({ 0, 0, 1 }) - P.Apply({})), Y = Cross(Z, X);
			const float H = Len * .5f + Thick * .4f;
			const auto C = [&](float SX, float SY, float SZ) { return Mid + X * (SX * H) + Y * (SY * Thick) + Z * (SZ * Thick); };
			for (int K = 0; K < 4; ++K)
			{
				const float A0 = Tau * float(K) / 4, A1 = Tau * float(K + 1) / 4; const FV3 Out = Y * std::cos(A0 + Tau / 8) + Z * std::sin(A0 + Tau / 8);
				Q.Face({ C(-1, std::cos(A0), std::sin(A0)), C(1, std::cos(A0), std::sin(A0)), C(1, std::cos(A1), std::sin(A1)), C(-1, std::cos(A1), std::sin(A1)) }, Out);
			}
		}
	}
	static void Rivet(FPart& Q, FV3 At, float Size) { Q.Gem(At, { Size, Size, Size }, {}); }
	// Stacked shoulder plates, each with a gold rim
	static void Pauldron(FPart& Plate, FPart& Rim, FV3 At, float Side, float Size, int Lames, float Tilt)
	{
		for (int I = Lames - 1; I >= 0; --I)
		{
			const float K = float(I), Low = -K * .42f * Size, Wide = Size * (1 + K * .07f);
			const FPlace P{ At + FV3{ 0, Side * K * Size * .1f, Low }, { 0, 0, Side * -Tilt }, 1 };
			const float Mid = Side * 90, Half = 118 - K * 7;
			Shell(Plate, P, 8, I ? std::vector<FBand>{ { -.3f * Size, Wide * .93f, Wide, 0 }, { .16f * Size, Wide * .9f, Wide * .95f, 0 } }
				: std::vector<FBand>{ { -.3f * Size, Wide * .93f, Wide, 0 }, { .12f * Size, Wide * .92f, Wide * .97f, 0 }, { .5f * Size, Wide * .66f, Wide * .7f, 0 }, { .72f * Size, Wide * .16f, Wide * .16f, 0 } }, Mid - Half, Mid + Half);
			Shell(Rim, P, 8, { { -.36f * Size, Wide * .98f, Wide * 1.06f, 0 }, { -.24f * Size, Wide * .97f, Wide * 1.05f, 0 } }, Mid - Half, Mid + Half);
		}
	}
	FModel BuildUnbroken()
	{
		FModel M; M.BladeLength = 152; M.Grain = 5542.0f;
		Node(M, ENode::Fixed, -1, {}, 1);
		{
			FPart* B = M.Nodes[0].Parts;
			// Waist and mail skirt
			Shell(B[S_Mail], Put(0, 0, 52), 14, { { 0, 25, 29, 0 }, { 14, 21, 25, 0 }, { 34, 16, 20, 0 } });
			for (int I = 0; I < 3; ++I) { const float K = float(I); Shell(B[S_Mail], Put(0, 0, 52 + K * 7), 18, { { 0, 25.6f - K * 1.9f, 29.6f - K * 1.9f, 0 }, { 2, 25.6f - K * 1.9f, 29.6f - K * 1.9f, 0 } }); }
			// Plates over the hips, lapped like scales
			for (int I = 0; I < 4; ++I)
			{
				const float K = float(I), R = 18.5f + K * 1.9f, Z = 90 - K * 7;
				Shell(B[S_Steel], Put(0, 0, Z), 12, { { -7, R + 2.6f, R + 6.6f, 0 }, { 1, R, R + 4, 0 } });
				Shell(B[I == 3 ? S_Gold : S_Dark], Put(0, 0, Z), 12, { { -8.2f, R + 3, R + 7, 0 }, { -6.6f, R + 2.9f, R + 6.9f, 0 } });
			}
			// Cuirass: narrow waist, deep chest, a ridge down the middle
			Shell(B[S_Steel], Put(0, 0, 88), 14, { { 0, 17.5f, 21, 0 }, { 6, 17, 20.5f, .5f }, { 15, 20, 24.5f, 1.5f }, { 27, 22.5f, 28, 2 }, { 35, 20.5f, 27, 1 }, { 42, 14, 19, -1 }, { 45, 11, 13, -1 } });
			B[S_Steel].Prism(Put(17, 0, 92, -7), 4, 3.2f, 4.5f, 5, 9, 26, 45); B[S_Steel].Prism(Put(20, 0, 117.5f, 24), 4, 5, 9, 2, 4, 13, 45);
			Shell(B[S_Gold], Put(1.6f, 0, 126), 14, { { 0, 17.6f, 23.8f, -1 }, { 2, 16.6f, 22.4f, -1 } });
			Shell(B[S_Bark], Put(0, 0, 86), 14, { { 0, 18.6f, 22.2f, 0 }, { 5.5f, 18.2f, 21.8f, 0 } });									// belt
			B[S_Gold].Box(Put(18.5f, 0, 85), { 3, 11, 8 }); B[S_Dark].Box(Put(19.6f, 0, 87), { 2, 6, 4 });
			B[S_Bark].Box(Put(4, -23, 74), { 13, 7, 13 }, .9f); B[S_Bark].Box(Put(4, -23, 85), { 14, 8, 4 }); Rivet(B[S_Gold], { 4, -27.5f, 84 }, 1.6f);
			for (float Side : { -1.f, 1.f })
			{
				Pauldron(B[S_Steel], B[S_Gold], { -1, Side * 26.5f, 121 }, Side, 15.5f, 4, 16);
				B[S_Steel].Prism(Put(0, Side * 16.5f, 129, 0, 0, Side * -13), 6, 15, 1.6f, 11, 1.4f, 12);							// upright guard beside the neck
				B[S_Gold].Prism(Put(0, Side * 13.7f, 140.6f, 0, 0, Side * -13), 6, 11.4f, 2, 11, 1.8f, 1.6f);
				for (float X : { -9.f, 0.f, 9.f }) Rivet(B[S_Gold], { X, Side * 40.5f, 115 }, 1.3f);
			}
			// Standing collar and mail at the throat
			Shell(B[S_Mail], Put(0, 0, 130), 10, { { 0, 12.5f, 14, 0 }, { 9, 9.5f, 9.5f, 0 } });
			// Tabard: folded cloth with a gold border and the bell
			for (int I = 0; I < 6; ++I)
			{
				const float Y0 = -12 + float(I) * 4, Y1 = Y0 + 4, F0 = I % 2 ? 1.6f : 0, F1 = I % 2 ? 0 : 1.6f, L0 = 42 + 7 * std::fabs(Y0) / 12 + 3 * Hash(float(I)), L1 = 42 + 7 * std::fabs(Y1) / 12 + 3 * Hash(float(I + 1));
				B[I % 2 ? S_Banner : S_Cape].Sheet({ { 23 + F0, Y0, 85 }, { 23 + F1, Y1, 85 }, { 30 + F1, Y1 * 1.2f, L1 }, { 30 + F0, Y0 * 1.2f, L0 } });
			}
			for (float Side : { -1.f, 1.f }) B[S_Gold].Sheet({ { 24.6f, Side * 12, 85 }, { 24.8f, Side * 10.7f, 85 }, { 31.4f, Side * 12.8f, 50 }, { 31, Side * 14.4f, 49.5f } });
			B[S_Gold].Sheet({ { 26.8f, -6, 66 }, { 26.4f, -4, 69 }, { 25.8f, -2.6f, 77 }, { 25.6f, 0, 79.5f }, { 25.8f, 2.6f, 77 }, { 26.4f, 4, 69 }, { 26.8f, 6, 66 } }); B[S_Gold].Gem({ 28, 0, 64 }, { .8f, 1.7f, 1.7f }, {});
			// Off hand: mail, plates, elbow wing, a closed gauntlet
			FPart* const Whole = B; FPart Hung[NumSlots]; B = Hung;
			Shell(B[S_Mail], Put(2, -29, 120, -166, 12), 8, { { 0, 8.5f, 8.5f, 0 }, { 16, 8, 8, 0 }, { 29, 6.4f, 6.4f, 0 } });
			Shell(B[S_Steel], Put(5, -29, 111, -166, 12), 8, { { 0, 9.6f, 9.6f, 0 }, { 13, 8.4f, 8.4f, 0 } });
			B[S_Steel].Gem({ 10, -31, 92 }, { 8, 8, 8.5f }, { 0, 20, 0 }); B[S_Gold].Prism(Put(9, -38, 92, 0, 0, 90), 6, 6, 6, 2, 2, 3);
			Shell(B[S_Steel], Put(11, -30, 91, -128, -22), 8, { { 0, 7, 7, 0 }, { 7, 8.4f, 8.4f, 0 }, { 19, 6, 6, 0 }, { 22, 8.2f, 8.2f, 0 } }); Shell(B[S_Gold], Put(25.6f, -23.4f, 77, -128, -22), 8, { { 0, 8.4f, 8.4f, 0 }, { 1.8f, 8.7f, 8.7f, 0 } });
			B[S_Steel].Box(Put(29, -22, 71, -120, -22), { 6, 9, 9 }, .9f); for (int I = 0; I < 4; ++I) B[S_Dark].Box(Put(33.5f, -26 + float(I) * 2.4f, 68, -190, -22), { 4, 2.1f, 6 });
			B = Whole; HangArm(M, Hung, { 2, -29, 120 }, { 10, -31, 92 }, { 31, -22, 68 });
		}
		{
			// A closed helm: pointed visor, one slit, breathing holes, a gold brow and a tall crest
			FNode& H = Node(M, ENode::Head, 0, { 1, 0, 138 }); FPart* Q = H.Parts;
			Shell(Q[S_Steel], Put(0, 0, -2), 14, { { 0, 12.5f, 12, 0 }, { 5, 14, 13, 0 }, { 14, 14.6f, 13.4f, 0 }, { 21, 13.4f, 12.4f, -.4f }, { 27, 9.6f, 9, -1.4f }, { 31, 3.4f, 3.2f, -2.4f } });
			Q[S_Steel].Prism(Put(6, 0, -1, -8), 4, 10, 15.5f, 11.5f, 15.5f, 13, 0); Q[S_Steel].Prism(Put(7.4f, 0, 14.6f, 10), 4, 11, 14.6f, 6, 10, 9, 0);
			Q[S_Dark].Prism(Put(6.9f, 0, 11.8f), 4, 12.6f, 15.8f, 12.4f, 15.6f, 2.8f, 0);
			Q[S_Gold].Prism(Put(6.6f, 0, 14.4f), 4, 13.4f, 16.2f, 12.9f, 15.8f, 1.7f, 0);
			for (float Side : { -1.f, 1.f }) for (int I = 0; I < 6; ++I) Q[S_Dark].Gem({ 14.6f - float(I / 2) * 2.4f, Side * (3 + float(I / 2) * 2.6f), 3 + float(I % 2) * 3.6f }, { 1.3f, 1.1f, 1.1f }, {});
			for (float Side : { -1.f, 1.f }) { Q[S_Gold].Prism(Put(0, Side * 13, 12, 0, 0, Side * -90), 8, 4, 4, 2.6f, 2.6f, 2.4f); }
			Q[S_Dark].Gem({ -4, 10.4f, 19 }, { 4.2f, 2.2f, 4 }, { 0, 0, 20 });																// the dent
			Q[S_Gold].Prism(Put(-3, 0, 25, 8), 4, 14, 1.8f, 7, 1, 6.5f, 45);
			for (int I = 0; I < 9; ++I) { const float K = float(I); Q[I % 2 ? S_Banner : S_Cape].Prism(Put(5 - K * 2.2f, (Hash(K) - .5f) * 1.6f, 31.5f - K * K * .09f, 18 + K * 13.5f, (Hash(K + 5) - .5f) * 14), 4, 3.4f, 1.8f, .3f, .3f, 15 + 9 * Hash(K + 2) + K * .8f, 45); }
			Shell(Q[S_Steel], Put(-2, 0, -3), 8, { { -5, 17.5f, 16.5f, 0 }, { 3, 13.6f, 13, 0 } }, 95, 265);									// neck guard
		}
		for (int I = 0; I < 2; ++I)
		{
			const float Side = I ? 1.f : -1.f; FNode& L = Node(M, ENode::Leg, 0, { 0, Side * 12, 72 }, I); FPart* Q = L.Parts;
			Shell(Q[S_Mail], Put(0, 0, -34), 9, { { 0, 8, 8, 0 }, { 18, 10, 10, 0 }, { 34, 11, 11, 0 } });
			Shell(Q[S_Steel], Put(1, 0, -30), 9, { { 0, 9, 9, 0 }, { 14, 11.2f, 11, 0 }, { 22, 10.6f, 10.6f, 0 } }, -100, 100);
			Shell(Q[S_Steel], Put(3, Side * 4, -19, 9, 0, Side * 7), 7, { { 0, 9, 9.5f, 0 }, { 6, 12, 13, 0 }, { 25, 13, 14, 0 } }, Side * 25 - 75, Side * 25 + 75);	// tasset
			Shell(Q[S_Gold], Put(3, Side * 4, -19, 9, 0, Side * 7), 7, { { -1, 9.2f, 9.8f, 0 }, { 1, 10, 10.6f, 0 } }, Side * 25 - 75, Side * 25 + 75);
			Q[S_Steel].Gem({ 6.5f, 0, -34 }, { 7, 8, 8.5f }, {}); Q[S_Gold].Gem({ 12.4f, 0, -34 }, { 2, 2.6f, 3.2f }, {}); Q[S_Steel].Prism(Put(2, Side * 7, -34, 0, 0, Side * -90), 6, 8, 7, 3, 3, 4);
			Shell(Q[S_Steel], Put(0, 0, -64), 9, { { 0, 6.8f, 6.8f, 1 }, { 9, 7.2f, 7.2f, 0 }, { 19, 9.6f, 9, -1.4f }, { 27, 8.2f, 8.2f, 0 } }); Q[S_Steel].Prism(Put(7, 0, -62), 4, 2.4f, 3.4f, 2.4f, 4, 24, 0);
			Shell(Q[S_Gold], Put(0, 0, -39), 9, { { 0, 9, 9, 0 }, { 1.8f, 9, 9, 0 } });
			for (int K = 0; K < 4; ++K) { const float X = -3 + float(K) * 6.2f, S = 1 - float(K) * .13f; Q[S_Steel].Box(Put(X, 0, -72, 0, Side * 5), { 10, 13.5f * S, 10.5f * S * S }, .72f); }
			Q[S_Steel].Prism(Put(17, Side * 1.5f, -71.5f, -78, Side * 5), 4, 3.4f, 5, .4f, .8f, 11, 45); Q[S_Dark].Box(Put(5, 0, -73, 0, Side * 5), { 28, 12.5f, 2 });
		}
		// Two layers of cape with a gold clasp at each shoulder
		for (int I = 0; I < 7; ++I) Rag(Node(M, ENode::Strip, 0, { -20 - 1.5f * std::cos((float(I) - 3) * .5f), (float(I) - 3) * 8.6f, 130 - std::fabs(float(I) - 3) * 1.6f }, I, { 0, (float(I) - 3) * 9, 0 }).Parts[I % 2 ? S_Banner : S_Cape], 11.5f, 118 + 10 * Hash(float(I) + 4), float(I) + 40);
		for (int I = 0; I < 6; ++I) Rag(Node(M, ENode::Strip, 0, { -17.5f, (float(I) - 2.5f) * 8.4f, 128 }, I + 7, { -3, (float(I) - 2.5f) * 7, 0 }).Parts[S_Cape], 11, 104 + 12 * Hash(float(I) + 9), float(I) + 52);
		{
			FPart* B = M.Nodes[0].Parts;
			for (float Side : { -1.f, 1.f }) { B[S_Gold].Prism(Put(14, Side * 17, 128, -60, Side * 25), 8, 4.4f, 4.4f, 3, 3, 2.6f); B[S_Banner].Gem({ 16.4f, Side * 18, 129.4f }, { 1.6f, 1.8f, 1.8f }, {}); }
			Shell(B[S_Cape], Put(-1, 0, 126), 12, { { -4, 24, 31, -2 }, { 5, 20, 25, -2 }, { 11, 15, 17, -2 } }, 82, 278);						// cape gathered at the shoulders
		}
		{
			FPart Worn[NumSlots]; FPart* Q = Worn;
			Shell(Q[S_Mail], Put(0, 0, 0, -90), 9, { { 0, 9, 9, 0 }, { 14, 8, 8, 0 }, { 24, 6.6f, 6.6f, 0 } }); Shell(Q[S_Steel], Put(5, 0, 0, -90), 9, { { 0, 9.8f, 9.8f, 0 }, { 11, 8.6f, 8.6f, 0 } });
			Q[S_Steel].Gem({ 19, 0, 0 }, { 6.5f, 8.6f, 8.6f }, {}); Q[S_Gold].Prism(Put(19, 7, 0, 0, 0, -90), 6, 8, 8, 3, 3, 3);
			Shell(Q[S_Steel], Put(21, 0, 0, -90), 9, { { 0, 7, 7, 0 }, { 4, 8.6f, 8.6f, 0 }, { 13, 6.3f, 6.3f, 0 }, { 15.5f, 8.6f, 8.6f, 0 } }); Shell(Q[S_Gold], Put(36, 0, 0, -90), 9, { { 0, 8.9f, 8.9f, 0 }, { 1.7f, 9, 9, 0 } });
			BendArm(M, Worn, { 5, 31, 120 }); Q = Node(M, ENode::Arm, 0, { 5, 31, 120 }).Parts; Q[S_Steel].Box(Put(33, 0, 0, -90), { 8.4f, 9.4f, 12 }, .9f); for (int I = 0; I < 4; ++I) Q[S_Dark].Box(Put(40 + float(I) * 2.6f, 0, -4.4f, 0), { 2.3f, 9, 5 }, .9f);
			// Greatsword: ringed pommel, wrapped grip, winged guard, a hollow-ground blade with a dark fuller
			Q[S_Gold].Gem({ 29.5f, 0, 0 }, { 4.6f, 4.6f, 4.6f }, {}); Shell(Q[S_Bark], Put(31, 0, 0, -90), 6, { { 0, 2.3f, 2.3f, 0 }, { 23, 2.7f, 2.7f, 0 } });
			for (int I = 0; I < 5; ++I) Shell(Q[S_Gold], Put(47 + float(I) * 1.7f, 0, 0, -90), 6, { { 0, 2.9f, 2.9f, 0 }, { .7f, 2.9f, 2.9f, 0 } });
			for (float Side : { -1.f, 1.f })
			{
				Q[S_Gold].Prism(Put(56, 0, Side * 2, Side > 0 ? -12.f : 192.f), 4, 3.4f, 3.2f, 1.8f, 1.8f, 19, 45); Q[S_Gold].Gem({ 60, 0, Side * 21.4f }, { 3, 2.6f, 3.4f }, {});
				Q[S_Shard].Prism(Put(66, 0, Side * 5, Side > 0 ? -34.f : 214.f), 4, 3, 1.1f, 0, 0, 10, 45);
			}
			Q[S_Gold].Box(Put(54, 0, 0, -90), { 9, 7, 6 }, .8f); Q[S_Banner].Gem({ 57, 0, 0 }, { 2.6f, 4.4f, 2.6f }, {});
			Q[S_Shard].Prism(Put(59, 0, 0, -90), 4, 8.6f, 2, 6.6f, 1.6f, 30); Q[S_Shard].Prism(Put(89, 0, 0, -90), 4, 6.6f, 1.6f, 6, 1.4f, 44); Q[S_Shard].Prism(Put(133, 0, 0, -90), 4, 6, 1.4f, 0, 0, 21);
			Q[S_Dark].Prism(Put(61, 0, 0, -90), 4, 1.5f, 2.25f, .8f, 1.75f, 56);
		}
		SplitKnees(M); return M;
	}
	// The Zenks Pirate: everything about him leans away from where he stands
	FModel BuildZenks()
	{
		FModel M; M.BladeLength = 148; M.Grain = 1200;
		Node(M, ENode::Fixed, -1, {}, 1);
		{
			FPart* B = M.Nodes[0].Parts;
			// Shirt and a long coat that hangs open at the front
			Shell(B[S_Bone], Put(0, 0, 84), 14, { { 0, 14, 17.5f, 0 }, { 12, 15, 19.5f, .5f }, { 30, 17, 23, 1 }, { 42, 13, 18, 0 }, { 48, 9, 10, 0 } });
			Shell(B[S_Coat], Put(-1, 0, 84), 16, { { 0, 17, 20.5f, 0 }, { 14, 18, 22.5f, .5f }, { 30, 20.5f, 26.5f, 1 }, { 40, 17.5f, 24, 0 }, { 46, 12, 15, -1 } }, 32, 328);
			Shell(B[S_CoatDark], Put(-1, 0, 36), 16, { { 0, 30, 34, -3 }, { 24, 24, 28, -2 }, { 50, 17.4f, 21, 0 } }, 52, 308);
			for (float Side : { -1.f, 1.f })
			{
				// Turned-back lapels with gold edging, buttons and a deep collar
				B[S_CoatDark].Sheet({ { 15.5f, Side * 12, 127 }, { 20, Side * 5, 108 }, { 19, Side * 9, 90 }, { 17.4f, Side * 14.5f, 100 }, { 16, Side * 18, 118 } });
				B[S_Gold].Sheet({ { 16.6f, Side * 11, 127 }, { 21, Side * 4.2f, 108 }, { 20.6f, Side * 6, 107.5f }, { 16.4f, Side * 12.6f, 126 } });
				for (int I = 0; I < 4; ++I) Rivet(B[S_Gold], { 19.6f, Side * (10.5f + float(I % 2)), 94 + float(I) * 8 }, 1.4f);
				B[S_CoatDark].Prism(Put(-3, Side * 10, 127, 14, 0, Side * -16), 6, 9, 2, 7, 1.6f, 13);
				Shell(B[S_Gold], Put(-1, Side * 24, 121, 0, 0, Side * -16), 10, { { -1.5f, 9.5f, 9.5f, 0 }, { 2, 8.6f, 8.6f, 0 }, { 5, 4, 4, 0 } });	// epaulette
				for (int I = 0; I < 7; ++I) { const float A = ToRad(-90 + float(I) * 30); B[S_Gold].Prism(Put(-1 + std::cos(A) * 8.6f, Side * (25 + std::fabs(std::sin(A)) * 8), 114.5f), 4, 1, 1, .7f, .7f, 6); }
				Shell(B[S_Gold], Put(-1, 0, 36.5f), 16, { { 0, 30.4f, 34.4f, -3 }, { 2, 29.8f, 33.8f, -3 } }, Side > 0 ? 52.f : 180.f, Side > 0 ? 180.f : 308.f);
			}
			// Crimson sash, a belt over it, and a bandolier: all he can carry at a run
			for (int I = 0; I < 3; ++I) Shell(B[S_Banner], Put(-.5f, 0, 82 + float(I) * 4), 14, { { 0, 18.4f, 21.8f, 0 }, { 2, 19.4f, 22.8f, 0 }, { 4, 18.4f, 21.8f, 0 } });
			B[S_Banner].Gem({ 15, -14, 88 }, { 4, 4, 4 }, {});
			for (int I = 0; I < 2; ++I) B[S_Banner].Sheet({ { 17, -15 - float(I) * 3, 87 }, { 18, -10 - float(I) * 4, 87 }, { 21, -12 - float(I) * 5, 54 + float(I) * 9 }, { 19, -18 - float(I) * 5, 50 + float(I) * 10 } });
			B[S_Bark].Sheet({ { 15, 17, 121 }, { 17, 13, 124 }, { 21, -13, 92 }, { 19.5f, -17, 90 } });
			for (int I = 0; I < 4; ++I) { const float K = float(I) / 3; B[S_Dark].Prism(Put(19.5f + 1.4f * K, 10 - 21 * K, 112 - 17 * K), 6, 2, 2, 1.7f, 1.7f, 7); Rivet(B[S_Gold], { 19.7f + 1.4f * K, 10 - 21 * K, 119.4f - 17 * K }, 1.5f); }
			B[S_Bark].Box(Put(3, 23, 72), { 10, 6, 11 }, .9f); Rivet(B[S_Gold], { 7, 26.4f, 78 }, 1.4f);
			// The lamp at his hip burns the color of the wind
			B[S_Dark].Prism(Put(-7, 23, 66), 6, 4.6f, 4.6f, 4.6f, 4.6f, 1.6f); B[S_Shard].Gem({ -7, 23, 72 }, { 3, 3, 4.6f }, {}); B[S_Dark].Prism(Put(-7, 23, 77), 6, 5, 5, .8f, .8f, 5);
			for (int I = 0; I < 3; ++I) { const float A = Tau * float(I) / 3; B[S_Dark].Prism(Put(-7 + std::cos(A) * 4, 23 + std::sin(A) * 4, 67), 4, .6f, .6f, .6f, .6f, 10); }
			// Off arm: coat sleeve, wide cuff, bare hand and a small brass buckler
			FPart* const Whole = B; FPart Hung[NumSlots]; B = Hung;
			Shell(B[S_Coat], Put(2, -26, 121, -160, 14), 9, { { 0, 8, 8, 0 }, { 14, 7.4f, 7.4f, 0 }, { 29, 6.8f, 6.8f, 0 } });
			Shell(B[S_Coat], Put(11, -30, 93, -112, -16), 9, { { 0, 6.6f, 6.6f, 0 }, { 14, 6.6f, 6.6f, 0 } }); Shell(B[S_CoatDark], Put(21, -27, 89, -112, -16), 9, { { 0, 7.6f, 7.6f, 0 }, { 9, 9.6f, 9.6f, 0 } }); Shell(B[S_Gold], Put(29, -25, 86, -112, -16), 9, { { 0, 9.8f, 9.8f, 0 }, { 1.4f, 9.9f, 9.9f, 0 } });
			B[S_Skin].Box(Put(31, -24, 86, -100, -16), { 6, 7.5f, 9 }, .85f);
			Shell(B[S_Bell], Put(33, -29, 84, -80, -30), 18, { { 0, 17, 17, 0 }, { 2.4f, 16, 16, 0 }, { 5, 8, 8, 0 }, { 6.4f, 0, 0, 0 } }); Shell(B[S_Dark], Put(33, -29, 84, -80, -30), 18, { { -1, 18, 18, 0 }, { 1.4f, 18, 18, 0 } });
			B = Whole; HangArm(M, Hung, { 2, -26, 121 }, { 11, -30, 93 }, { 33, -24, 85 }); B = M.Nodes[0].Parts;
			B[S_Skin].Prism(Put(0, 0, 128), 8, 6.4f, 6.4f, 5.8f, 5.8f, 12); Shell(B[S_Banner], Put(0, 0, 127), 10, { { 0, 10.5f, 11.5f, 0 }, { 5, 7.6f, 7.6f, 0 } });	// neckerchief
		}
		{
			// A long narrow face, one patch, and a tricorne
			FNode& H = Node(M, ENode::Head, 0, { 1, 0, 138 }); FPart* Q = H.Parts;
			Shell(Q[S_Skin], Put(0, 0, -1), 12, { { 0, 6.4f, 5.6f, 3 }, { 4, 9.4f, 8, 1.6f }, { 11, 11.2f, 9.8f, .4f }, { 19, 11.6f, 10.4f, 0 }, { 25, 9, 8.4f, 0 } });
			Q[S_Skin].Prism(Put(10.4f, 0, 8.6f, -8), 4, 3, 2, 1, 1, 6.4f, 45);
			for (float Side : { -1.f, 1.f }) { Q[S_Skin].Box(Put(9.6f, Side * 4.4f, 14.6f, 12), { 3.4f, 5.4f, 1.8f }); Q[S_Skin].Gem({ 7.4f, Side * 6, 9.4f }, { 3.6f, 2.6f, 2.4f }, {}); }
			Q[S_Dark].Gem({ 10.6f, 4.2f, 12.8f }, { 1.4f, 2, 1.1f }, {}); Q[S_Shard].Gem({ 11.5f, 4.2f, 12.8f }, { .8f, .8f, .8f }, {});
			Q[S_Dark].Box(Put(10.6f, -4.4f, 10, 8), { 2, 6, 5.6f }); Shell(Q[S_Dark], Put(0, 0, 13.4f, 0, 0, 7), 12, { { 0, 11.8f, 10.6f, 0 }, { 1.3f, 11.9f, 10.7f, 0 } });
			// Beard in two braids tied with gold, and moustache
			Shell(Q[S_Bark], Put(2, 0, -5), 10, { { 0, 5.4f, 4.6f, 4 }, { 5, 9, 8.2f, 1.4f }, { 11, 9.6f, 9.4f, -.6f } }, -78, 78);
			for (float Side : { -1.f, 1.f }) { Q[S_Bark].Prism(Put(9.4f, Side * 2.6f, -4, 168, 0, Side * 8), 5, 2.4f, 2.2f, .7f, .7f, 13); Q[S_Gold].Prism(Put(10.6f, Side * 3.2f, -10, 168), 5, 1.9f, 1.9f, 1.9f, 1.9f, 1.8f); Q[S_Bark].Prism(Put(11.4f, 0, 7, 0, 0, Side * -108), 4, 1.7f, 1.6f, .2f, .2f, 8.6f); }
			Shell(Q[S_Bark], Put(-3, 0, 0), 10, { { -8, 7, 8, -3 }, { 4, 9.4f, 10.6f, 0 }, { 18, 9.6f, 11, 0 } }, 88, 272);											// hair
			for (int I = 0; I < 5; ++I) { const float S = float(I) - 2; Q[S_Bark].Prism(Put(-9, S * 3.6f, 1, 190 - 6 * Hash(float(I)), 0, S * -5), 4, 2.3f, 2, .4f, .4f, 15 + 6 * Hash(float(I) + 3)); }
			Q[S_Gold].Ring({ 0, 10.8f, 6 }, 1.4f, 2.2f, 0, Tau, 10);
			// Tricorne: a crown and three upturned sides, edged in gold, with a pale feather blown back
			Shell(Q[S_Hat], Put(-1, 0, 18.5f, 5), 14, { { 0, 12.8f, 12, 0 }, { 6, 12, 11, 0 }, { 12, 9.6f, 9, 0 }, { 14, 4, 4, 0 } });
			for (int I = 0; I < 3; ++I)
			{
				const float A0 = float(I) * 120, A1 = A0 + 120;
				const auto P = [&](float D, float R, float Z) { const FV3 V = Rotate({ 0, D, 0 }, { R, 0, 0 }); return FV3{ V.X - 1, V.Y, Z + V.X * -.06f }; };
				const FV3 C0 = P(A0, 25, 22), C1 = P(A1, 25, 22), Low0 = P(A0 + 30, 14.6f, 19), Low1 = P(A1 - 30, 14.6f, 19), Mid = P(A0 + 60, 13.6f, 19), Top0 = P(A0 + 32, 18.6f, 29.5f), TopM = P(A0 + 60, 17.2f, 33), Top1 = P(A1 - 32, 18.6f, 29.5f);
				Q[S_Hat].Sheet({ C0, Low0, Top0 }); Q[S_Hat].Sheet({ Low0, Mid, TopM, Top0 }); Q[S_Hat].Sheet({ Mid, Low1, Top1, TopM }); Q[S_Hat].Sheet({ Low1, C1, Top1 });
				Q[S_Hat].Sheet({ C0, Low0, P(A0, 10, 19.4f) }); Q[S_Hat].Sheet({ C1, Low1, P(A1, 10, 19.4f) });
				const FV3 Up{ 0, 0, 1.5f }; const FV3 Edge[] = { C0, Top0, TopM, Top1, C1 };
				for (int K = 0; K < 4; ++K) Q[S_Gold].Sheet({ Edge[K], Edge[K + 1], Edge[K + 1] + Up, Edge[K] + Up });
			}
			Q[S_Bone].Gem({ 13.6f, 0, 28 }, { 1.4f, 3, 3 }, {});
			for (int I = 0; I < 7; ++I) { const float K = float(I); Q[S_Bone].Prism(Put(-3 - K * 3.6f, -13 - K * .5f, 29 + K * 1.5f - K * K * .28f, 72 + K * 8), 4, 1.6f, 3.4f - K * .2f, .3f, 1, 9, 45); }
		}
		for (int I = 0; I < 2; ++I)
		{
			const float Side = I ? 1.f : -1.f; FNode& L = Node(M, ENode::Leg, 0, { 0, Side * 10, 74 }, I); FPart* Q = L.Parts;
			Shell(Q[S_Bone], Put(0, 0, -36), 9, { { 0, 7, 7, 0 }, { 18, 9.4f, 9, 0 }, { 38, 10, 10, 0 } });
			// Bucket-top sea boots
			Shell(Q[S_Bark], Put(0, 0, -70), 9, { { 0, 6.2f, 6, 0 }, { 14, 6.6f, 6.4f, 0 }, { 30, 8, 7.8f, 0 }, { 38, 11, 10.8f, 0 }, { 42, 11.6f, 11.4f, 0 } }); Shell(Q[S_Dark], Put(0, 0, -32), 9, { { 0, 11.6f, 11.4f, 0 }, { 4.6f, 12.2f, 12, 0 } });
			Q[S_Bark].Box(Put(5, 0, -74, 0, Side * 6), { 25, 10.5f, 9 }, .68f); Q[S_Dark].Box(Put(5, 0, -75, 0, Side * 6), { 27, 11.5f, 2 }); Q[S_Dark].Box(Put(-5, 0, -76, 0, Side * 6), { 7, 9, 4 });
			Q[S_Gold].Box(Put(9, 0, -67, 20, Side * 6), { 5, 6, 1.6f });
		}
		// Coat tails and a short cape in torn strips: these never settle, even when he stands still
		for (int I = 0; I < 8; ++I) { const float K = float(I) - 3.5f; Rag(Node(M, ENode::Strip, 0, { -14 - 3 * std::cos(K * .4f), K * 6.2f, 84 }, I, { -5, K * 11, 0 }).Parts[I % 2 ? S_Coat : S_CoatDark], 10.5f, 60 + 13 * Hash(float(I) + 20), float(I) + 120); }
		for (int I = 0; I < 6; ++I) { const float K = float(I) - 2.5f; Rag(Node(M, ENode::Strip, 0, { -17.5f, K * 7.8f, 128 }, I + 8, { -8, K * 9, 0 }).Parts[I % 2 ? S_CoatDark : S_Banner], 11, 66 + 16 * Hash(float(I) + 30), float(I) + 140); }
		{
			FPart Worn[NumSlots]; FPart* Q = Worn;
			Shell(Q[S_Coat], Put(0, 0, 0, -90), 9, { { 0, 8, 8, 0 }, { 14, 7, 7, 0 }, { 26, 6.4f, 6.4f, 0 } }); Shell(Q[S_CoatDark], Put(22, 0, 0, -90), 9, { { 0, 7.4f, 7.4f, 0 }, { 10, 9.6f, 9.6f, 0 } }); Shell(Q[S_Gold], Put(31.4f, 0, 0, -90), 9, { { 0, 9.8f, 9.8f, 0 }, { 1.4f, 9.9f, 9.9f, 0 } });
			Q[S_Bone].Prism(Put(31, 0, 0, -90), 7, 6, 6, 7.6f, 7.6f, 5);																				// shirt frill
			BendArm(M, Worn, { 5, 28, 119 }); Q = Node(M, ENode::Arm, 0, { 5, 28, 119 }).Parts; Q[S_Skin].Box(Put(34, 0, 0, -90), { 7, 7.6f, 10 }, .9f); for (int I = 0; I < 4; ++I) Q[S_Skin].Box(Put(39 + float(I) * 2.1f, 0, -3.6f, 0), { 1.9f, 7.4f, 4 }, .9f);
			// Rapier: swept hilt, long narrow blade
			Q[S_Bell].Gem({ 31, 0, 0 }, { 3, 3, 3 }, {}); Shell(Q[S_Bark], Put(33, 0, 0, -90), 6, { { 0, 1.7f, 1.7f, 0 }, { 15, 1.9f, 1.9f, 0 } });
			Shell(Q[S_Bell], Put(47, 0, 0, -90), 14, { { 0, 9.4f, 9.4f, 0 }, { 1.4f, 9, 9, 0 }, { 3.6f, 3, 3, 0 } });
			for (float Side : { -1.f, 1.f }) { Q[S_Bell].Prism(Put(49, 0, 0, Side > 0 ? -8.f : 188.f), 4, 1.5f, 1.5f, .9f, .9f, 15, 45); Q[S_Bell].Gem({ 51, 0, Side * 15 }, { 1.9f, 1.9f, 1.9f }, {}); }
			for (int I = 0; I < 5; ++I) { const float A0 = ToRad(180 + float(I) * 36), A1 = ToRad(216 + float(I) * 36); const FV3 P0{ 40 + std::cos(A0) * 9, 0, std::sin(A0) * 9.5f }, P1{ 40 + std::cos(A1) * 9, 0, std::sin(A1) * 9.5f }; for (float Y : { -1.4f, 1.4f }) Q[S_Bell].Sheet({ P0 + FV3{ 0, Y, 0 }, P1 + FV3{ 0, Y, 0 }, P1 + FV3{ 0, Y * .2f, 1.4f }, P0 + FV3{ 0, Y * .2f, 1.4f } }); }
			Q[S_Shard].Prism(Put(50, 0, 0, -90), 4, 3, 1.3f, 2.4f, 1.1f, 46); Q[S_Shard].Prism(Put(96, 0, 0, -90), 4, 2.4f, 1.1f, 1.7f, .9f, 40); Q[S_Shard].Prism(Put(136, 0, 0, -90), 4, 1.7f, .9f, 0, 0, 13);
		}
		SplitKnees(M); return M;
	}

	// The Religious Shrimp: a vestment over a shell, a halo that is not quite straight, and a crozier with a bell in its crook
	FModel BuildShrimp()
	{
		FModel M; M.BladeLength = 156; M.Grain = 2100;
		Node(M, ENode::Fixed, -1, {}, 1);
		{
			FPart* B = M.Nodes[0].Parts;
			// Overlapping shell plates down the back and chest
			for (int I = 0; I < 5; ++I) { const float K = float(I), W = 16.5f + 4.5f * std::sin((K + .6f) * .62f); Shell(B[I % 2 ? S_PrawnDark : S_Prawn], Put(-2 + K * .8f, 0, 76 + K * 10.5f, 6), 14, { { 0, W + 1.5f, W + 4.5f, -1 }, { 7, W + .6f, W + 3.4f, 0 }, { 13, W - 3, W - .6f, 0 } }); }
			// Vestment: a bone robe open over the shell, gold at every edge, with a banner-red stole
			Shell(B[S_Bone], Put(-1, 0, 40), 16, { { 0, 27, 30, -2 }, { 22, 22, 26, -1 }, { 44, 19.5f, 23, 0 }, { 62, 21.5f, 26, 0 }, { 80, 18.5f, 24, 0 }, { 87, 11, 13, 0 } }, 38, 322);
			Shell(B[S_Gold], Put(-1, 0, 39), 16, { { 0, 27.8f, 30.8f, -2 }, { 3.4f, 27.2f, 30.2f, -2 } }, 38, 322);
			for (float Side : { -1.f, 1.f })
			{
				B[S_Banner].Sheet({ { 17, Side * 15, 122 }, { 21.5f, Side * 7, 118 }, { 24, Side * 9, 60 }, { 23, Side * 18, 58 }, { 20, Side * 19, 100 } });
				B[S_Gold].Sheet({ { 24.6f, Side * 9, 64 }, { 24.6f, Side * 9, 59 }, { 23.6f, Side * 18, 57 }, { 23.6f, Side * 18, 62 } });
				Shell(B[S_Bell], Put(23.6f, Side * 12.8f, 70, -4), 8, { { 0, 1.2f, 3.6f, 0 }, { 2, 1.2f, 2.7f, 0 }, { 5, 1.2f, 2, 0 }, { 7, .4f, .6f, 0 } });	// a small bell sewn on each end
				Shell(B[S_Bone], Put(-1, Side * 22, 119, 0, 0, Side * -20), 10, { { -6, 11, 11, 0 }, { 1, 9.4f, 9.4f, 0 }, { 5, 4, 4, 0 } });
				Shell(B[S_Gold], Put(-1, Side * 22, 119, 0, 0, Side * -20), 10, { { -7.6f, 11.6f, 11.6f, 0 }, { -5.4f, 11.4f, 11.4f, 0 } });
				// Little swimming legs that show under the open robe
				for (int I = 0; I < 3; ++I) B[S_Prawn].Prism(Put(15 + float(I), Side * (3 + float(I) * 2.4f), 74 - float(I) * 9, -118 - float(I) * 9, Side * 10), 5, 2.2f, 2.2f, .5f, .5f, 14);
			}
			// Rope belt and a loop of prayer beads
			for (int I = 0; I < 2; ++I) Shell(B[S_Wax], Put(-.5f, 0, 82 + float(I) * 3), 14, { { 0, 21.4f, 25, 0 }, { 1.6f, 22.4f, 26, 0 }, { 3.2f, 21.4f, 25, 0 } });
			for (int I = 0; I < 13; ++I) { const float A = ToRad(-80 + float(I) * 160 / 12); Rivet(B[I == 6 ? S_Gold : S_Bark], { 25.4f, 15 + std::sin(A) * 7, 66 + 13 - std::cos(A) * 15 }, I == 6 ? 3.f : 1.9f); }
			// The tail: six plates curling down and forward, ending in a fan
			{
				FV3 At{ -14, 0, 88 }; float Turn = 118;
				for (int I = 0; I < 6; ++I)
				{
					const float K = float(I), R = 16.5f - K * 1.7f, Long = 15.5f - K * .7f;
					Shell(B[I % 2 ? S_PrawnDark : S_Prawn], Put(At.X, At.Y, At.Z, Turn), 12, { { -2, R * .86f, R * .9f, 0 }, { 3, R, R * 1.06f, 0 }, { Long * .8f, R * .94f, R, 0 }, { Long + 2, R * .78f, R * .82f, 0 } });
					At = At + Rotate({ Turn, 0, 0 }, { 0, 0, Long }); Turn += 13 + K * 2.6f;
				}
				for (int I = 0; I < 5; ++I)
				{
					const float S = float(I) - 2; const FTurn F{ Turn, 0, 0 };
					const auto P = [&](float Out, float Wide, float Up) { return At + Rotate(F, { Up, S * 5 + (S * .34f) * Out + Wide, Out }); };
					B[I % 2 ? S_PrawnDark : S_Prawn].Sheet({ P(-2, -2, 0), P(14, -6, 1.5f), P(25, -4, 0), P(28, 0, -1), P(25, 4, 0), P(14, 6, 1.5f), P(-2, 2, 0) });
				}
			}
			// Off arm: a wide sleeve and a claw, raised as if in blessing
			FPart* const Whole = B; FPart Hung[NumSlots]; B = Hung;
			Shell(B[S_Bone], Put(2, -25, 120, -150, 14), 9, { { 0, 8.4f, 8.4f, 0 }, { 14, 9, 9, 0 }, { 27, 11.6f, 11.6f, 0 } }); Shell(B[S_Gold], Put(2, -25, 120, -150, 14), 9, { { 25.4f, 11.7f, 11.7f, 0 }, { 28, 12.1f, 12.1f, 0 } });
			Shell(B[S_Prawn], Put(14, -29, 98, -52, -6), 8, { { 0, 5, 5, 0 }, { 14, 4.4f, 4.4f, 0 }, { 24, 6.4f, 5.4f, 0 } });
			Shell(B[S_Prawn], Put(33, -31, 113, -20, -6), 8, { { -3, 5, 4.4f, 0 }, { 6, 7.4f, 5, 0 }, { 15, 4.8f, 3.6f, 0 }, { 26, .6f, .6f, 2 } }); Shell(B[S_PrawnDark], Put(38, -31, 116, -46, -6), 7, { { 0, 3.4f, 3, 0 }, { 9, 3, 2.4f, 0 }, { 18, .4f, .4f, -2 } });
			B = Whole; HangArm(M, Hung, { 2, -25, 120 }, { 14, -29, 98 }, { 33, -31, 113 }); B = M.Nodes[0].Parts;
			Shell(B[S_PrawnDark], Put(0, 0, 122), 10, { { 0, 11, 12.4f, 0 }, { 8, 9.6f, 10.4f, 0 }, { 24, 8.6f, 8.6f, 0 } });
		}
		{
			// A long carapace with a spike over the eyes. The face is mostly patience.
			FNode& H = Node(M, ENode::Head, 0, { 2, 0, 137 }); FPart* Q = H.Parts;
			Shell(Q[S_Prawn], Put(-13, 0, 9, -84), 12, { { -4, 5, 5, 0 }, { 2, 10.6f, 10, 0 }, { 13, 13, 11.6f, 0 }, { 25, 11, 9.6f, 0 }, { 35, 7, 6.2f, 0 }, { 41, 2.6f, 2.8f, 0 } });
			Shell(Q[S_PrawnDark], Put(-14, 0, 9.4f, -84), 12, { { 9, 13.6f, 12.2f, 0 }, { 11, 13.9f, 12.5f, 0 }, { 13, 13.6f, 12.2f, 0 } });
			Q[S_PrawnDark].Prism(Put(6, 0, 19, -68), 4, 3, 2.4f, .3f, .3f, 34, 45);
			for (int I = 0; I < 4; ++I) Q[S_PrawnDark].Prism(Put(10 + float(I) * 5, 0, 22.4f + float(I) * 1.9f, 24), 4, 1.5f, .8f, .1f, .1f, 5.4f - float(I) * .7f, 45);
			for (float Side : { -1.f, 1.f })
			{
				Q[S_PrawnDark].Prism(Put(13, Side * 7, 14, -26, 0, Side * -34), 6, 2, 2, 1.7f, 1.7f, 8);
				Shell(Q[S_Dark], Put(16.8f, Side * 11.6f, 16.2f), 10, { { 0, 2, 2, 0 }, { 1.8f, 4.3f, 4.3f, 0 }, { 5.2f, 5.4f, 5.4f, 0 }, { 8.6f, 4.3f, 4.3f, 0 }, { 10.4f, 1.6f, 1.6f, 0 } }); Q[S_Shard].Gem({ 21.2f, Side * 13, 23.6f }, { 1.2f, 1.2f, 1.2f }, {});
				for (int I = 0; I < 3; ++I) Q[S_Prawn].Prism(Put(21 - float(I) * 5, Side * (2.4f + float(I)), 4 - float(I), 150 + float(I) * 9, 0, Side * 8), 5, 1.5f, 1.5f, .4f, .4f, 15 - float(I) * 2);
				// Short feelers, and the plates beside the mouth
				for (int I = 0; I < 2; ++I) Q[S_Prawn].Prism(Put(24, Side * 2.6f, 9, -62 + float(I) * 26, Side * (12 + float(I) * 10)), 4, 1, 1, .2f, .2f, 24);
				Q[S_PrawnDark].Sheet({ { 20, Side * 5, 7 }, { 28, Side * 11, 8 }, { 38, Side * 11, 9 }, { 33, Side * 5, 8 } });
			}
			// The halo: beaten gold, held up behind the head
			const int Rays = 24;
			for (int I = 0; I < Rays; ++I)
			{
				const auto P = [](float A, float R) { return FV3{ -15 + std::sin(A) * R * .12f, std::cos(A) * R, 17 + std::sin(A) * R }; };
				const float A0 = Tau * float(I) / Rays, A1 = Tau * float(I + 1) / Rays;
				Q[S_Gold].Sheet({ P(A0, 21.5f), P(A1, 21.5f), P(A1, 26), P(A0, 26) });
				if (I % 2 == 0) Q[S_Gold].Sheet({ P(A0 + .03f, 26), P(A1 - .03f, 26), P((A0 + A1) * .5f, I % 4 ? 30.f : 35.f) });
			}
			for (float Side : { -1.f, 1.f }) Q[S_Bell].Prism(Put(-13, Side * 5, 12, 0, 0, Side * -58), 4, .9f, .9f, .9f, .9f, 20);
		}
		for (int I = 0; I < 2; ++I)
		{
			const float Side = I ? 1.f : -1.f; FNode& L = Node(M, ENode::Leg, 0, { 0, Side * 9, 74 }, I); FPart* Q = L.Parts;
			Shell(Q[S_PrawnDark], Put(0, 0, -36), 8, { { 0, 4.4f, 4.4f, 0 }, { 18, 6.6f, 6.4f, 0 }, { 36, 8, 8, 0 } });
			Shell(Q[S_Prawn], Put(-1, 0, -70, -4), 8, { { 0, 3, 3, 0 }, { 18, 4.4f, 4.4f, 0 }, { 33, 5.4f, 5.4f, 0 }, { 38, 4, 4, 0 } });
			for (int K = 0; K < 3; ++K) Q[S_PrawnDark].Prism(Put(-1, 0, -70, -97, (float(K) - 1) * 26 + Side * 5), 5, 3, 2.6f, .5f, .5f, 19);
			Q[S_PrawnDark].Prism(Put(-2, 0, -70, 98), 5, 2.4f, 2.2f, .4f, .4f, 9);
		}
		// Two long feelers trail from the brow, and the robe hangs in torn strips
		for (int I = 0; I < 2; ++I)
		{
			const float Side = I ? 1.f : -1.f; FNode& F = Node(M, ENode::Strip, 1, { 22, Side * 4, 12 }, I + 30, { 0, Side * 14, 0 }); FPart& Q = F.Parts[S_Prawn];
			FV3 At{}; float Turn = -48;
			for (int K = 0; K < 9; ++K) { const float R = 1.35f - float(K) * .13f; Q.Prism(Put(At.X, At.Y, At.Z, Turn, Side * float(K) * 2), 4, R, R, R - .13f, R - .13f, 12.6f); At = At + Rotate({ Turn, Side * float(K) * 2, 0 }, { 0, 0, 12 }); Turn += 21; }
		}
		for (int I = 0; I < 8; ++I) { const float K = float(I) - 3.5f, Out = K < 0 ? -1.f : 1.f; Rag(Node(M, ENode::Strip, 0, { -8 - 5 * std::cos(K * .5f), K * 6.4f + Out * 4, 66 }, I, { -4, K * 14, 0 }).Parts[I % 3 == 1 ? S_Banner : S_Bone], 11, 40 + 11 * Hash(float(I) + 40), float(I) + 160); }
		{
			FPart Worn[NumSlots]; FPart* Q = Worn;
			Shell(Q[S_Bone], Put(0, 0, 0, -90), 9, { { 0, 8, 8, 0 }, { 14, 8.6f, 8.6f, 0 }, { 26, 11.6f, 11.6f, 0 } }); Shell(Q[S_Gold], Put(25, 0, 0, -90), 9, { { 0, 11.8f, 11.8f, 0 }, { 2.6f, 12.2f, 12.2f, 0 } });
			Shell(Q[S_Prawn], Put(20, 0, 0, -90), 8, { { 0, 5, 5, 0 }, { 12, 4.6f, 4.6f, 0 }, { 19, 6.6f, 5.6f, 0 }, { 24, 4, 4, 0 } });
			BendArm(M, Worn, { 5, 27, 118 }); Q = Node(M, ENode::Arm, 0, { 5, 27, 118 }).Parts;
			for (float Side : { -1.f, 1.f }) Q[S_PrawnDark].Prism(Put(39, Side * 4.4f, 0, -90, Side * -20), 5, 2.8f, 2.4f, .5f, .5f, 13);
			// Crozier: a long dark staff whose head curls round a bell
			Q[S_Bark].Prism(Put(-34, 0, 0, -90), 7, 1.8f, 1.8f, 2.2f, 2.2f, 152); Q[S_Gold].Gem({ -35, 0, 0 }, { 4, 2.8f, 2.8f }, {});
			for (float X : { 52.f, 88.f, 114.f }) Shell(Q[S_Gold], Put(X, 0, 0, -90), 8, { { 0, 3, 3, 0 }, { 1.6f, 3.8f, 3.8f, 0 }, { 3.2f, 3, 3, 0 } });
			FV3 Last{ 116, 0, 0 };
			for (int I = 1; I <= 14; ++I)
			{
				const float K = float(I) / 14, T = ToRad(-90 + K * 400), R = 19 - 10.5f * K; const FV3 Next{ 136 + std::sin(T) * -R * -1.f, 0, 17 - 17 * K * .2f + std::cos(T) * -R };
				const FV3 Way = Next - Last; const float Long = std::sqrt(Dot(Way, Way)), W = 2.9f - 1.4f * K;
				Q[S_Shard].Prism(Put(Last.X, 0, Last.Z, -std::atan2(Way.X, Way.Z) * 57.29578f), 5, W, W, W - .1f, W - .1f, Long + 1); Last = Next;
			}
			Shell(Q[S_Bell], Put(145, 0, 14, 90), 10, { { 0, .8f, .8f, 0 }, { 1.4f, 3, 3, 0 }, { 7, 4, 4, 0 }, { 10, 6, 6, 0 } }); Q[S_Dark].Gem({ 134, 0, 14 }, { 1.7f, 1.7f, 1.7f }, {});
		}
		SplitKnees(M); return M;
	}

	// A place whose Z runs along a line
	static FPlace Toward(FV3 At, FV3 Way) { Way = Unit(Way); FPlace P; P.At = At; P.Turn.Pitch = -std::acos(std::min(1.f, std::max(-1.f, Way.Z))) * 57.29578f; P.Turn.Yaw = std::atan2(Way.Y, Way.X) * 57.29578f; return P; }
	// A heavy signet ring. The finger runs along Z and the stone faces X. Every size is a share of the finger's radius.
	static void SignetRing(FPart* Q, const FPlace& P)
	{
		const auto On = [&](float A, float Z, float Lift) { return P.Apply({ std::cos(ToRad(A)) * (1.2f + Lift), std::sin(ToRad(A)) * (1.2f + Lift), Z }); };
		const auto Half = [](float A) { return .34f + .62f * std::pow(std::max(0.f, std::cos(ToRad(A))), .8f); };	// narrow under the finger, broad at the shoulders
		const int Around = 28; const FV3 Middle = P.Apply({});
		for (int I = 0; I < Around; ++I)
		{
			const float A = 360.f * float(I) / Around, C = 360.f * float(I + 1) / Around; const FV3 Out = On((A + C) * .5f, 0, 0) - Middle;
			for (const bool bIn : { false, true }) { const float L = bIn ? -.2f : 0.f; Q[S_Gold].Face({ On(A, -Half(A), L), On(C, -Half(C), L), On(C, Half(C), L), On(A, Half(A), L) }, bIn ? Out * -1.f : Out); }
			for (float S : { -1.f, 1.f })
			{
				Q[S_Gold].Face({ On(A, S * Half(A), -.2f), On(C, S * Half(C), -.2f), On(C, S * Half(C), .07f), On(A, S * Half(A), .07f) }, P.Apply({ 0, 0, S }) - Middle);
				Q[S_Gold].Face({ On(A, S * Half(A), .07f), On(C, S * Half(C), .07f), On(C, S * (Half(C) - .08f), .07f), On(A, S * (Half(A) - .08f), .07f) }, Out);	// a raised rim
			}
		}
		for (float S : { -1.f, 1.f })
		{
			// Each shoulder: dark enamel, two spread wings, a shield with a ruby in it, chevrons below
			const auto Mark = [&](int Slot, std::vector<FV3> Loop) { for (FV3& V : Loop) V = On(S * V.X, V.Y, V.Z); Q[Slot].Sheet(Loop); };
			for (int I = 0; I < 5; ++I) { const float A = 42 + float(I) * 14, C = A + 14; Mark(S_Dark, { { A, -Half(A) + .1f, .012f }, { C, -Half(C) + .1f, .012f }, { C, Half(C) - .1f, .012f }, { A, Half(A) - .1f, .012f } }); }
			for (float W : { -1.f, 1.f })
			{
				for (int F = 0; F < 4; ++F) { const float K = float(F); Mark(S_Gold, { { 50 + K * 4.5f, W * .1f, .05f }, { 46 + K * 6, W * (.64f - K * .08f), .05f }, { 49 + K * 6, W * (.66f - K * .08f), .05f }, { 53.5f + K * 4.5f, W * .1f, .05f } }); }
				for (int F = 0; F < 3; ++F) { const float K = float(F); Mark(S_Gold, { { 94 + K * 6, 0, .05f }, { 90 + K * 6, W * .3f, .05f }, { 93 + K * 6, W * .3f, .05f }, { 97 + K * 6, 0, .05f } }); }
			}
			Mark(S_Gold, { { 66, -.2f, .08f }, { 66, .2f, .08f }, { 78, .19f, .08f }, { 88, 0, .08f }, { 78, -.19f, .08f } });
			Q[S_Ruby].Gem(On(S * 74, 0, .12f), { .13f, .13f, .16f }, P.Turn);
			for (float W : { -1.f, 1.f }) Q[S_Ruby].Gem(On(S * 86, W * .27f, .06f), { .08f, .08f, .08f }, P.Turn);
		}
		// The crown: a stepped bezel, a dark channel set with rubies and gold, and one clear stone cut in facets
		const FTurn Up{ P.Turn.Pitch, P.Turn.Yaw, P.Turn.Roll }; const auto Top = [&](float X, float Y, float Z) { return P.Apply({ X, Y, Z }); };
		const auto Band = [&](int Slot, float X0, float R0, float X1, float R1, int N, bool bCap)
		{
			std::vector<FV3> Cap;
			for (int I = 0; I < N; ++I)
			{
				const float A = ToRad(360.f * float(I) / float(N)), C = ToRad(360.f * float(I + 1) / float(N)); const FV3 V = Top(X0, std::cos(A) * R0, std::sin(A) * R0), W = Top(X0, std::cos(C) * R0, std::sin(C) * R0), X = Top(X1, std::cos(C) * R1, std::sin(C) * R1), Y = Top(X1, std::cos(A) * R1, std::sin(A) * R1);
				Q[Slot].Face({ V, W, X, Y }, R0 == R1 || X1 > X0 ? (V + W + X + Y) * .25f - Top((X0 + X1) * .5f - .3f, 0, 0) : Top(1, 0, 0) - Top(0, 0, 0)); Cap.push_back(Y);
			}
			if (bCap) Q[Slot].Face(Cap, Top(1, 0, 0) - Top(0, 0, 0));
		};
		Band(S_Gold, .85f, .84f, 1.2f, 1.06f, 24, false); Band(S_Gold, 1.2f, 1.06f, 1.28f, 1.1f, 24, false); Band(S_Gold, 1.28f, 1.1f, 1.33f, 1.02f, 24, false);
		Band(S_Dark, 1.33f, 1.02f, 1.45f, .82f, 24, false); Band(S_Gold, 1.45f, .82f, 1.6f, .8f, 24, false); Band(S_Gold, 1.6f, .8f, 1.62f, .68f, 24, false);
		Band(S_Bone, 1.56f, .7f, 1.74f, .58f, 8, false); Band(S_Bone, 1.74f, .58f, 1.86f, .36f, 8, false); Band(S_Shard, 1.86f, .36f, 1.87f, .34f, 8, true);
		for (int I = 0; I < 18; ++I) { const float A = ToRad(float(I) * 20); Q[I % 3 ? S_Gold : S_Ruby].Gem(Top(1.43f, std::cos(A) * .93f, std::sin(A) * .93f), I % 3 ? FV3{ .05f, .06f, .09f } : FV3{ .12f, .12f, .12f }, Up); }
	}
	// The Curseborn: a hooded street fighter with a signet ring and a rope dart. Every movement is filmed, so the body is made of joints.
	FModel BuildCurseborn()
	{
		FModel M; M.BladeLength = 150; M.Grain = 3300; M.bJointed = true;
		Node(M, ENode::Fixed, -1, {}, 1);
		const auto Joint = [&](int Index) -> FPart* { return Node(M, ENode::Bone, 0, {}, Index).Parts; };
		{
			FPart* Q = Joint(B_Pelvis);
			Shell(Q[S_Trouser], Put(0, 0, -9), 12, { { 0, 10.5f, 15, 0 }, { 8, 12, 17, 0 }, { 20, 11, 15.5f, 0 } });
			// The rest of the rope, wound round the waist, with a bell knotted into it
			for (int I = 0; I < 3; ++I) Shell(Q[S_Wax], Put(0, 0, 3.5f + float(I) * 2.3f, 0, 0, float(I) * 3 - 3), 16, { { 0, 14, 18.4f, 0 }, { 1.2f, 14.8f, 19.2f, 0 }, { 2.4f, 14, 18.4f, 0 } });
			Shell(Q[S_Bell], Put(11, -13, -5), 10, { { 0, 3.8f, 3.8f, 0 }, { 1.8f, 3, 3, 0 }, { 5, 2.4f, 2.4f, 0 }, { 7, .6f, .6f, 0 } }); Q[S_Dark].Gem({ 11, -13, -5.4f }, { 1.1f, 1.1f, 1.1f }, {}); Q[S_Wax].Prism(Put(11, -13, 1.5f, 8), 5, .7f, .7f, .7f, .7f, 5);
		}
		{
			// A loose hoodie: heavy hem, a pouch, and folds that hang over the belt
			FPart* Q = Joint(B_Chest);
			Shell(Q[S_Hoodie], Put(0, 0, -41), 16, { { 0, 14, 18.6f, 0 }, { 5, 16.6f, 21.4f, .6f }, { 14, 15.6f, 20.6f, .8f }, { 26, 15.4f, 20.6f, .6f }, { 36, 14.4f, 20, 0 }, { 43, 11, 15.6f, -1 }, { 48, 7, 8.6f, -1 } });
			Shell(Q[S_HoodieDark], Put(0, 0, -44), 16, { { 0, 13.4f, 17.9f, 0 }, { 2, 14.6f, 19.2f, 0 }, { 4.6f, 14.2f, 18.8f, 0 } });
			Shell(Q[S_HoodieDark], Put(0, 0, -34), 7, { { 0, 17.8f, 20.6f, .8f }, { 9, 17.4f, 20, .8f }, { 14, 16.6f, 18.6f, .8f } }, -36, 36);
			for (int I = 0; I < 4; ++I) { const float K = float(I), Y = -13 + K * 8.4f; Q[S_HoodieDark].Sheet({ { 16.2f, Y, -17 + K }, { 16.5f, Y + 1.2f, -17 + K }, { 15.2f, Y * .75f + 1, -2 - K }, { 15, Y * .75f, -2 - K } }); }
			for (float Side : { -1.f, 1.f }) { Shell(Q[S_Hoodie], Put(0, Side * 14.4f, -3.5f, 0, 0, Side * -34), 10, { { -9, 7.4f, 7, 0 }, { -2, 8.6f, 8.2f, 0 }, { 4, 7, 6.6f, 0 }, { 7.4f, 2, 2, 0 } }); }
			// Drawstrings with gold tips, and the throat of the dark shirt
			for (float Side : { -1.f, 1.f }) { Q[S_Bone].Prism(Put(12.4f, Side * 4.4f, 1.5f, -170, Side * 6), 5, .6f, .6f, .6f, .6f, Side > 0 ? 19.f : 15.f); Q[S_Gold].Prism(Put(15.9f, Side * 4.8f, Side > 0 ? -17.f : -13.f, 180), 5, .8f, .8f, .7f, .7f, 3); }
			Shell(Q[S_Trouser], Put(1, 0, 1), 10, { { 0, 9, 9, 0 }, { 6, 6.4f, 6.6f, 0 } });
			// Loops of rope across the chest, pinned by a small bell
			for (int I = 0; I < 2; ++I) { FV3 Last{}; for (int J = 0; J <= 10; ++J) { const float K = float(J) / 10, Y = 15 - 30 * K; const FV3 V{ 16.6f + 2.2f * std::sin(K * 3.14159f), Y, 1 - 27 * K - float(I) * 2.6f }; if (J) { const FV3 W = V - Last; const float L = std::sqrt(Dot(W, W)); Q[S_Wax].Prism(Toward(Last, W), 5, 1.1f, 1.1f, 1.1f, 1.1f, L + .6f); } Last = V; } }
		}
		{
			FPart* Q = Joint(B_Head);
			// The face: tired, awake, and mostly in shadow
			Shell(Q[S_Skin], Put(.5f, 0, -5), 10, { { 0, 5, 5.2f, -2 }, { 7, 5, 5.2f, -1 } });
			Shell(Q[S_Skin], Put(1, 0, 1), 12, { { 0, 3.6f, 3.6f, 3.4f }, { 3, 6.4f, 5.6f, 1.8f }, { 8, 8.2f, 7, .6f }, { 14, 8.6f, 7.6f, .2f }, { 19, 8.2f, 7.2f, -.3f }, { 23.5f, 5.4f, 5, -1 } });
			Q[S_Skin].Face({ { 9.2f, 0, 15.4f }, { 12.6f, 0, 9.6f }, { 9.2f, 1.7f, 9 } }, { 0, 1, .2f }); Q[S_Skin].Face({ { 9.2f, 0, 15.4f }, { 12.6f, 0, 9.6f }, { 9.2f, -1.7f, 9 } }, { 0, -1, .2f }); Q[S_Skin].Face({ { 12.6f, 0, 9.6f }, { 9.2f, 1.7f, 9 }, { 9.2f, -1.7f, 9 } }, { 0, 0, -1 });
			Q[S_HoodieDark].Sheet({ { 9.4f, -2.3f, 6.1f }, { 9.4f, 2.3f, 6.1f }, { 9, 1.7f, 5.3f }, { 9, -1.7f, 5.3f } });	// mouth
			for (float Side : { -1.f, 1.f })
			{
				Q[S_Dark].Prism(Put(8.9f, Side * 1.5f, 15.9f, 0, 0, Side * -98), 4, .8f, .75f, .5f, .4f, 5);								// brow
				Q[S_Dark].Gem({ 8.4f, Side * 3.4f, 13.5f }, { .9f, 1.7f, 1 }, {}); Q[S_Shard].Gem({ 9.1f, Side * 3.3f, 13.5f }, { .5f, .7f, .55f }, {});
			}
			Shell(Q[S_Bark], Put(0, 0, 17.4f), 9, { { 0, 9.4f, 8.2f, 0 }, { 4, 9, 7.8f, -.4f }, { 7.4f, 5, 4.8f, -1.4f } }, -80, 80);	// hair under the hood's edge
			// The hood: wide, soft, a little peaked, folded at the neck
			Shell(Q[S_Hoodie], Put(-2, 0, -7), 18, { { 0, 12.4f, 14.6f, -.5f }, { 6, 12.8f, 13.6f, -1 }, { 14, 12.6f, 12.2f, -1 }, { 23, 12.6f, 12, -.6f }, { 29, 10.8f, 10.2f, -.8f }, { 34, 6.6f, 6, -2.6f }, { 37, 1, 1, -5 } }, 48, 312);
			Shell(Q[S_Hoodie], Put(-2, 0, 15.5f), 10, { { 4.6f, 13.8f, 12.2f, .2f }, { 8, 12.6f, 11.4f, -.2f }, { 12, 9.4f, 8.6f, -1.6f }, { 14.5f, 1, 1, -5 } }, -50, 50);
			for (float Side : { -1.f, 1.f }) { FV3 L[6] = { { 6.4f, Side * 10.4f, -6 }, { 6.4f, Side * 10.4f, 2 }, { 6.6f, Side * 9.6f, 10 }, { 7.6f, Side * 9.2f, 17 }, { 10.2f, Side * 5.6f, 20.6f }, { 11.8f, 0, 21.2f } }; for (int I = 0; I < 5; ++I) { const FV3 W = L[I + 1] - L[I]; const float Len = std::sqrt(Dot(W, W)); Q[S_HoodieDark].Prism(Toward(L[I], W), 6, 1.3f, 1.3f, 1.3f, 1.3f, Len + .8f); } }
			Shell(Q[S_Hoodie], Put(-2, 0, -9), 14, { { 0, 12.8f, 15.6f, -1 }, { 3, 14.6f, 17, -1.4f }, { 7, 13, 14.6f, -1.6f } }, 62, 298);
		}
		FPlace Ring;
		for (int I = 0; I < 2; ++I)
		{
			const float Side = I ? 1.f : -1.f;
			{
				FPart* Q = Joint(I ? B_UpperArmR : B_UpperArmL);
				Shell(Q[S_Hoodie], Put(0, 0, -6), 10, { { 0, 3.4f, 3.4f, 0 }, { 2.6f, 6.6f, 6.4f, 0 }, { 6, 7.9f, 7.7f, 0 }, { 12, 7.8f, 7.6f, 0 }, { 24, 7, 7, 0 }, { 35, 6.4f, 6.4f, 0 } });
			}
			{
				FPart* Q = Joint(I ? B_ForearmR : B_ForearmL);
				Shell(Q[S_Hoodie], Put(0, 0, -3), 10, { { 0, 5.6f, 5.6f, 0 }, { 5, 7, 6.8f, 0 }, { 15, 6.6f, 6.4f, 0 }, { 23, 6.8f, 6.4f, 0 }, { 25, 5, 4.8f, 0 } });
				Shell(Q[S_HoodieDark], Put(0, 0, 21), 10, { { 0, 5, 4.8f, 0 }, { 2, 5.3f, 5, 0 }, { 5, 4.7f, 4.4f, 0 } });
				if (!I) { Shell(Q[S_Dark], Put(0, 0, 25), 10, { { 0, 3.6f, 3.4f, 0 }, { 2.4f, 3.6f, 3.4f, 0 } }); Q[S_Dark].Box(Put(3, 0, 26.2f, -90), { 3.6f, 3.4f, 1.6f }, .85f); }	// the watch
				// A hand with four fingers and a thumb, half closed round the rope
				Shell(Q[S_Skin], Put(0, 0, 24), 10, { { 0, 2.3f, 2.8f, 0 }, { 3, 2.4f, 3.3f, 0 }, { 6.5f, 2.3f, 4.5f, .2f }, { 9.4f, 1.6f, 4.3f, .5f } });
				for (int F = 0; F < 4; ++F)
				{
					const float Y = (float(F) - 1.5f) * -Side * 2.1f, L = F == 0 || F == 2 ? 4.4f : F == 1 ? 4.8f : 3.6f; const FV3 A{ .5f, Y, 32.4f }; const FTurn T1{ 28, 0, 0 }, T2{ 96, 0, 0 }, T3{ 158, 0, 0 };
					const FV3 C = A + Rotate(T1, { 0, 0, L }), E = C + Rotate(T2, { 0, 0, L * .8f });
					Shell(Q[S_Skin], { A, T1, 1 }, 8, { { -1.4f, 1, 1, 0 }, { 0, 1.35f, 1.25f, 0 }, { L, 1.25f, 1.2f, 0 }, { L + .9f, .7f, .7f, 0 } }); Shell(Q[S_Skin], { C, T2, 1 }, 8, { { -.6f, .9f, .9f, 0 }, { .3f, 1.25f, 1.2f, 0 }, { L * .8f, 1.12f, 1.1f, 0 }, { L * .8f + .7f, .6f, .6f, 0 } }); Shell(Q[S_Skin], { E, T3, 1 }, 8, { { -.4f, .9f, .9f, 0 }, { .3f, 1.12f, 1.1f, 0 }, { L * .5f, .95f, .95f, 0 }, { L * .62f, .3f, .3f, 0 } });
					if (I && F == 2) Ring = { A + Rotate(T1, { 0, 0, L * .52f }), T1, 1.6f };
				}
				Q[S_Skin].Prism(Put(-.6f, Side * -3, 27.5f, 26, 0, Side * 42), 6, 1.3f, 1.3f, 1.1f, 1.1f, 4.6f); Q[S_Skin].Prism(Put(-2.6f, Side * -5.8f, 30.6f, 40, 0, Side * -8), 6, 1.1f, 1.1f, .8f, .8f, 4);
				if (I) for (int K = 0; K < 3; ++K) Shell(Q[S_Wax], Put(0, 0, 12.5f + float(K) * 2.2f, float(K) * 4 - 4), 10, { { 0, 6.6f, 6.4f, 0 }, { 1.1f, 7.5f, 7.3f, 0 }, { 2.2f, 6.6f, 6.4f, 0 } });	// rope wound on the sleeve
			}
			{
				FPart* Q = Joint(I ? B_ThighR : B_ThighL);
				Shell(Q[S_Trouser], Put(0, 0, -4), 10, { { 0, 8.6f, 8.4f, 0 }, { 10, 9.8f, 9.2f, 0 }, { 30, 8.6f, 8.2f, 0 }, { 49, 7.6f, 7.4f, 0 } });
			}
			{
				FPart* Q = Joint(I ? B_ShinR : B_ShinL);
				Shell(Q[S_Trouser], Put(0, 0, -4), 10, { { 0, 6, 6, 0 }, { 6, 7.8f, 7.6f, 0 }, { 24, 7.8f, 7.6f, -.6f }, { 35, 8.2f, 7.8f, -.6f }, { 38, 7, 6.8f, 0 } });
				Shell(Q[S_Bone], Put(0, 0, 31), 8, { { 0, 4.4f, 4.2f, 0 }, { 8, 4.6f, 4.6f, .4f } });
				for (int K = 0; K < 3; ++K) Shell(Q[S_Wax], Put(0, 0, 32.5f + float(K) * 1.9f, float(K) * 6 - 6), 8, { { 0, 4.6f, 4.4f, 0 }, { .8f, 5.1f, 4.9f, 0 }, { 1.6f, 4.6f, 4.4f, 0 } });
				// Bare-knuckle feet: wrapped, no boots
				Shell(Q[S_Bone], Put(-5.5f, 0, 43.4f, -90), 8, { { 0, 3.4f, 3.6f, 0 }, { 4, 4.4f, 4.4f, 0 }, { 12, 3.8f, 4.6f, -.8f }, { 19, 2.6f, 4.8f, -1.8f }, { 23.5f, 1.2f, 3.4f, -2.8f } });
			}
		}
		{ FPart* Q = Joint(B_ForearmR); M.Nodes.back().bCrisp = true; SignetRing(Q, Ring); }
		// A torn red sash and the hoodie's burnt back hem
		int Pelvis = 1, Chest = 2;
		for (int I = 0; I < 2; ++I) Rag(Node(M, ENode::Strip, Pelvis, { -3 + float(I) * 7, 17.5f, 5 }, I + 3, { -4, 70 + float(I) * 28, 0 }).Parts[S_Banner], 8, 46 + float(I) * 9, float(I) + 210);
		for (int I = 0; I < 5; ++I) { const float K = float(I) - 2; Rag(Node(M, ENode::Strip, Chest, { -13.5f + std::fabs(K) * 1.4f, K * 7, -39 }, I + 10, { -3, K * 13, 0 }).Parts[I % 2 ? S_HoodieDark : S_Hoodie], 9, 15 + 9 * Hash(float(I) + 71), float(I) + 230); }
		// Twenty-eight pieces of rope, then the dart: a gold head with the ring's own rubies, and a clear point
		for (int I = 0; I < NumRope; ++I)
		{
			FPart* Q = Joint(B_Rope + I); M.Nodes.back().bCrisp = true; Q[S_Bark].Prism(Put(0, 0, -.3f), 6, .55f, .55f, .55f, .55f, 9.6f);
			for (int K = 0; K < 6; ++K) for (int S = 0; S < 2; ++S)
			{
				const auto On = [&](float U) { const float A = (float(K) + U) * 1.0472f + float(S) * 3.14159f; return FV3{ std::cos(A) * .5f, std::sin(A) * .5f, (float(K) + U) * 1.5f }; };
				const FV3 A = On(-.1f), W = On(1.1f) - A; Q[S ? S_Wax : S_Bone].Prism(Toward(A, W), 5, .55f, .55f, .55f, .55f, std::sqrt(Dot(W, W)));	// the twist
			}
		}
		{
			FPart* Q = Joint(B_Dart); M.Nodes.back().bCrisp = true;
			Shell(Q[S_Gold], Put(0, 0, -2), 8, { { 0, 1.4f, 1.4f, 0 }, { 2, 2.4f, 2.4f, 0 }, { 4, 1.6f, 1.6f, 0 }, { 7, 2.8f, 2.8f, 0 }, { 9, 2.2f, 2.2f, 0 } });
			for (int I = 0; I < 4; ++I) { const FV3 O = Rotate({ 0, float(I) * 90, 0 }, { 1, 0, 0 }); Q[S_Ruby].Gem(FV3{ 0, 0, 5 } + O * 2.7f, { .8f, .8f, 1.1f }, {}); Q[S_Gold].Sheet({ O * 1.6f + FV3{ 0, 0, 2 }, O * 5.4f + FV3{ 0, 0, -3 }, O * 4.4f + FV3{ 0, 0, 2.6f }, O * 2 + FV3{ 0, 0, 6 } }); }
			Q[S_Shard].Prism(Put(0, 0, 6.5f), 4, 2.6f, 1.6f, 3.4f, 1.9f, 4); Q[S_Shard].Prism(Put(0, 0, 10.5f), 4, 3.4f, 1.9f, 0, 0, 15);
			for (int I = 0; I < 5; ++I) Q[S_Banner].Sheet({ { 0, float(I) - 2.5f, -1 }, { 0, float(I) - 1.5f, -1 }, { float(I % 2) * 3 - 1.5f, (float(I) - 2) * 2.4f, -13 - float(I % 3) * 3 } });	// a tassel
		}
		return M;
	}

	static FModel Hero(const std::string& Class) { FModel Other = BuildCast(Class); if (!Other.Nodes.empty()) return Other; return Class == "Zenks" ? BuildZenks() : Class == "Shrimp" ? BuildShrimp() : Class == "Curseborn" ? BuildCurseborn() : BuildUnbroken(); }
	FModel BuildHero(const std::string& Class)
	{
		FModel M = Hero(Class); float Long = 0; for (const FNode& N : M.Nodes) { if (N.Kind == ENode::Sleeve) Long = N.Long; if (N.Kind == ENode::Grip) Long = N.Pivot.X; }
		for (FNode& N : M.Nodes) if (N.Kind == ENode::Arm && N.Index == 0 && Long > 0) N.Long = Long;	// where along it the hand is
		return M;
	}
	// The Oracle you fight is the Oracle you can play, as he was before anyone found him: enormous
	static FModel Feasted() { FModel M = BuildHero("Oracle"); M.Tall = 1.8f; return M; }
	FModel BuildBoss(const std::string& Boss) { return Boss == "Glutton" ? Feasted() : Boss == "Jailer" ? BuildFoe(Boss) : Boss == "Vesna" ? BuildVesna() : Boss == "Corvane" ? BuildCorvane() : BuildOssric(); }
	// Vesna, the Lamplighter: a long leather coat, a wide hat, a rapier, and the lamp she kept
	FModel BuildVesna()
	{
		FModel M; M.BladeLength = 150; M.Grain = 1700;
		Node(M, ENode::Fixed, -1, {}, 1);
		{
			FPart* B = M.Nodes[0].Parts;
			Shell(B[S_Bone], Put(-1, 0, 84), 14, { { 0, 11.8f, 12.5f, 0 }, { 14, 12.8f, 13.5f, 0 }, { 28, 15, 16, 0 }, { 40, 12, 14, 0 }, { 46, 8, 9, 0 } });
			Shell(B[S_Leather], Put(-1, 0, 84), 18, { { 0, 14, 16, 0 }, { 12, 14.6f, 17, 0 }, { 28, 18, 22, 0 }, { 39, 15.6f, 20.5f, 0 }, { 47, 9.5f, 12, 0 } }, 24, 336);
			// The coat closes to the waist and flares to the ankle
			Shell(B[S_Leather], Put(-1, 0, 15), 20, { { 0, 37, 40, -5 }, { 26, 29, 32, -3 }, { 50, 20.5f, 23.5f, -1 }, { 70, 14.2f, 16.4f, 0 } }, 42, 318);
			Shell(B[S_LeatherDark], Put(-1, 0, 14), 20, { { 0, 37.8f, 40.8f, -5 }, { 5, 36.4f, 39.4f, -4.6f } }, 42, 318);
			Shell(B[S_LeatherDark], Put(-1, 0, 80), 16, { { 0, 15.6f, 17.8f, 0 }, { 4, 15.2f, 17.4f, 0 }, { 8, 14.9f, 17.2f, 0 } });
			B[S_Bell].Box(Put(14.4f, 0, 81), { 2.4f, 7, 6 }); B[S_Dark].Box(Put(15, 0, 82.2f), { 2.4f, 4, 3.6f });
			for (float Side : { -1.f, 1.f })
			{
				B[S_LeatherDark].Sheet({ { 12.6f, Side * 11, 128 }, { 17.6f, Side * 3.6f, 108 }, { 16.4f, Side * 4.6f, 90 }, { 15.4f, Side * 10, 94 }, { 15.6f, Side * 15.5f, 117 } });
				for (int I = 0; I < 5; ++I) Rivet(B[S_Bell], { 17 - std::fabs(float(I) - 3) * .5f, Side * (7.2f + float(I) * .7f), 92 + float(I) * 6.4f }, 1.3f);
				Shell(B[S_LeatherDark], Put(-1, Side * 21, 119, 0, 0, Side * -20), 10, { { -3, 9.4f, 9.6f, 0 }, { 2, 8.2f, 8.4f, 0 }, { 5, 4, 4, 0 } });
			}
			// High collar, a short oiled cape, and the lamps she throws hanging at her belt
			Shell(B[S_LeatherDark], Put(-1, 0, 125), 14, { { 0, 10, 11.5f, 0 }, { 8, 10.4f, 11.6f, -1 }, { 15, 12.6f, 13.6f, -2 } }, 48, 312); Shell(B[S_Bell], Put(-1, 0, 139.4f), 14, { { 0, 12.7f, 13.7f, -2 }, { 1.3f, 12.9f, 13.9f, -2 } }, 48, 312);
			Shell(B[S_LeatherDark], Put(-2, 0, 104), 18, { { 0, 21.5f, 27.5f, -3 }, { 12, 20, 25.5f, -1 }, { 22, 14, 18, 0 }, { 26, 10, 12, 0 } }, 62, 298);
			for (int I = 0; I < 3; ++I)
			{
				const float A = ToRad(118 + float(I) * 26), X = -1 + std::cos(A) * 18.5f, Y = std::sin(A) * 21, Z = 68 - float(I % 2) * 3;
				B[S_Bell].Prism(Put(X, Y, Z), 7, 3.8f, 3.8f, 3.8f, 3.8f, 1.6f); Shell(B[S_FlameCore], Put(X, Y, Z + 2), 7, { { 0, 1.6f, 1.6f, 0 }, { 3, 2, 2, 0 }, { 5.4f, .6f, .6f, 0 } });
				for (int K = 0; K < 4; ++K) { const float Q = Tau * float(K) / 4; B[S_FoeIron].Prism(Put(X + std::cos(Q) * 3.3f, Y + std::sin(Q) * 3.3f, Z + 1), 4, .55f, .55f, .55f, .55f, 8); }
				B[S_Bell].Prism(Put(X, Y, Z + 9), 7, 4.2f, 4.2f, .8f, .8f, 4);
			}
			B[S_PaleSkin].Prism(Put(0, 0, 127), 8, 5.4f, 5.4f, 5, 5, 13);
		}
		{
			FNode& H = Node(M, ENode::Head, 0, { 1, 0, 138 }); FPart* Q = H.Parts;
			Shell(Q[S_PaleSkin], Put(0, 0, -1), 14, { { 0, 4.6f, 4, 4 }, { 3.6f, 7.8f, 6.6f, 2.4f }, { 10, 10.4f, 8.8f, .6f }, { 18, 10.9f, 9.6f, 0 }, { 25, 8.6f, 8, 0 } });
			Q[S_PaleSkin].Prism(Put(9.8f, 0, 8.4f, -10), 4, 2, 1.5f, .7f, .7f, 5.6f, 45); Q[S_Banner].Box(Put(10, 0, 3.4f, 8), { 2.2f, 3.8f, 1.2f });
			for (float Side : { -1.f, 1.f })
			{
				Q[S_Hair].Box(Put(9.6f, Side * 4, 15, 14, 0, Side * -8), { 1.8f, 4.4f, 1 }); Q[S_Dark].Gem({ 9.7f, Side * 4, 12.2f }, { 1.2f, 1.9f, 1.05f }, {}); Q[S_FoeEye].Gem({ 10.5f, Side * 4, 12.2f }, { .6f, .7f, .7f }, {});
				Q[S_Hair].Prism(Put(6.4f, Side * 8.6f, 18, 184, 0, Side * 5), 5, 2.4f, 1.6f, .5f, .4f, 20);	// a loose lock by each cheek
			}
			Shell(Q[S_Hair], Put(-2, 0, -2), 14, { { -4, 7, 7.4f, -3 }, { 6, 9.6f, 9.8f, -1 }, { 16, 10.8f, 10.8f, 0 }, { 22, 10.4f, 10.2f, 0 } }, 62, 298);
			// One long braid, brought forward over the shoulder and tied with brass
			for (int I = 0; I < 8; ++I) { const float K = float(I); Q[S_Hair].Gem({ -4 + K * 2.6f - K * K * .05f, -9.4f - 3 * std::sin(K * .55f), 1 - K * 4.9f }, { 3.3f - K * .17f, 3.3f - K * .17f, 3.7f }, { I % 2 ? 18.f : -18.f, 0, 0 }); }
			Q[S_Bell].Prism(Put(12, -7.4f, -38), 6, 1.9f, 1.9f, 1.9f, 1.9f, 2.4f); Q[S_Hair].Prism(Put(12, -7.4f, -37, 180), 5, 1.9f, 1.9f, .3f, .3f, 8);
			// The hat: a wide flat brim, dipped a little at the front
			Shell(Q[S_Hat], Put(-1, 0, 18, -5), 24, { { 0, 11.4f, 10.6f, 0 }, { .4f, 28, 27, 0 }, { 2, 28.4f, 27.4f, 0 }, { 3, 12.4f, 11.6f, 0 } }); Shell(Q[S_LeatherDark], Put(-1, 0, 18, -5), 24, { { .2f, 28.2f, 27.2f, 0 }, { 2.3f, 28.9f, 27.9f, 0 } });
			Shell(Q[S_Hat], Put(-1, 0, 20, -5), 16, { { 0, 12.4f, 11.6f, 0 }, { 9, 11.7f, 10.9f, 0 }, { 16, 10.2f, 9.6f, 0 }, { 18, 3, 3, 0 } }); Shell(Q[S_Bell], Put(-1, 0, 21.4f, -5), 16, { { 0, 12.8f, 12, 0 }, { 4, 12.6f, 11.8f, 0 } });
		}
		for (int I = 0; I < 2; ++I)
		{
			const float Side = I ? 1.f : -1.f; FNode& L = Node(M, ENode::Leg, 0, { 0, Side * 8.4f, 76 }, I); FPart* Q = L.Parts;
			Shell(Q[S_Trouser], Put(0, 0, -36), 9, { { 0, 6, 6, 0 }, { 18, 8, 7.8f, 0 }, { 40, 9, 8.6f, 0 } });
			Shell(Q[S_LeatherDark], Put(0, 0, -72), 9, { { 0, 5, 4.8f, 0 }, { 14, 5.6f, 5.4f, 0 }, { 30, 7.2f, 7, 0 }, { 46, 8.2f, 8, 0 }, { 48, 8.7f, 8.5f, 0 } }); for (int K = 0; K < 2; ++K) Shell(Q[S_Bell], Put(0, 0, -58 + float(K) * 18), 9, { { 0, 6.4f + float(K) * 1.4f, 6.2f + float(K) * 1.4f, 0 }, { 1.6f, 6.5f + float(K) * 1.4f, 6.3f + float(K) * 1.4f, 0 } });
			Q[S_LeatherDark].Box(Put(5, 0, -76, 0, Side * 6), { 23, 8.6f, 7.6f }, .66f); Q[S_Dark].Box(Put(-5, 0, -76, 0, Side * 6), { 5, 6.6f, 5 });
		}
		for (int I = 0; I < 9; ++I) { const float D = 88 + float(I) * 23; const FV3 O = Rotate({ 0, D, 0 }, { 1, 0, 0 }); Rag(Node(M, ENode::Strip, 0, { -1 + O.X * 15, O.Y * 17.4f, 84 }, I, { -19, D + 180, 0 }).Parts[I % 2 ? S_Leather : S_LeatherDark], 13, 70 + 9 * Hash(float(I) + 50), float(I) + 200); }
		{
			FNode& A = Node(M, ENode::Arm, 0, { 4, 22, 119 }); FPart* Q = A.Parts;
			Shell(Q[S_Leather], Put(0, 0, 0, -90), 9, { { 0, 7, 7, 0 }, { 14, 6, 6, 0 }, { 24, 5.4f, 5.4f, 0 } }); Shell(Q[S_LeatherDark], Put(21, 0, 0, -90), 9, { { 0, 6.2f, 6.2f, 0 }, { 11, 8, 8, 0 } }); Shell(Q[S_Bell], Put(31, 0, 0, -90), 9, { { 0, 8.1f, 8.1f, 0 }, { 1.2f, 8.2f, 8.2f, 0 } });
			Q[S_LeatherDark].Box(Put(34, 0, 0, -90), { 6, 6.6f, 7.6f }, .9f); for (int I = 0; I < 4; ++I) Q[S_LeatherDark].Box(Put(36.6f + float(I) * 2, 0, -3.2f, 0), { 1.8f, 6.4f, 3.6f }, .9f);
			// Rapier with a swept guard
			Q[S_Bell].Gem({ 29, 0, 0 }, { 2.6f, 2.6f, 2.6f }, {}); Shell(Q[S_Dark], Put(31, 0, 0, -90), 6, { { 0, 1.5f, 1.5f, 0 }, { 14, 1.7f, 1.7f, 0 } });
			Shell(Q[S_Bell], Put(45, 0, 0, -90), 14, { { 0, 7.6f, 7.6f, 0 }, { 1.2f, 7.2f, 7.2f, 0 }, { 3, 2.6f, 2.6f, 0 } });
			for (float Side : { -1.f, 1.f }) { Q[S_Bell].Prism(Put(47, 0, 0, Side > 0 ? -12.f : 192.f), 4, 1.3f, 1.3f, .7f, .7f, 13, 45); Q[S_Bell].Gem({ 49.6f, 0, Side * 12.8f }, { 1.6f, 1.6f, 1.6f }, {}); }
			for (int I = 0; I < 5; ++I) { const float A0 = ToRad(180 + float(I) * 36), A1 = ToRad(216 + float(I) * 36); const FV3 P0{ 38 + std::cos(A0) * 8.4f, 0, std::sin(A0) * 8 }, P1{ 38 + std::cos(A1) * 8.4f, 0, std::sin(A1) * 8 }; for (float Y : { -1.2f, 1.2f }) Q[S_Bell].Sheet({ P0 + FV3{ 0, Y, 0 }, P1 + FV3{ 0, Y, 0 }, P1 + FV3{ 0, Y * .2f, 1.3f }, P0 + FV3{ 0, Y * .2f, 1.3f } }); }
			Q[S_Mail].Prism(Put(48, 0, 0, -90), 4, 2.6f, 1.2f, 2.1f, 1, 48); Q[S_Mail].Prism(Put(96, 0, 0, -90), 4, 2.1f, 1, 1.5f, .8f, 42); Q[S_Mail].Prism(Put(138, 0, 0, -90), 4, 1.5f, .8f, 0, 0, 13);
		}
		{
			FNode& A = Node(M, ENode::Arm, 0, { 4, -22, 119 }, 1, { 0, -16, 0 }); FPart* Q = A.Parts;
			Shell(Q[S_Leather], Put(0, 0, 0, -90), 9, { { 0, 7, 7, 0 }, { 14, 6, 6, 0 }, { 24, 5.4f, 5.4f, 0 } }); Shell(Q[S_LeatherDark], Put(21, 0, 0, -90), 9, { { 0, 6.2f, 6.2f, 0 }, { 11, 8, 8, 0 } }); Shell(Q[S_Bell], Put(31, 0, 0, -90), 9, { { 0, 8.1f, 8.1f, 0 }, { 1.2f, 8.2f, 8.2f, 0 } });
			Q[S_LeatherDark].Box(Put(34, 0, 0, -90), { 7, 7, 7.6f }, .9f);
		}
		{
			// The lamp on its pole. Its glass is the Shard color, so it can be put out
			FNode& A = Node(M, ENode::Arm, int(M.Nodes.size()) - 1, { 38, 0, 0 }, 2); FPart* Q = A.Parts;
			Q[S_Bark].Prism(Put(0, 0, -66), 7, 1.5f, 1.5f, 1.4f, 1.4f, 140); Q[S_Bell].Prism(Put(0, 0, -72, 0), 7, .4f, .4f, 1.9f, 1.9f, 7); for (float Z : { -6.f, 7.f, 58.f }) Q[S_Bell].Prism(Put(0, 0, Z), 7, 2, 2, 2, 2, 2);
			Q[S_FoeIron].Prism(Put(0, 0, 72, -68), 5, 1.2f, 1.2f, .9f, .9f, 15); Q[S_FoeIron].Prism(Put(13.6f, 0, 70), 4, .6f, .6f, .6f, .6f, 8);
			const float X = 13.6f, Z = 44;
			Shell(Q[S_Bell], Put(X, 0, Z), 8, { { 0, 5, 5, 0 }, { 1.4f, 7.6f, 7.6f, 0 }, { 3, 7.6f, 7.6f, 0 } }); Shell(Q[S_Shard], Put(X, 0, Z + 3), 8, { { 0, 5.2f, 5.2f, 0 }, { 7, 6, 6, 0 }, { 15, 4.8f, 4.8f, 0 } });
			for (int I = 0; I < 8; ++I) { const float T = Tau * float(I) / 8; Q[S_FoeIron].Prism(Put(X + std::cos(T) * 7, std::sin(T) * 7, Z + 2), 4, .6f, .6f, .6f, .6f, 17); }
			Shell(Q[S_Bell], Put(X, 0, Z + 18), 8, { { 0, 8.8f, 8.8f, 0 }, { 1.4f, 8.6f, 8.6f, 0 }, { 7, 2.6f, 2.6f, 0 }, { 9, 1, 1, 0 } });
		}
		return M;
	}
	// A crozier that ends in a scythe: a crooked pole, a gold collar with a skull, and one long crescent
	void AddScythe(FPart& Pole, FPart& Trim, FPart& Blade, const FPlace& Place)
	{
		const auto Lay = [&](float X, float Y, float Pitch, float Yaw) { FPlace P = Place; P.At = Place.Apply({ X, Y, 0 }); P.Turn = { Place.Turn.Pitch + Pitch, Place.Turn.Yaw + Yaw, Place.Turn.Roll }; return P; };
		const auto Rod = [&](FPart& Q, FV3 From, FV3 To, float R0, float R1, int Sides)
		{
			const FV3 A = Place.Apply(From), E = Place.Apply(To), Way = Unit(E - A), Up = Unit(Place.Apply({ 0, 0, 1 }) - Place.Apply({})), S = Unit(Cross(Way, Up)), U = Cross(S, Way);
			for (int I = 0; I < Sides; ++I)
			{
				const float A0 = Tau * float(I) / float(Sides), A1 = Tau * float(I + 1) / float(Sides); const FV3 D0 = S * std::cos(A0) + U * std::sin(A0), D1 = S * std::cos(A1) + U * std::sin(A1);
				Q.Face({ A + D0 * R0, A + D1 * R0, E + D1 * R1, E + D0 * R1 }, D0 + D1); Q.Tri(A, A + D0 * R0, A + D1 * R0, Way * -1.f); Q.Tri(E, E + D0 * R1, E + D1 * R1, Way);
			}
		};
		Rod(Pole, { -112, 0, 0 }, { -30, 2, 0 }, 3, 3.6f, 7); Rod(Pole, { -30, 2, 0 }, { 60, 1, 0 }, 3.6f, 3.4f, 7); Rod(Pole, { 60, 1, 0 }, { 168, 4, 0 }, 3.4f, 4, 7);
		Rod(Trim, { -124, 0, 0 }, { -110, 0, 0 }, .6f, 4.4f, 7); for (float X : { -34.f, 22.f, 118.f }) Rod(Trim, { X, 2, 0 }, { X + 6, 2, 0 }, 5, 5, 8);
		Rod(Trim, { 150, 3.6f, 0 }, { 170, 4, 0 }, 5.6f, 7.4f, 8); Trim.Gem(Lay(176, 4, 0, 0).At, { 9, 9, 9 }, Place.Turn);
		// The crescent curls back over the hand that swings it. The crook on the other side is a bishop's
		const int N = 12; std::vector<FV3> Out, In;
		for (int I = 0; I <= N; ++I)
		{
			const float K = float(I) / N, A = ToRad(-4 + 112 * K), R = 122.f, Wide = 27 * std::pow(1 - K, .62f) * (.8f + .5f * K);
			const FV3 C{ 176 - R, 4, 0 }; const FV3 D{ std::cos(A), -std::sin(A), 0 };
			Out.push_back(C + FV3{ D.X * R, D.Y * R, 0 }); In.push_back(C + FV3{ D.X * (R - Wide), D.Y * (R - Wide), 0 });
		}
		for (int I = 0; I < N; ++I) for (const float Side : { -1.f, 1.f })
		{
			const FV3 Up{ 0, 0, Side }, Thick{ 0, 0, Side * 1.9f }; const FV3 M0 = Out[size_t(I)] * .65f + In[size_t(I)] * .35f, M1 = Out[size_t(I) + 1] * .65f + In[size_t(I) + 1] * .35f;
			const FV3 N0 = Place.Apply(Up) - Place.Apply({}); const auto At = [&](FV3 V) { return Place.Apply(V); };
			Blade.Face({ At(Out[size_t(I)] + Thick), At(Out[size_t(I) + 1] + Thick), At(M1 + Thick), At(M0 + Thick) }, N0);
			Blade.Face({ At(M0 + Thick), At(M1 + Thick), At(In[size_t(I) + 1]), At(In[size_t(I)]) }, N0);
			const FV3 Back = Unit(Out[size_t(I)] - FV3{ 54, 4, 0 }); if (Side > 0) Trim.Face({ At(Out[size_t(I)] + Thick), At(Out[size_t(I) + 1] + Thick), At(Out[size_t(I) + 1] - Thick), At(Out[size_t(I)] - Thick) }, Place.Apply(Back) - Place.Apply({}));
		}
		FV3 Was{ 170, 8, 0 }; for (int I = 1; I <= 9; ++I) { const float K = float(I) / 9, A = ToRad(-20 + 330 * K), R = 25 - 13 * K; const FV3 Now{ 176 + std::sin(A) * R, 34 - std::cos(A) * R, 0 }; Rod(Trim, Was, Now, 3.4f - 1.6f * K, 3.2f - 1.6f * K, 6); Was = Now; }
	}
	// Corvane, the Ossuary Saint: a starved giant in grave-green vestments, crowned with candles, carrying the harvest
	FModel BuildCorvane()
	{
		FModel M; M.BladeLength = 230; M.Grain = 2300; M.Glass = { 0, 0, -58 };
		Node(M, ENode::Fixed, -1, {}, 1);
		const auto Skull = [](FPart* Q, FV3 At, float Yaw, float Size, float Tilt = 0)
		{
			const FPlace P{ At, { Tilt, Yaw, 0 }, Size }; const auto On = [&](float X, float Y, float Z, FTurn T = {}) { return FPlace{ P.Apply({ X, Y, Z }), { T.Pitch + Tilt, T.Yaw + Yaw, T.Roll }, Size }; };
			Shell(Q[S_Bone], P, 11, { { -1, 4, 3.4f, 3.6f }, { 2.4f, 6.4f, 5, 2 }, { 6, 7.6f, 6.6f, 0 }, { 11, 8, 7, -.6f }, { 14.6f, 5.6f, 5, -1 }, { 16, 2, 2, -1 } });
			for (float Side : { -1.f, 1.f }) Q[S_Dark].Gem(On(6.6f, Side * 2.9f, 7).At, { 1.9f * Size, 2 * Size, 2.1f * Size }, { Tilt, Yaw, 0 });
			Q[S_Dark].Gem(On(7.7f, 0, 3.6f).At, { 1.1f * Size, .9f * Size, 1.3f * Size }, { Tilt, Yaw, 0 });
		};
		{
			FPart* Q = M.Nodes[0].Parts;
			// Vestments falling straight to the floor, split at the breast over bare ribs
			Shell(Q[S_Vestment], Put(-4, 0, 3), 24, { { 0, 78, 88, -6 }, { 28, 62, 72, -4 }, { 70, 50, 59, -2 }, { 116, 41, 50, 0 }, { 146, 37, 46, 0 } });
			Shell(Q[S_VestmentDark], Put(-4, 0, 149), 22, { { 0, 36.5f, 45.5f, 0 }, { 30, 37, 50, -1 }, { 62, 34, 52, -3 }, { 78, 24, 36, -5 } }, 40, 320);
			for (int I = 1; I < 11; ++I) { const float D = float(I) * 30 + 15; const FV3 O = Rotate({ 0, D, 0 }, { 1, 0, 0 }); Q[I % 2 ? S_Vestment : S_VestmentDark].Prism(Put(-9 + O.X * 77, O.Y * 87, 2, 14, D), 4, 5, 15, 2.4f, 6, 142, 45); }
			Shell(Q[S_Gold], Put(-4, 0, 2), 24, { { 0, 79.5f, 89.5f, -6 }, { 5, 76, 86, -5.6f } });
			for (int I = 0; I < 24; I += 2) { const float A = Tau * float(I) / 24; Q[S_Gold].Gem({ -9.4f + std::cos(A) * 73, std::sin(A) * 83, 15 }, { 1.8f, 1.8f, 4.4f }, {}); }
			// A gold stole in two long tails, worn thin, with dark crosses
			for (float Side : { -1.f, 1.f })
			{
				const float Mid = Side * 21, A0 = Mid - 8, A1 = Mid + 8;
				Shell(Q[S_Gold], Put(-4, 0, 31), 3, { { 0, 64.5f, 74.5f, -4 }, { 42, 52.6f, 61.6f, -2 }, { 88, 43.4f, 52.4f, 0 }, { 120, 39.4f, 48.4f, 0 } }, A0, A1);
				for (int I = 0; I < 3; ++I)
				{
					const float Z = 52 + float(I) * 38, R = 1 - (Z - 31) / 118 * .37f, A = ToRad(Mid); const FV3 C{ -6 + std::cos(A) * (66 * R + 1.5f), std::sin(A) * (76 * R + 1.5f), Z };
					Q[S_VestmentDark].Box({ C, { 14, Mid, 0 }, 1 }, { 2, 3.4f, 17 }); Q[S_VestmentDark].Box({ C + FV3{ -2.6f * std::cos(A), -2.6f * std::sin(A), 10 }, { 14, Mid, 0 }, 1 }, { 2, 11, 3.4f });
				}
				for (int I = 0; I < 4; ++I) { const float A = ToRad(A0 + 2 + float(I) * 4); Q[S_Gold].Prism(Put(-8 + std::cos(A) * 66, std::sin(A) * 76, 33, 176), 3, 1.6f, 1.6f, .3f, .3f, 13); }
			}
			// The ribcage: a hollow dark, a spine, and ribs that curve round to a cracked breastbone
			Shell(Q[S_EclipseDisc], Put(-6, 0, 146), 12, { { 0, 24, 31, 0 }, { 34, 25, 34, 0 }, { 66, 20, 30, 0 } });
			for (int I = 0; I < 7; ++I)
			{
				const float K = float(I), Z = 151 + K * 9.4f, W = 27 + 11 * std::sin((K + 1.2f) / 8.4f * Tau * .5f);
				for (float Side : { -1.f, 1.f })
				{
					FV3 Was{}; for (int J = 0; J <= 6; ++J)
					{
						const float A = ToRad(Side * (7 + float(J) * 18)), Drop = float(J) * 1.9f - 3; const FV3 Now{ -4 + std::cos(A) * W * .94f, std::sin(A) * W, Z + Drop };
						if (J) { const FV3 V = Now - Was; const float L = std::sqrt(V.X * V.X + V.Y * V.Y + V.Z * V.Z); Q[S_Bone].Box(Put((Now.X + Was.X) * .5f, (Now.Y + Was.Y) * .5f, (Now.Z + Was.Z) * .5f, std::asin(V.Z / L) / ToRad(1), std::atan2(V.Y, V.X) / ToRad(1)), { L + 1.6f, 3, 4.4f }); }
						Was = Now;
					}
				}
			}
			for (int I = 0; I < 5; ++I) Q[S_Bone].Gem({ 31.5f - std::fabs(float(I) - 2.4f) * 1.4f, 0, 164 + float(I) * 10 }, { 3.6f, 4.6f, 6.6f }, {});
			for (float Side : { -1.f, 1.f }) Q[S_Bone].Prism(Put(24, Side * 3, 215, -10, 0, Side * -80), 6, 2.8f, 2.8f, 3.6f, 3.6f, 38);
			// Rope, relics and keys at the waist
			for (int I = 0; I < 2; ++I) Shell(Q[S_Bark], Put(-4, 0, 143 + float(I) * 6), 18, { { 0, 38, 47, 0 }, { 2.6f, 41, 50, 0 }, { 5.2f, 38, 47, 0 } });
			Skull(Q, { 40, 0, 126 }, 0, 1.15f, 8); for (int I = 0; I < 2; ++I) Q[S_Bark].Prism(Put(37, I ? 11.f : -11.f, 144, 176), 5, 1.6f, 1.6f, 1.2f, 1.2f, 46);
			Skull(Q, { 27, 33, 122 }, 46, .85f, 8); Skull(Q, { 27, -33, 120 }, -46, .85f, 8);
			// Shoulders: a stiff cope with a gold edge, hung with finger bones, skulls sewn along its rim
			Shell(Q[S_Vestment], Put(-6, 0, 186), 20, { { 0, 47, 71, -4 }, { 14, 45, 67, -3 }, { 30, 36, 54, -1 }, { 44, 21, 28, 2 }, { 50, 15, 17, 3 } }, 34, 326);
			Shell(Q[S_Gold], Put(-6, 0, 184), 20, { { 0, 48, 72.4f, -4 }, { 5, 47.4f, 71.4f, -4 } }, 34, 326);
			Shell(Q[S_Gold], Put(-6, 0, 230), 16, { { 0, 21.6f, 27, 2 }, { 4, 18.6f, 22.4f, 3 } }, 34, 326);
			for (int I = 0; I < 17; ++I) { const float D = 42 + float(I) * 17.3f, A = ToRad(D); Q[S_Bone].Prism(Put(-10 + std::cos(A) * 47, std::sin(A) * 71, 186, 180), 5, 1.5f, 1.5f, 2, 2, 9 + 8 * Hash(float(I) + 3)); Q[S_Bone].Gem({ -10 + std::cos(A) * 47, std::sin(A) * 71, 174 - 8 * Hash(float(I) + 3) }, { 2, 2, 5 }, {}); }
			for (float Side : { -1.f, 1.f }) for (int I = 0; I < 3; ++I) Skull(Q, { -4 - float(I) * 15 + (I ? 0.f : 6.f), Side * (62 - float(I) * 6), 208 - float(I) * 2 }, Side * (52 + float(I) * 28), 1.2f - float(I) * .1f, 10);
			// Long bones fan out behind the shoulders
			for (int I = 0; I < 9; ++I) { const float R = (float(I) - 4) * 21, L = 74 - std::fabs(float(I) - 4) * 5; const FPlace P = Put(-40, 0, 214, 6, 0, -R); Q[S_Bone].Prism(P, 6, 3.4f, 3.4f, 2.6f, 2.6f, L); for (float Side : { -1.f, 1.f }) Q[S_Bone].Gem(P.Apply({ 0, Side * 2.6f, L }), { 3.4f, 3.8f, 4 }, P.Turn); }
			Q[S_Bone].Prism(Put(-3, 0, 222, -8), 7, 5.6f, 5.6f, 4.6f, 4.6f, 24);
		}
		{
			FNode& H = Node(M, ENode::Head, 0, { 4, 0, 243 }); FPart* Q = H.Parts;
			// A long starved skull under a bishop's mitre
			Shell(Q[S_Bone], Put(0, 0, 0), 14, { { 6, 10.4f, 9, 3.4f }, { 12, 13.4f, 12.4f, 1.4f }, { 20, 14.6f, 13.6f, 0 }, { 30, 14.8f, 13.6f, -.6f }, { 38, 12, 11, -1 } });
			Q[S_Bone].Box(Put(12.6f, 0, 7.4f, 4), { 8, 12.6f, 9 }, .86f);
			for (float Side : { -1.f, 1.f })
			{
				Q[S_EclipseDisc].Gem({ 13.2f, Side * 5.7f, 19.4f }, { 3.6f, 4.4f, 5 }, { 0, 0, Side * 12 }); Q[S_GraveFire].Gem({ 16.9f, Side * 5.5f, 19 }, { 1.7f, 2.1f, 2.3f }, {});
				Q[S_Bone].Box(Put(14, Side * 5.8f, 25.4f, 10, Side * 8, Side * -14), { 4, 9, 3 }); Q[S_Bone].Box(Put(11.4f, Side * 9.4f, 12.8f, 0, Side * 34, Side * 10), { 7, 3.6f, 3.8f });
				Q[S_Bone].Box(Put(6.4f, Side * 8.4f, 1, 24, Side * 10), { 13, 2.6f, 8 });
			}
			Q[S_EclipseDisc].Gem({ 15.4f, 0, 13 }, { 2.4f, 2, 3.4f }, {});
			Q[S_Bone].Box(Put(12.4f, 0, -4.4f, 10), { 7, 11.4f, 5.6f }, .86f);			// the jaw hangs open
			for (int I = 0; I < 6; ++I) { const float Y = (float(I) - 2.5f) * 1.9f; Q[S_Wax].Box(Put(16.2f - std::fabs(Y) * .24f, Y, 2.3f), { 1.7f, 1.5f, 3.4f }); Q[S_Wax].Box(Put(15.4f - std::fabs(Y) * .24f, Y, -.9f, 10), { 1.7f, 1.4f, 2.6f }); }
			Shell(Q[S_VestmentDark], Put(-2, 0, -4), 14, { { -14, 19, 21, -4 }, { 4, 15.6f, 15.6f, -2 }, { 24, 16.8f, 15.8f, -1 }, { 36, 16.4f, 15.4f, -1 } }, 62, 298);
			// The mitre: two tall points, front and back, with a dark cleft between
			for (const float Way : { 1.f, -1.f })
			{
				const FPlace P{ { 0, 0, 32 }, { Way * -5, Way > 0 ? 0.f : 180.f, 0 }, 1 }; const auto On = [&](FV3 V) { return P.Apply(V); };
				const FV3 L[] = { { 0, -16.6f, 0 }, { 0, -19, 26 }, { 1, -11.6f, 52 }, { 3, 0, 74 }, { 1, 11.6f, 52 }, { 0, 19, 26 }, { 0, 16.6f, 0 } };
				const float Out[] = { 16.4f, 18, 13, 3.6f, 13, 18, 16.4f };
				for (int I = 0; I < 3; ++I) { const FV3 A = L[I], C = L[6 - I], D = L[I + 1], E = L[5 - I], FA{ Out[I], 0, A.Z }, FD{ Out[I + 1], 0, D.Z }; Q[S_Vestment].Face({ On(A), On(FA), On(FD), On(D) }, On({ 1, -1, 0 }) - On({})); Q[S_Vestment].Face({ On(C), On(FA), On(FD), On(E) }, On({ 1, 1, 0 }) - On({})); Q[S_VestmentDark].Face({ On(A), On(C), On(E), On(D) }, On({ -1, 0, 0 }) - On({})); }
				for (int I = 0; I < 3; ++I) { const FV3 D = FV3{ Out[I + 1], 0, L[I + 1].Z } - FV3{ Out[I], 0, L[I].Z }; Q[S_Gold].Box({ On({ (Out[I] + Out[I + 1]) * .5f + .6f, 0, (L[I].Z + L[I + 1].Z) * .5f }), { P.Turn.Pitch - std::atan2(D.X, D.Z) / ToRad(1), P.Turn.Yaw, 0 }, 1 }, { 2, 5, std::sqrt(D.X * D.X + D.Z * D.Z) + 1 }); }
				for (const float Side : { -1.f, 1.f }) for (int I = 1; I < 3; ++I) { const FV3 A = L[I], D = L[I + 1], Mid{ (A.X + D.X) * .5f, (A.Y + D.Y) * .5f * Side, (A.Z + D.Z) * .5f }; Q[S_Gold].Box({ On(Mid), { P.Turn.Pitch, P.Turn.Yaw, Side * std::atan2(D.Y - A.Y, D.Z - A.Z) / ToRad(1) * (Way > 0 ? -1.f : -1.f) }, 1 }, { 2.6f, 2.4f, std::hypot(D.Y - A.Y, D.Z - A.Z) + 1.4f }); }
				Q[S_Gold].Box({ On({ Out[1] + .7f, 0, 30 }), P.Turn, 1 }, { 2.4f, 19, 4.6f }); Q[S_GraveFire].Gem(On({ Out[1] + 2, 0, 30 }), { 1.6f, 2.6f, 3.4f }, P.Turn);
			}
			Shell(Q[S_Gold], Put(0, 0, 31), 16, { { 0, 17.4f, 17.4f, 0 }, { 6.6f, 17.9f, 18, 0 } }); for (int I = 0; I < 8; ++I) { const float A = Tau * (float(I) + .5f) / 8; Rivet(Q[S_Bone], { std::cos(A) * 18, std::sin(A) * 18, 34.4f }, 2.1f); }
		}
		{
			// The nimbus: an iron wheel of grave candles that turns behind his head
			FNode& W = Node(M, ENode::Halo, 0, { -24, 0, 276 }); FPart* Q = W.Parts;
			const int N = 24; for (int I = 0; I < N; ++I) { const FTurn T{ 0, 0, float(I) * 360 / N }; Q[S_Gold].Box({ Rotate(T, { 0, 0, 55 }), T, 1 }, { 3.4f, 15.6f, 4 }); Q[S_FoeIron].Box({ Rotate(T, { 0, 0, 47 }), T, 1 }, { 2.4f, 13.4f, 2.4f }); }
			for (int I = 0; I < 8; ++I)
			{
				const float D = float(I) * 45; const FPlace P{ Rotate({ 0, 0, -D }, { 0, 0, 57 }), { 0, 0, -D }, 1 };
				Q[S_FoeIron].Prism(FPlace{ Rotate({ 0, 0, -D }, { 0, 0, 20 }), { 0, 0, -D }, 1 }, 4, 1.5f, 1.5f, 1.5f, 1.5f, 38);
				Shell(Q[S_Gold], P, 8, { { 1, 3, 3, 0 }, { 5, 7, 7, 0 }, { 6.6f, 7, 7, 0 } }); Shell(Q[S_Wax], P, 7, { { 5, 4.6f, 4.6f, 0 }, { 23, 4, 4, 0 }, { 25, 4.6f, 4.6f, 0 } }); Q[S_GraveFire].Gem(P.Apply({ 0, 0, 34 }), { 3.2f, 3.2f, 9 }, P.Turn);
				Q[S_Wax].Prism(FPlace{ P.Apply({ 0, 4, 20 }), { 0, 0, -D + 178 }, 1 }, 4, 1.6f, 1.6f, .5f, .5f, 14);
			}
		}
		for (int I = 0; I < 14; ++I) { const float D = 50 + float(I) * 20; const FV3 O = Rotate({ 0, D, 0 }, { 1, 0, 0 }); Rag(Node(M, ENode::Strip, 0, { -5 + O.X * 42, O.Y * 51, 146 }, I, { -13, D + 180, 0 }).Parts[I % 3 ? S_Vestment : S_VestmentDark], 25, 112 + 20 * Hash(float(I) + 90), float(I) + 300); }
		for (int I = 0; I < 5; ++I) { const float D = 140 + float(I) * 20; const FV3 O = Rotate({ 0, D, 0 }, { 1, 0, 0 }); Rag(Node(M, ENode::Strip, 0, { -8 + O.X * 42, O.Y * 56, 196 }, I + 20, { -10, D + 180, 0 }).Parts[I % 2 ? S_VestmentDark : S_Vestment], 34, 168 + 14 * Hash(float(I) + 40), float(I) + 330); }
		// Wide sleeves, bare arm bones, long fingers
		const auto Arm = [&](FNode& A)
		{
			FPart* Q = A.Parts;
			Shell(Q[S_Vestment], Put(-6, 0, 0, -90), 12, { { 0, 15, 15, 0 }, { 22, 14, 14, 0 }, { 46, 25, 19, 4 }, { 58, 31, 22, 8 } }); Shell(Q[S_Gold], Put(49, 0, 0, -90), 12, { { 0, 31, 22, 7.4f }, { 4, 32, 23, 8.2f } }); Shell(Q[S_EclipseDisc], Put(50, 0, 0, -90), 12, { { 0, 28, 19.5f, 7.6f }, { 3.8f, 28, 19.5f, 8.2f } });
			for (int I = 0; I < 5; ++I) Q[S_VestmentDark].Prism(Put(46 - float(I % 2) * 8, (float(I) - 2) * 7.4f, -20, 178), 3, 8, 2.4f, 0, 0, 24 + 20 * Hash(float(I) + 11));
			for (float Side : { -1.f, 1.f }) { Q[S_Bone].Prism(Put(40, Side * 3, Side * 1.2f, -90), 6, 3.4f, 2.6f, 2.4f, 2, 44); }
			Q[S_Bone].Gem({ 83, 0, 0 }, { 5, 6.2f, 4.6f }, {});
			Q[S_Bone].Box(Put(90, 0, 0, -90), { 5, 11.4f, 12 }, .9f);
			for (int I = 0; I < 4; ++I) { const float Y = (float(I) - 1.5f) * 3.4f; Q[S_Bone].Prism(Put(94, Y, 3.4f, -118), 5, 1.9f, 1.9f, 1.5f, 1.5f, 9); Q[S_Bone].Prism(Put(101.6f, Y, -1, -196), 5, 1.6f, 1.6f, .7f, .7f, 10); }
			Q[S_Bone].Prism(Put(91, -6, 0, -150, -20), 5, 1.9f, 1.9f, .8f, .8f, 11);
		};
		Arm(Node(M, ENode::Arm, 0, { 2, 56, 218 }));
		{ const int Hand = int(M.Nodes.size()) - 1; FPart* Q = Node(M, ENode::Grip, Hand, { 96, 0, -2 }).Parts; AddScythe(Q[S_Bark], Q[S_Gold], Q[S_Bone], {}); Q[S_FoeCloth].Sheet({ { 110, 1, -4 }, { 122, 1, -4 }, { 118, 3, -44 }, { 108, 0, -38 } }); }
		Arm(Node(M, ENode::Arm, 0, { 2, -56, 218 }, 1, { 0, -10, 0 }));
		{
			// A censer on three chains. Its coals are the Shard color
			FPart* Q = Node(M, ENode::Arm, int(M.Nodes.size()) - 1, { 96, 0, -4 }, 2).Parts;
			for (int I = 0; I < 7; ++I) ChainLink(Q[S_FoeIron], { 0, 0, -4 - float(I) * 6.4f }, { 90, 0, I % 2 ? 90.f : 0.f }, 4.6f, 2.4f, .8f);
			Shell(Q[S_Gold], Put(0, 0, -56), 10, { { 0, 9, 9, 0 }, { 3, 8.6f, 8.6f, 0 }, { 7, 5, 5, 0 }, { 11, 1.6f, 1.6f, 0 } }); Shell(Q[S_Shard], Put(0, 0, -62), 10, { { 0, 7.4f, 7.4f, 0 }, { 6, 7.4f, 7.4f, 0 } });
			for (int I = 0; I < 6; ++I) { const float A = Tau * float(I) / 6; Q[S_Gold].Prism(Put(std::cos(A) * 8, std::sin(A) * 8, -63), 4, .9f, .9f, .9f, .9f, 8); }
			Shell(Q[S_Gold], Put(0, 0, -78), 10, { { 0, 3.4f, 3.4f, 0 }, { 3, 1.6f, 1.6f, 0 }, { 6, 6.4f, 6.4f, 0 }, { 12, 9.6f, 9.6f, 0 }, { 16, 9.6f, 9.6f, 0 } });
		}
		return M;
	}
	// The Glutted Oracle: a roast bird the size of a cart, crowned with carving forks, with last night's guests in his belly
	FModel BuildGlutton()
	{
		FModel M; M.BladeLength = 190; M.Grain = 3100;
		Node(M, ENode::Fixed, -1, {}, 1);
		const std::vector<FBand> Skin = { { 40, 30, 34, -6 }, { 54, 58, 62, 0 }, { 76, 80, 83, 8 }, { 104, 90, 92, 13 }, { 132, 89, 92, 12 }, { 158, 79, 85, 8 }, { 184, 62, 72, 3 }, { 206, 46, 57, 0 }, { 226, 32, 39, -1 }, { 240, 23, 25, -1 } };
		// How wide he is at a height, so that everything he wears lies on his skin
		const auto On = [&](float Z, float Deg, float Off) { FBand B = Skin.back(); for (size_t I = 1; I < Skin.size(); ++I) if (Z <= Skin[I].Z) { const FBand& L = Skin[I - 1]; const FBand& H = Skin[I]; const float K = (Z - L.Z) / (H.Z - L.Z); B = { Z, L.X + (H.X - L.X) * K, L.Y + (H.Y - L.Y) * K, L.Shift + (H.Shift - L.Shift) * K }; break; } const float A = ToRad(Deg); return FV3{ B.Shift + std::cos(A) * (B.X + Off), std::sin(A) * (B.Y + Off), Z }; };
		const auto Wrap = [&](FPart& Q, float From, float To, float Z0, float Z1, int Bands, int Sides, float Off) { std::vector<FBand> L; for (int I = 0; I <= Bands; ++I) { const float Z = Z0 + (Z1 - Z0) * float(I) / float(Bands); const FV3 F = On(Z, 0, Off), B = On(Z, 180, Off), Y = On(Z, 90, Off); L.push_back({ Z, (F.X - B.X) * .5f, Y.Y, (F.X + B.X) * .5f }); } Shell(Q, {}, Sides, L, From, To); };
		const auto Cord = [&](FPart& Q, const std::vector<FV3>& Path, float R) { for (size_t I = 1; I < Path.size(); ++I) { const FV3 D = Path[I] - Path[I - 1]; const float L = std::sqrt(Dot(D, D)); if (L > .01f) Q.Prism(Toward(Path[I - 1], D), 5, R, R, R, R, L + R * .5f); } };
		const auto Frill = [&](FPart& Q, const FPlace& P, float R) { Shell(Q, P, 12, { { 0, R * .8f, R * .8f, 0 }, { 5, R, R, 0 }, { 9, R * .86f, R * .86f, 0 } }); for (int I = 0; I < 12; ++I) { const float A = Tau * float(I) / 12; FPlace T = P; T.At = P.Apply({ std::cos(A) * R * .84f, std::sin(A) * R * .84f, 7 }); Q.Box(T, { 3.4f, 3.4f, 11 }, .5f); } };
		{
			FPart* Q = M.Nodes[0].Parts;
			Shell(Q[S_Roast], {}, 26, Skin);
			// Burnt where the fire was closest: his back, and patches down his sides
			Wrap(Q[S_Crisp], 118, 242, 96, 226, 7, 11, 1.4f);
			for (int I = 0; I < 13; ++I) { const float D = 62 + Hash(float(I)) * 236, Z = 62 + Hash(float(I) + 20) * 110, R = 9 + 9 * Hash(float(I) + 40); const FV3 C = On(Z, D, -1.2f); Q[S_Crisp].Gem(C, { 3.4f, R, R * .8f }, { 0, D, 0 }); }
			// Trussed with cord, which cuts in
			for (float Z : { 84.f, 146.f, 178.f }) { std::vector<FV3> P; for (int I = 0; I <= 30; ++I) P.push_back(On(Z + 5 * std::sin(float(I) * Tau / 15), float(I) * 12, 1.8f)); Cord(Q[S_Bark], P, 2.3f); }
			for (float Side : { -1.f, 1.f }) { std::vector<FV3> P; for (int I = 0; I <= 12; ++I) P.push_back(On(84 + float(I) * 7.8f, Side * (58 + float(I) * 5), 2)); Cord(Q[S_Bark], P, 2.1f); }
			// Herbs stuck under the cord
			for (int I = 0; I < 9; ++I) { const float D = 66 + float(I) * 28.5f; if (D > 60 && D < 300) for (int K = 0; K < 4; ++K) Q[S_Vestment].Gem(On(152 + float(K) * 7, D + (K % 2 ? 4.f : -4.f), 3), { 1.6f, 4.4f, 7 }, { 0, D, K % 2 ? 34.f : -34.f }); }
			// A napkin tied round his neck, stained by every dinner since
			Wrap(Q[S_Linen], -34, 34, 128, 230, 6, 8, 3);
			{ std::vector<FV3> L; for (int I = 0; I <= 8; ++I) L.push_back(On(130, -34 + float(I) * 8.5f, 3)); for (int I = 0; I < 8; ++I) { const FV3 A = L[size_t(I)], B = L[size_t(I) + 1]; const float D0 = 26 - std::fabs(float(I) - 4) * 6, D1 = 26 - std::fabs(float(I) - 3) * 6; Q[S_Linen].Sheet({ A, B, B + FV3{ 6, 0, -std::max(2.f, D1) }, A + FV3{ 6, 0, -std::max(2.f, D0) } }); } }
			for (int I = 0; I < 7; ++I) { const float D = -26 + Hash(float(I) + 60) * 52, Z = 134 + Hash(float(I) + 70) * 70, R = 3 + 6 * Hash(float(I) + 80); std::vector<FV3> L; for (int K = 0; K < 9; ++K) { const float A = Tau * float(K) / 9, W = R * (.75f + .4f * Hash(float(I * 9 + K))); L.push_back(On(Z + std::sin(A) * W * 1.4f, D + std::cos(A) * W * .75f, 4)); } Q[S_Banner].Sheet(L); }
			Shell(Q[S_Linen], Put(-1, 0, 226), 16, { { 0, 34, 41, 0 }, { 7, 36, 42, 0 }, { 14, 28, 31, 0 }, { 20, 22, 24, 0 } });
			for (float Side : { -1.f, 1.f }) { Q[S_Linen].Gem({ -34, Side * 15, 238 }, { 6, 16, 7 }, { 0, 0, Side * -24 }); Q[S_Linen].Sheet({ { -32, Side * 3, 236 }, { -34, Side * 14, 234 }, { -52, Side * 28, 194 }, { -48, Side * 12, 188 } }); }
			Q[S_Gold].Gem(On(214, 0, 6), { 4, 11, 11 }, {}); Q[S_Ruby].Gem(On(214, 0, 10), { 3, 5, 5 }, {});
			for (int I = 0; I < 8; ++I) { const float A = Tau * float(I) / 8; Rivet(Q[S_Gold], On(214, 0, 6) + FV3{ 1, std::cos(A) * 12, std::sin(A) * 12 }, 2.4f); }
			// The parson's nose, and what is left of his tail
			Q[S_Roast].Gem({ -72, 0, 92 }, { 24, 17, 19 }, { 24, 0, 0 });
			for (int I = 0; I < 7; ++I) { const float R = (float(I) - 3) * 19; const FPlace P = Put(-80, (float(I) - 3) * 4, 98, 42 - std::fabs(float(I) - 3) * 4, 0, -R); Q[S_Bone].Prism(P, 4, 1.3f, 1.3f, .7f, .7f, 74); FPlace V = P; V.At = P.Apply({ 0, 0, 22 }); Q[I % 2 ? S_Crisp : S_FoeCloth].Prism(V, 4, 2, 10, .6f, 3, 66); }
			Shell(Q[S_Roast], Put(0, 0, 234), 14, { { 0, 24, 26, 0 }, { 14, 20, 21, 3 }, { 30, 17, 17, 6 }, { 44, 15, 15, 8 } });
			for (int I = 0; I < 3; ++I) Shell(Q[S_Crisp], Put(3 + float(I) * 2, 0, 248 + float(I) * 8), 14, { { 0, 20.5f - float(I), 21 - float(I), 0 }, { 1.6f, 21.6f - float(I), 22 - float(I), 0 }, { 3.2f, 20 - float(I), 20.5f - float(I), 0 } });
		}
		{
			// The belly: skin that swells when he has eaten, split along the old stuffing cut with something burning behind the stitches
			FPart* Q = Node(M, ENode::Belly, 0, { 13, 0, 92 }).Parts;
			Shell(Q[S_Roast], {}, 16, { { -44, 58, 62, -8 }, { -30, 78, 78, -4 }, { -12, 89, 88, -1 }, { 6, 92, 91, 0 }, { 22, 89, 89, 0 }, { 34, 80, 84, -1 } }, -76, 76);
			std::vector<FV3> Up, Low; const int N = 12;
			for (int I = 0; I <= N; ++I) { const float K = float(I) / N, D = -33 + 66 * K, W = 12.5f * std::sin(K * Tau * .5f), A = ToRad(D), Z = -4 + 3 * std::sin(K * 9); Up.push_back({ std::cos(A) * 93.4f, std::sin(A) * 92.6f, Z + W }); Low.push_back({ std::cos(A) * 93.4f, std::sin(A) * 92.6f, Z - W }); }
			for (int I = 0; I < N; ++I) Q[S_Shard].Face({ Low[size_t(I)], Low[size_t(I) + 1], Up[size_t(I) + 1], Up[size_t(I)] }, { 1, 0, 0 });
			Cord(Q[S_Crisp], Up, 2.4f); Cord(Q[S_Crisp], Low, 2.4f);
			for (int I = 1; I < N; ++I) { const FV3 A = Up[size_t(I)] + FV3{ 2, 0, 7 }, B = Low[size_t(I) + (I % 2 ? 0 : -1)] + FV3{ 2, 0, -7 }; Cord(Q[S_Bark], { A, B }, 1.7f); Rivet(Q[S_Bark], A, 2.6f); Rivet(Q[S_Bark], B, 2.6f); }
		}
		{
			FNode& H = Node(M, ENode::Head, 0, { 8, 0, 274 }); FPart* Q = H.Parts;
			Shell(Q[S_Roast], Put(0, 0, -6), 16, { { 0, 14, 14, 0 }, { 8, 22, 20, 3 }, { 20, 26, 23, 4 }, { 34, 24, 21, 2 }, { 44, 16, 14, 0 }, { 49, 6, 6, -1 } });
			for (float Side : { -1.f, 1.f })
			{
				Q[S_Roast].Gem({ 12, Side * 14, 4 }, { 12, 9, 10 }, {});	// jowls
				Q[S_EclipseDisc].Gem({ 23, Side * 12.4f, 20 }, { 6, 7, 7.4f }, { 0, Side * 24, 0 }); Q[S_Shard].Gem({ 27, Side * 13.2f, 20 }, { 3.2f, 4, 4.4f }, { 0, Side * 24, 0 }); Q[S_EclipseDisc].Gem({ 30, Side * 13.6f, 20 }, { 1, 1, 3 }, {});
				Q[S_Crisp].Box(Put(22, Side * 12, 27, 14, Side * 20, Side * 20), { 13, 15, 5 });
				Q[S_FoeCloth].Gem({ 25, Side * 5, -14 }, { 5, 5, 16 }, { -10, 0, Side * 8 });	// wattles
			}
			// A gold beak, a little open. The hooked tip has been filed to a point
			for (int I = 0; I < 3; ++I) { const float X = 22 + float(I) * 13, R = 13 - float(I) * 3.6f; Q[S_Gold].Prism(Put(X, 0, 14 - float(I) * float(I) * 1.6f, -96 - float(I) * 9), 7, R * .8f, R, (R - 3.6f) * .8f, R - 3.6f, 14.6f); }
			Q[S_Gold].Prism(Put(57, 0, 6, -152), 6, 3, 2.4f, .4f, .4f, 13); Q[S_Gold].Prism(Put(20, 0, 1, -112), 7, 6, 10, 1.2f, 3, 30);
			Q[S_EclipseDisc].Gem({ 27, 0, 5.6f }, { 13, 8, 4 }, { -6, 0, 0 }); Q[S_FoeCloth].Prism(Put(24, 0, 5, -100), 5, 1.6f, 4, .5f, 1.6f, 24);
			for (float Side : { -1.f, 1.f }) Q[S_EclipseDisc].Gem({ 31, Side * 7, 17 }, { 3, 1.4f, 1.4f }, {});
			// The crown: eight carving forks in a gold band
			Shell(Q[S_Gold], Put(1, 0, 30), 18, { { 0, 25, 22, 0 }, { 3, 26.4f, 23.4f, 0 }, { 9, 25.6f, 22.6f, 0 }, { 11, 23, 20, 0 } });
			for (int I = 0; I < 8; ++I)
			{
				const float D = float(I) * 45, A = ToRad(D), L = I % 2 ? 30.f : 40.f; const FPlace P = Put(1 + std::cos(A) * 25, std::sin(A) * 22, 36, -11, D);
				Q[S_Gold].Prism(P, 6, 2, 2, 1.5f, 1.5f, L * .5f); Q[S_Gold].Gem(P.Apply({ 0, 0, L * .5f }), { 2.4f, 4.6f, 3 }, P.Turn);
				for (float Side : { -1.f, 1.f }) { FPlace T = P; T.At = P.Apply({ 0, Side * 4, L * .5f }); Q[S_Steel].Prism(T, 4, 1.4f, 1.4f, .3f, .3f, L * .62f); }
				Q[S_Ruby].Gem({ 1 + std::cos(A + .39f) * 26, std::sin(A + .39f) * 23, 35 }, { 2.4f, 2.4f, 3 }, {});
			}
		}
		{
			// Carving knives wheel behind his head
			FPart* Q = Node(M, ENode::Halo, 0, { -42, 0, 282 }).Parts;
			const int N = 28; for (int I = 0; I < N; ++I) { const FTurn T{ 0, 0, float(I) * 360 / N }; Q[S_Gold].Box({ Rotate(T, { 0, 0, 40 }), T, 1 }, { 3.4f, 10.4f, 3.6f }); }
			for (int I = 0; I < 12; ++I)
			{
				const FTurn T{ 0, 0, float(I) * 30 }; const bool bBig = I % 2 == 0; const float L = bBig ? 52.f : 34.f; const auto P = [&](float Y, float Z) { return FPlace{ Rotate(T, { 0, Y, Z }), T, 1 }; };
				Q[S_Bark].Prism(P(0, 28), 6, 2, 3, 2.4f, 3.4f, 22); Q[S_Gold].Box(P(0, 49), { 4, 9, 3.4f });
				const FV3 Loop[] = { { 0, -4.4f, 52 }, { 0, 4.4f, 52 }, { 0, 5.6f, 52 + L * .6f }, { 0, -4.4f, 52 + L } };
				for (float Side : { -1.f, 1.f }) { std::vector<FV3> F; for (const FV3& V : Loop) F.push_back(Rotate(T, V + FV3{ Side * .7f, 0, 0 })); Q[S_Steel].Face(F, { Side, 0, 0 }); }
			}
		}
		for (float Side : { -1.f, 1.f })
		{
			// Drumsticks to stand on, dressed with paper frills
			FPart* Q = Node(M, ENode::Leg, 0, { 2, Side * 44, 72 }, Side > 0 ? 1 : 0).Parts;
			Shell(Q[S_Roast], Put(6, Side * 5, -50, -6), 14, { { 0, 10, 10, 0 }, { 10, 16, 15, 0 }, { 26, 27, 24, 0 }, { 42, 31, 27, 0 }, { 56, 25, 22, 0 } }); Q[S_Crisp].Gem({ 14, Side * 30, -14 }, { 15, 5, 14 }, {});
			Frill(Q[S_Linen], Put(10, Side * 5, -46, 180), 13); Q[S_Bone].Prism(Put(11, Side * 5, -46, 180), 7, 6, 6, 7, 7, 20);
			for (int I = 0; I < 3; ++I) { const float D = (float(I) - 1) * 30 + Side * 6; const FV3 O = Rotate({ 0, D, 0 }, { 1, 0, 0 }); Q[S_Bone].Prism(Put(10 + O.X * 4, Side * 5 + O.Y * 4, -65, -97, D), 6, 5, 5.4f, 3.6f, 4, 26); Q[S_Dark].Prism(Put(10 + O.X * 28, Side * 5 + O.Y * 28, -67, -112, D), 5, 3.4f, 3, .3f, .3f, 13); }
			Q[S_Bone].Prism(Put(8, Side * 5, -66, 98), 5, 4.4f, 4.6f, 1, 1, 22);
		}
		// The tablecloth he pulled down with everything still on it
		for (int I = 0; I < 7; ++I) { const float D = 120 + float(I) * 20; const FV3 O = On(204, D, 5); Rag(Node(M, ENode::Strip, 0, O, I, { -16, D + 180, 0 }).Parts[I % 3 == 1 ? S_FoeCloth : S_Linen], 42, 158 + 18 * Hash(float(I) + 61), float(I) + 400); }
		// Wings, roasted to the bone at the ends
		const auto Wing = [&](FNode& A)
		{
			FPart* Q = A.Parts; Shell(Q[S_Roast], Put(-14, 0, 0, -90), 13, { { 0, 18, 18, 0 }, { 14, 27, 25, 0 }, { 34, 26, 23, 1 }, { 52, 17, 16, 1 }, { 62, 19, 17, 1 }, { 80, 16, 14, 0 }, { 94, 9, 9, 0 } });
			for (int I = 0; I < 4; ++I) Q[S_Crisp].Gem({ 4 + float(I) * 18, I % 2 ? 13.f : -13.f, 12 - float(I) * 2 }, { 11, 7, 6 }, {});
			Frill(Q[S_Linen], Put(74, 0, 0, -90), 14);
			for (int I = 0; I < 5; ++I) Q[I % 2 ? S_Crisp : S_FoeCloth].Prism(Put(6 + float(I) * 14, 0, -14, 160), 4, 7, 1.6f, 2, .6f, 34 + 9 * Hash(float(I) + 5));
			Q[S_Bone].Prism(Put(80, 0, 0, -90), 6, 5, 5, 4.4f, 4.4f, 14); Q[S_Bone].Gem({ 97, 0, 0 }, { 7, 8, 7 }, {});
			for (int I = 0; I < 3; ++I) { const float Y = (float(I) - 1) * 5; Q[S_Bone].Prism(Put(98, Y, 5, -124), 5, 2.6f, 2.6f, 2, 2, 11); Q[S_Dark].Prism(Put(107, Y, -1, -196), 5, 2.2f, 2.2f, .4f, .4f, 13); }
		};
		Wing(Node(M, ENode::Arm, 0, { 2, 74, 194 }));
		{
			// Somebody's leg
			FPart* Q = Node(M, ENode::Grip, int(M.Nodes.size()) - 1, { 100, 0, -2 }).Parts;
			Q[S_Bone].Prism(Put(-46, 0, 0, -90), 7, 5, 5, 6.4f, 6.4f, 100); for (float Side : { -1.f, 1.f }) Q[S_Bone].Gem({ -50, Side * 6, 0 }, { 9, 8, 8 }, {});
			Frill(Q[S_Linen], Put(36, 0, 0, 90), 15);
			Shell(Q[S_Roast], Put(36, 0, 0, -90), 15, { { 0, 9, 9, 0 }, { 14, 16, 16, 0 }, { 40, 27, 26, 1 }, { 72, 38, 36, 2 }, { 100, 39, 37, 2 }, { 122, 29, 28, 1 }, { 134, 12, 12, 0 } });
			for (int I = 0; I < 8; ++I) { const float A = float(I) * 2.4f, X = 66 + float(I) * 11, R = 24 + 12 * std::sin((X - 36) / 134 * 3); Q[S_Crisp].Gem({ X, std::cos(A) * R, std::sin(A) * R }, { 12, 8, 8 }, {}); }
			std::vector<FV3> P; for (int I = 0; I <= 40; ++I) { const float K = float(I) / 40, A = K * Tau * 3, R = 16 + 26 * std::sin(K * 2.6f + .2f); P.push_back({ 54 + 84 * K, std::cos(A) * R, std::sin(A) * R }); } Cord(Q[S_Bark], P, 1.8f);
		}
		Wing(Node(M, ENode::Arm, 0, { 2, -74, 194 }, 1, { 0, -4, 0 }));
		{
			// And the fork for it
			FPart* Q = M.Nodes.back().Parts; Q[S_Bark].Prism(Put(58, 0, -2, -90), 7, 3.4f, 3.4f, 4.4f, 4.4f, 50); Q[S_Gold].Prism(Put(106, 0, -2, -90), 8, 6, 6, 5, 5, 7); Q[S_Steel].Prism(Put(112, 0, -2, -90), 6, 3, 3, 3.4f, 3.4f, 40);
			Q[S_Steel].Box(Put(152, 0, -2, -90), { 6, 30, 7 }); for (float Side : { -1.f, 1.f }) Q[S_Steel].Prism(Put(156, Side * 12, -2, -92, Side * -2), 5, 3.4f, 3, .4f, .4f, 58);
		}
		return M;
	}
	FModel BuildOssric()
	{
		FModel M; M.BladeLength = 200;
		Node(M, ENode::Fixed, -1, {}, 1);
		// Two tiers of rags hang over the robe
		for (int I = 0; I < 17; ++I) { const float D = float(I) / 17 * 360; const FV3 O = Rotate({ 0, D, 0 }, { 1, 0, 0 }); Rag(Node(M, ENode::Strip, 0, { -5 + O.X * 63, O.Y * 73, 146 }, I, { -14, D + 180, 0 }).Parts[I % 3 ? S_Robe : S_RobeTrim], 31, 136 + 12 * Hash(float(I)), float(I) + 60); }
		for (int I = 0; I < 11; ++I) { const float D = (float(I) + .5f) / 11 * 360; const FV3 O = Rotate({ 0, D, 0 }, { 1, 0, 0 }); Rag(Node(M, ENode::Strip, 0, { -5 + O.X * 66, O.Y * 77, 152 }, I + 17, { -20, D + 180, 0 }).Parts[I % 2 ? S_RobeTrim : S_FoeCloth], 30, 62 + 26 * Hash(float(I) + 7), float(I) + 80); }
		{
			FPart* Q = M.Nodes[0].Parts;
			// A hunched body under a pleated robe
			Shell(Q[S_Robe], Put(-5, 0, 4), 22, { { 0, 88, 100, 0 }, { 40, 76, 88, 0 }, { 95, 66, 76, 0 }, { 146, 62, 72, 0 }, { 180, 60, 74, 0 }, { 214, 54, 72, 4 }, { 238, 40, 52, 8 }, { 252, 26, 32, 12 } });
			for (int I = 0; I < 11; ++I) { const float D = float(I) / 11 * 360; const FV3 O = Rotate({ 0, D, 0 }, { 1, 0, 0 }); Q[I % 2 ? S_Robe : S_RobeTrim].Prism(Put(-5 + O.X * 88, O.Y * 100, 2, 11, D), 4, 5, 13, 3, 6, 142, 45); }
			// Iron bands, a rope belt with hand bells, chains crossed over the chest
			Shell(Q[S_FoeIron], Put(-5, 0, 186), 18, { { 0, 62, 76.5f, 0 }, { 9, 61.5f, 76.5f, 0 } });
			for (int I = 0; I < 14; ++I) { const float A = Tau * float(I) / 14; Rivet(Q[S_Bell], { -5 + std::cos(A) * 62.5f, std::sin(A) * 77, 190.5f }, 2.8f); }
			for (int I = 0; I < 3; ++I) Shell(Q[S_Bark], Put(-5, 0, 143 + float(I) * 6), 16, { { 0, 66, 76.5f, 0 }, { 2.5f, 69, 79.5f, 0 }, { 5, 66, 76.5f, 0 } });
			for (int I = 0; I < 5; ++I)
			{
				const float A = ToRad(-62 + float(I) * 31), X = -5 + std::cos(A) * 73, Y = std::sin(A) * 83, Z = 116 - 14 * Hash(float(I) + 2), S = .8f + .5f * Hash(float(I));
				Q[S_Bark].Prism(Put(X, Y, Z + 10), 4, 1.3f, 1.3f, 1.3f, 1.3f, 150 - Z - 10);
				Shell(Q[S_Bell], { { X, Y, Z - 8 * S }, {}, 1 }, 9, { { 0, 11 * S, 11 * S, 0 }, { 4 * S, 8 * S, 8 * S, 0 }, { 14 * S, 6.4f * S, 6.4f * S, 0 }, { 19 * S, 3 * S, 3 * S, 0 } }); Q[S_FoeIron].Gem({ X, Y, Z - 10 * S }, { 2.4f, 2.4f, 3.4f }, {});
			}
			for (float Side : { -1.f, 1.f }) for (int I = 0; I < 9; ++I)
			{
				const float K = float(I) / 8, Y = Side * (46 - 88 * K), X = -5 + 78 * std::sqrt(std::max(.05f, 1 - (Y / 76) * (Y / 76))) + 4, Z = 232 - 74 * K;
				ChainLink(Q[S_FoeIron], { X - 8 * (1 - K), Y, Z }, { -39, Side * -90 , I % 2 ? 90.f : 0.f }, 8, 4.6f, 1.6f);
			}
			// Shoulders: ragged mantle, broken iron plates, and spikes on the bell arm
			Shell(Q[S_RobeTrim], Put(4, 0, 206), 16, { { -14, 68, 84, 0 }, { 8, 63, 78, 0 }, { 26, 50, 62, 2 }, { 42, 32, 38, 6 } });
			for (int I = 0; I < 16; ++I) { const float D = float(I) * 22.5f + 11; const FV3 O = Rotate({ 0, D, 0 }, { 1, 0, 0 }); Q[I % 3 ? S_RobeTrim : S_Robe].Sheet({ Put(4 + O.X * 67, O.Y * 83, 194, 0, D).Apply({ 0, -14, 0 }), Put(4 + O.X * 67, O.Y * 83, 194, 0, D).Apply({ 0, 14, 0 }), Put(4 + O.X * 67, O.Y * 83, 194, 0, D).Apply({ 5, 7 - 14 * Hash(float(I)), -20 - 22 * Hash(float(I) + 5) }) }); }
			for (float Side : { -1.f, 1.f })
			{
				Pauldron(Q[S_FoeIron], Q[S_Bell], { 5, Side * 66, 228 }, Side, 35, 3, 20);
				for (int I = 0; I < 7; ++I) { const float A = ToRad(Side * 90 + (float(I) - 3) * 27); Rivet(Q[S_Bell], { 5 + std::cos(A) * 35, Side * 66 + std::sin(A) * 36.5f, 226 - 7 * std::fabs(std::sin(A)) }, 2.4f); }
			}
			for (int I = 0; I < 3; ++I) Q[S_FoeIron].Prism(Put(-12 + float(I) * 17, 74, 247 - std::fabs(float(I) - 1) * 6, float(1 - I) * -12, 0, -26), 5, 6, 6, 0, 0, 34 - 8 * std::fabs(float(I) - 1));
			// Candles on the left shoulder, with runs of wax
			for (int I = 0; I < 7; ++I)
			{
				const float A = float(I) * 2.4f, R = 5 + float(I) * 3, X = 4 + std::cos(A) * R, Y = -64 + std::sin(A) * R * .8f, H = 34 - float(I) * 3 + 10 * Hash(float(I) + 3), Z = 246 - R * .35f;
				Shell(Q[S_Wax], { { X, Y, Z }, {}, 1 }, 8, { { -6, 6.6f, 6.6f, 0 }, { 0, 4.8f, 4.8f, 0 }, { H - 3, 4.1f, 4.1f, 0 }, { H, 4.7f, 4.7f, 0 } });
				Q[S_FlameCore].Gem({ X, Y, Z + H + 7 }, { 2.3f, 2.3f, 6.5f }, {});
				Q[S_Wax].Prism(Put(X + 3, Y - 4, Z - 4, 0, 0, 170), 4, 2.4f, 2.4f, .6f, .6f, 15 + 16 * Hash(float(I)));
			}
			// Free arm: torn sleeve, gaunt forearm, long fingers
			Shell(Q[S_RobeTrim], Put(20, -72, 222, -152, 16), 11, { { 0, 22, 22, 0 }, { 30, 20, 20, 0 }, { 58, 25, 25, 0 } }); for (int I = 0; I < 6; ++I) Q[S_Robe].Prism(Put(46 + 10 * std::cos(float(I)), -66 + 16 * std::sin(float(I)), 178, -160, 16), 3, 9, 3, 0, 0, 24 + 18 * Hash(float(I)));
			Shell(Q[S_FoeSkin], Put(44, -65, 176, -112, 14), 8, { { 0, 11, 11, 0 }, { 14, 12, 11, 0 }, { 38, 7, 7.5f, 0 } }); Shell(Q[S_FoeIron], Put(72, -58, 164, -112, 14), 8, { { 0, 10, 10, 0 }, { 7, 9.6f, 9.6f, 0 } });
			Q[S_FoeSkin].Box(Put(78, -56, 162, -105, 14), { 8, 17, 15 }, 1.1f);
			for (int I = 0; I < 4; ++I) { const float Y = -63 + float(I) * 4.8f; Q[S_FoeSkin].Prism(Put(91, Y, 158, -112, 8), 5, 2.8f, 2.8f, 2.2f, 2.2f, 14); Q[S_FoeSkin].Prism(Put(104, Y + 2, 153, -158, 8), 5, 2.4f, 2.4f, .3f, .3f, 18); }
			Q[S_FoeSkin].Prism(Put(82, -48, 160, -120, 50), 5, 3, 3, .4f, .4f, 20);
		}
		{
			// A deep cowl, open at the front. Nothing inside but one burning eye
			FNode& H = Node(M, ENode::Head, 0, { 12, 0, 244 }); FPart* Q = H.Parts;
			Shell(Q[S_EclipseDisc], Put(6, 0, 0), 12, { { 0, 27, 27, 0 }, { 30, 32, 30, 0 }, { 52, 24, 24, 0 }, { 64, 8, 8, 0 } });
			for (int Layer = 0; Layer < 2; ++Layer)
			{
				const float G = Layer * 4.f; const int Slot = Layer ? S_Robe : S_RobeTrim;
				Shell(Q[Slot], Put(0, 0, -6, 4), 15, { { 0, 40 + G, 44 + G, 0 }, { 18, 42 + G, 40 + G, 2 }, { 40, 45 + G, 38 + G, 5 }, { 58 - G, 40 + G, 31 + G, 6 } }, 38 + G * 3, 322 - G * 3);
			}
			Shell(Q[S_RobeTrim], Put(0, 0, 50, 4), 15, { { 0, 47, 36, 5 }, { 12, 44, 29, 5 }, { 24, 27, 17, -2 }, { 32, 9, 7, -14 } }); Q[S_RobeTrim].Prism(Put(-14, 0, 78, 66), 6, 11, 10, 0, 0, 42);
			Q[S_Robe].Prism(Put(44, 0, 58, -118), 4, 4, 20, 1, 3, 17, 45);																// the peak hangs over the eye
			Q[S_RedEye].Gem({ 37, 7, 33 }, { 4, 8.5f, 5 }, { 0, 0, 8 });
			Q[S_FoeIron].Prism(Put(3, 0, 63, 4), 12, 38, 28, 36, 26, 5); for (int I = 0; I < 7; ++I) { const float A = ToRad(-90 + float(I) * 30); Q[S_FoeIron].Prism(Put(3 + std::cos(A) * 36, std::sin(A) * 26, 66, -10, float(I - 3) * 30), 4, 4, 2.4f, 0, 0, 17 + (I % 2 ? 0.f : 10.f), 45); }	// a warden's iron circlet
		}
		{
			FNode& A = Node(M, ENode::Arm, 0, { 20, 75, 226 }); FPart* Q = A.Parts;
			Shell(Q[S_RobeTrim], Put(-10, 0, 0, -90), 11, { { 0, 25, 25, 0 }, { 24, 21, 21, 0 }, { 40, 25, 25, 0 } }); for (int I = 0; I < 6; ++I) Q[S_Robe].Prism(Put(24, 17 * std::sin(float(I)), -8 - 8 * std::cos(float(I)), 180), 3, 9, 3, 0, 0, 20 + 18 * Hash(float(I) + 3));
			Shell(Q[S_FoeSkin], Put(24, 0, 0, -90), 9, { { 0, 14, 14, 0 }, { 10, 15.5f, 14.5f, 0 }, { 26, 10.5f, 10.5f, 0 } }); Shell(Q[S_FoeIron], Put(40, 0, 0, -90), 10, { { 0, 14, 14, 0 }, { 11, 12.5f, 12.5f, 0 } }); for (int I = 0; I < 6; ++I) Rivet(Q[S_Bell], { 45, 13.6f * std::cos(float(I) * 1.047f), 13.6f * std::sin(float(I) * 1.047f) }, 2);
			Q[S_FoeSkin].Box(Put(50, 0, 0, -90), { 16, 19, 13 }, .95f); for (int I = 0; I < 4; ++I) Q[S_FoeSkin].Prism(Put(60, -7 + float(I) * 4.7f, 7, -195), 5, 3, 2.7f, 2.2f, 2, 17);
		}
		const int Arm = int(M.Nodes.size()) - 1;
		for (int I = 1; I < 8; ++I) ChainLink(Node(M, ENode::Link, Arm, {}, I, { 0, 0, I % 2 ? 90.f : 0.f }).Parts[S_FoeIron], {}, {}, 15, 7, 2.4f);
		{
			// The bell: a true bell curve, raised bands, crosses, an old crack and a heavy clapper
			FNode& L = Node(M, ENode::Link, Arm, {}, 8); FPart* Q = L.Parts;
			ChainLink(Q[S_FoeIron], { 0, 0, 6 }, { 90, 0, 0 }, 15, 9, 3); Shell(Q[S_FoeIron], Put(0, 0, -10), 10, { { 0, 15, 15, 0 }, { 8, 10, 10, 0 } });
			Shell(Q[S_Bell], Put(0, 0, -122), 22, { { 0, 70, 70, 0 }, { 6, 71, 71, 0 }, { 14, 63, 63, 0 }, { 28, 53, 53, 0 }, { 48, 45, 45, 0 }, { 74, 40, 40, 0 }, { 94, 36, 36, 0 }, { 106, 27, 27, 0 }, { 114, 14, 14, 0 } });
			for (const FBand& B : { FBand{ -118, 73, 73, 0 }, FBand{ -96, 56, 56, 0 }, FBand{ -90, 53.6f, 53.6f, 0 }, FBand{ -44, 41.4f, 41.4f, 0 }, FBand{ -37, 40.4f, 40.4f, 0 } }) Shell(Q[S_Gold], Put(0, 0, B.Z), 22, { { 0, B.X, B.X, 0 }, { 3.6f, B.X - .8f, B.X - .8f, 0 } });
			for (int I = 0; I < 6; ++I) { const FPlace C{ Rotate({ 0, float(I) * 60, 0 }, { 45.4f, 0, 0 }) + FV3{ 0, 0, -80 }, { 9, float(I) * 60, 0 }, 1 }; Q[S_Gold].Box(C, { 4, 4.6f, 28 }); FPlace X = C; X.At = C.Apply({ 0, 0, 17 }); Q[S_Gold].Box(X, { 4, 17, 4.6f }); }
			for (int I = 0; I < 4; ++I) Q[S_Dark].Gem(Rotate({ 0, 31 + (I % 2 ? 4.f : -3.f), 0 }, { 67 - float(I) * 5.8f, 0, 0 }) + FV3{ 0, 0, -115 + float(I) * 11 }, { 2.4f, 2.2f, 9 }, { 0, 31, I % 2 ? 20.f : -20.f });
			Q[S_FoeIron].Prism(Put(0, 0, -128), 6, 4, 4, 4, 4, 30); Shell(Q[S_FoeIron], Put(0, 0, -150), 9, { { 0, 9, 9, 0 }, { 8, 17, 17, 0 }, { 18, 15, 15, 0 }, { 26, 5, 5, 0 } });
		}
		return M;
	}
	FModel BuildBellRoom(float Radius, FV3 Lantern, const std::vector<FV3>& Braziers)
	{
		FModel M; Node(M, ENode::Fixed, -1, {}); FPart* Q = M.Nodes[0].Parts;
		for (const FV3& B : Braziers)
		{
			for (int I = 0; I < 3; ++I) Q[S_FoeIron].Prism({ B + Rotate({ 0, float(I) * 120, 0 }, { 24, 0, 0 }), { 14, float(I) * 120, 0 }, 1 }, 4, 3.5f, 3.5f, 3, 3, 92);
			Q[S_FoeIron].Prism({ B + FV3{ 0, 0, 84 }, {}, 1 }, 8, 14, 14, 42, 42, 26); Q[S_Gold].Prism({ B + FV3{ 0, 0, 108 }, {}, 1 }, 8, 44, 44, 44, 44, 5);
		}
		const FV3 L = Lantern + FV3{ -10, 268, 0 };	// across the passage from the fire
		Q[S_Bark].Prism({ L, {}, 1 }, 6, 6, 6, 4, 4, 230); Q[S_Bark].Box({ L + FV3{ 0, -24, 214 }, {}, 1 }, { 6, 62, 6 }); Q[S_Bell].Prism({ L + FV3{ 0, -48, 150 }, {}, 1 }, 6, 13, 13, 13, 13, 4); Q[S_Window].Prism({ L + FV3{ 0, -48, 154 }, {}, 1 }, 6, 9, 9, 9, 9, 30); Q[S_Bell].Prism({ L + FV3{ 0, -48, 184 }, {}, 1 }, 6, 15, 15, 3, 3, 14);
		for (int I = 0; I < 6; ++I) Q[S_Bell].Prism({ L + FV3{ 0, -48, 154 } + Rotate({ 0, float(I) * 60, 0 }, { 11, 0, 0 }), {}, 1 }, 4, 1.4f, 1.4f, 1.4f, 1.4f, 30);
		return M;
	}

	// ---------- Ash ----------
	// Everything in this world is ash pressed back into shape. The shapes above are the armature.
	// This pass adds the clay: rounded edges, the unevenness of hands, dust where ash settles and cracks where the fire still shows.
	static float Lattice(int X, int Y, int Z)
	{
		unsigned H = unsigned(X) * 374761393u + unsigned(Y) * 668265263u + unsigned(Z) * 2147483647u; H = (H ^ (H >> 13)) * 1274126177u;
		return float((H ^ (H >> 16)) & 0xffffu) / 65535.f;
	}
	static float Noise(FV3 P)	// smooth, 0 to 1
	{
		const float FX = std::floor(P.X), FY = std::floor(P.Y), FZ = std::floor(P.Z); const int X = int(FX), Y = int(FY), Z = int(FZ);
		const auto S = [](float T) { return T * T * (3 - 2 * T); }; const auto Mix = [](float A, float B, float T) { return A + (B - A) * T; };
		const float U = S(P.X - FX), V = S(P.Y - FY), T = S(P.Z - FZ);
		return Mix(Mix(Mix(Lattice(X, Y, Z), Lattice(X + 1, Y, Z), U), Mix(Lattice(X, Y + 1, Z), Lattice(X + 1, Y + 1, Z), U), V),
			Mix(Mix(Lattice(X, Y, Z + 1), Lattice(X + 1, Y, Z + 1), U), Mix(Lattice(X, Y + 1, Z + 1), Lattice(X + 1, Y + 1, Z + 1), U), V), T);
	}
	// How ash takes to each material: share of ash, share of hand-made unevenness, share of glowing cracks
	struct FAshNature { float Ash, Hand, Crack; };
	static FAshNature NatureOf(int Slot)
	{
		switch (Slot)
		{
		case S_Gold: case S_Bell: return { .22f, .5f, 0 };				// the bell's own metal never burned
		case S_Roast: case S_Crisp: return { .3f, .9f, .6f };			// basted too often for ash to stick
		case S_Shard: return { .25f, .25f, .25f };
		case S_Banner: case S_Cape: case S_FoeCloth: case S_Coat: case S_CoatDark: case S_Hoodie: case S_HoodieDark: case S_Trouser: case S_Leather: case S_LeatherDark: case S_Hair: return { .5f, .7f, .2f };	// color is what is still remembered
		case S_Stone: case S_StoneLight: case S_StoneDark: return { .7f, 1, 0 };
		case S_Dark: case S_Bark: return { .45f, .8f, .8f };
		case S_Robe: case S_RobeTrim: case S_Vestment: case S_VestmentDark: case S_Linen: return { .5f, 1, 1 };
		default: return { 1, 1, 1 };
		}
	}
	static float CrackAt(FV3 P, float Size)
	{
		// Two folded noises: thin winding lines that only appear in patches
		const float Line = std::fabs(Noise(P * (1 / Size)) - .5f) + .16f * std::fabs(Noise(P * (2.3f / Size) + FV3{ 9, 4, 7 }) - .5f);
		const float Patch = std::min(1.f, std::max(0.f, (Noise(P * (.45f / Size) + FV3{ 31, 17, 5 }) - .49f) * 8));
		return Patch * std::max(0.f, 1 - Line / .085f);
	}
	void Sculpt(FModel& Model, const FLook& Look, float Detail)
	{
		for (size_t NodeIndex = 0; NodeIndex < Model.Nodes.size(); ++NodeIndex) for (int Slot = 0; Slot < NumSlots; ++Slot)
		{
			FPart& Part = Model.Nodes[NodeIndex].Parts[Slot];
			if (Model.Nodes[NodeIndex].bCrisp) continue;
			switch (Slot) { case S_Shadow: case S_Flame: case S_FlameCore: case S_Window: case S_Eclipse: case S_EclipseDisc: case S_FoeEye: case S_RedEye: case S_Ruby: continue; default: break; }
			if (Part.Tris.empty()) continue;
			const FAshNature Nature = NatureOf(Slot);
			const FV3 Seed{ float(NodeIndex) * 37.3f, float(NodeIndex) * 11.9f, Model.Grain };
			const float CrackSize = Look.CrackSize * std::max(1.f, Detail / 5);	// lines never get thinner than the clay can show

			// Cut long edges in half, then cut finer along the cracks. Each cut depends only on the edge, so neighbors always agree.
			struct FTri { FV3 V[3]; };
			std::vector<FTri> Done, Next;
			for (size_t I = 0; I + 2 < Part.Tris.size(); I += 3) Done.push_back({ { Part.Pos[size_t(Part.Tris[I])], Part.Pos[size_t(Part.Tris[I + 1])], Part.Pos[size_t(Part.Tris[I + 2])] } });
			const auto Refine = [&](const auto& Cut)
			{
				bool bAny = false; Next.clear();
				for (const FTri& T : Done)
				{
					const FV3 A = T.V[0], B = T.V[1], C = T.V[2], AB = (A + B) * .5f, BC = (B + C) * .5f, CA = (C + A) * .5f;
					const int Which = (Cut(A, B) ? 1 : 0) + (Cut(B, C) ? 2 : 0) + (Cut(C, A) ? 4 : 0);
					bAny |= Which != 0;
					switch (Which)
					{
					case 0: Next.push_back(T); break;
					case 1: Next.push_back({ { A, AB, C } }); Next.push_back({ { AB, B, C } }); break;
					case 2: Next.push_back({ { A, B, BC } }); Next.push_back({ { A, BC, C } }); break;
					case 4: Next.push_back({ { A, B, CA } }); Next.push_back({ { CA, B, C } }); break;
					case 3: Next.push_back({ { AB, B, BC } }); Next.push_back({ { A, AB, BC } }); Next.push_back({ { A, BC, C } }); break;
					case 6: Next.push_back({ { BC, C, CA } }); Next.push_back({ { B, BC, CA } }); Next.push_back({ { B, CA, A } }); break;
					case 5: Next.push_back({ { CA, A, AB } }); Next.push_back({ { C, CA, AB } }); Next.push_back({ { C, AB, B } }); break;
					default: Next.push_back({ { A, AB, CA } }); Next.push_back({ { AB, B, BC } }); Next.push_back({ { CA, BC, C } }); Next.push_back({ { AB, BC, CA } }); break;
					}
				}
				Done.swap(Next);
				return bAny;
			};
			const auto Long = [&](FV3 A, FV3 B)
			{
				const FV3 Mid = (A + B) * .5f, D = B - A; const float Limit = Detail * (1 + std::max(0.f, std::sqrt(Dot(Mid, Mid)) - 1500) / 160);
				return Dot(D, D) > Limit * Limit;
			};
			for (int Pass = 0; Pass < 9 && Refine(Long); ++Pass) {}
			if (Nature.Crack > 0 && Detail < 10) for (int Pass = 0; Pass < 2; ++Pass)
			{
				Refine([&](FV3 A, FV3 B) { const FV3 D = B - A; return Dot(D, D) > Detail * Detail * .13f && CrackAt((A + B) * .5f + Seed, CrackSize) > .15f; });
			}

			// Join corners that share a place
			std::map<std::tuple<long, long, long>, int> Found; std::vector<FV3> Points; std::vector<int> Corner; Corner.reserve(Done.size() * 3);
			for (const FTri& T : Done) for (const FV3& V : T.V)
			{
				const auto Key = std::make_tuple(std::lround(V.X * 20), std::lround(V.Y * 20), std::lround(V.Z * 20));
				const auto Put1 = Found.emplace(Key, int(Points.size())); if (Put1.second) Points.push_back(V);
				Corner.push_back(Put1.first->second);
			}
			// Round the edges off a little, then press the surface unevenly
			std::vector<FV3> Sum(Points.size()); std::vector<float> Count(Points.size()), Short(Points.size(), 1e9f);
			for (size_t I = 0; I < Corner.size(); ++I)
			{
				const size_t A = size_t(Corner[I]), B = size_t(Corner[I % 3 == 2 ? I - 2 : I + 1]); const FV3 D = Points[B] - Points[A]; const float L = std::sqrt(Dot(D, D));
				Sum[A] = Sum[A] + Points[B]; Sum[B] = Sum[B] + Points[A]; Count[A] += 1; Count[B] += 1; Short[A] = std::min(Short[A], L); Short[B] = std::min(Short[B], L);
			}
			std::vector<FV3> Shaped = Points;
			for (size_t I = 0; I < Points.size(); ++I)
			{
				const FV3 P = Points[I] + Seed; const float Scale = Detail < 10 ? 1.f : 6.f;
				if (Count[I] > 0)
				{
					FV3 Pull = (Sum[I] * (1 / Count[I]) - Points[I]) * Look.ClayRound; const float L = std::sqrt(Dot(Pull, Pull)), Most = .22f * Short[I];
					if (L > Most) Pull = Pull * (Most / L);
					Shaped[I] = Shaped[I] + Pull;
				}
				const auto Push = [&](float Size, FV3 Off) { const FV3 Q = P * (1 / (Size * Scale)) + Off; return FV3{ Noise(Q) - .5f, Noise(Q + FV3{ 41, 0, 0 }) - .5f, Noise(Q + FV3{ 0, 41, 0 }) - .5f }; };
				Shaped[I] = Shaped[I] + (Push(9, { 3, 8, 1 }) * 1.5f + Push(3.2f, { 5, 2, 9 }) * .6f) * (Look.ClayHand * Nature.Hand * Scale);
			}

			// Soft normals inside a surface, a crisp line where two surfaces meet
			const size_t Faces = Corner.size() / 3; std::vector<FV3> Flat(Faces); std::vector<std::vector<int>> Around(Points.size());
			for (size_t F = 0; F < Faces; ++F)
			{
				const FV3 A = Shaped[size_t(Corner[F * 3])], B = Shaped[size_t(Corner[F * 3 + 1])], C = Shaped[size_t(Corner[F * 3 + 2])];
				Flat[F] = Cross(B - A, C - A) * -1.f;
				for (size_t K = 0; K < 3; ++K) Around[size_t(Corner[F * 3 + K])].push_back(int(F));
			}
			const float Crease = std::cos(ToRad(Look.ClayCrease));
			Part.Clear();
			for (size_t F = 0; F < Faces; ++F)
			{
				if (Dot(Flat[F], Flat[F]) < 1e-10f) continue;
				const FV3 Mine = Unit(Flat[F]);
				for (size_t K = 0; K < 3; ++K)
				{
					const size_t V = size_t(Corner[F * 3 + K]); FV3 N;
					for (const int Other : Around[V]) if (Dot(Unit(Flat[size_t(Other)]), Mine) > Crease) N = N + Flat[size_t(Other)];
					N = Unit(N);
					const FV3 P = Points[V] + Seed; const float Broad = Detail < 10 ? 1.f : 7.f;
					const float Mottle = Noise(P * (1 / (11 * Broad))) * .6f + Noise(P * (1 / (3.5f * Broad))) * .4f, Up = std::max(0.f, N.Z);
					FV3 Ash;
					Ash.X = std::min(1.f, std::max(0.f, Nature.Ash * (Look.AshAmount * (.8f + .4f * Mottle) + Look.AshDust * Up * Up * (.4f + Mottle))));
					Ash.Y = std::max(.2f, (.84f + .3f * Mottle) * (1 - .3f * std::max(0.f, -N.Z)));
					Ash.Z = Detail < 10 ? std::min(1.f, Nature.Crack * CrackAt(P, CrackSize)) : 0;
					Part.Tris.push_back(int(Part.Pos.size())); Part.Pos.push_back(Shaped[V]); Part.Normal.push_back(N); Part.Ash.push_back(Ash);
				}
			}
		}
	}

	// ---------- Arena ----------
	FTurn SunTurn(const FLook& L) { return { L.SunPitch, L.SunYaw, 0 }; }

	// A pointed arch across the local Y axis, built from wedges
	static void Arch(FPart& P, const FPlace& W, float Width, float Spring, float Rise, float Thick, float Deep, float From, float To)
	{
		const int N = 7;
		for (float Side : { -1.f, 1.f })
		{
			std::vector<FV3> In, Out;
			for (int I = 0; I <= N; ++I)
			{
				// Each side is a sixth of a circle centred on the opposite foot, which makes the point
				const float A = float(I) / float(N) * Tau / 6, High = Rise / .866f;
				const float Y = (std::cos(A) - .5f) * Width, Z = Spring + std::sin(A) * High, Grow = Thick * (1 + .5f * float(I) / float(N));
				In.push_back({ 0, Side * Y, Z }); Out.push_back({ 0, I == N ? 0.f : Side * (Y + Thick * std::cos(A)), Z + (I == N ? Grow * 1.25f : Thick * std::sin(A)) });
			}
			for (int I = 0; I < N; ++I)
			{
				const float K = float(I) / float(N); const float Along = Side < 0 ? K * .5f : 1 - K * .5f;
				if (Along < From || Along > To) continue;
				const FV3 D{ Deep * .5f, 0, 0 }; const FV3 V[4] = { In[I], In[I + 1], Out[I + 1], Out[I] };
				FV3 Mid; for (FV3 Q : V) Mid = Mid + Q * .25f;
				for (float F : { -1.f, 1.f }) { std::vector<FV3> Loop; for (FV3 Q : V) Loop.push_back(W.Apply(Q + D * F)); P.Face(Loop, Rotate(W.Turn, { F, 0, 0 })); }
				for (int E = 0; E < 4; ++E) { const FV3 A = V[E], B = V[(E + 1) % 4]; P.Face({ W.Apply(A - D), W.Apply(B - D), W.Apply(B + D), W.Apply(A + D) }, Rotate(W.Turn, (A + B) * .5f - Mid)); }
			}
		}
	}
	static void Tree(FPart& P, FPlace W, float H, int Depth, float Seed)
	{
		P.Prism(W, 5, H * .09f, H * .09f, H * .05f, H * .05f, H);
		if (!Depth) return;
		for (int I = 0; I < 3; ++I)
		{
			FPlace B; B.At = W.Apply({ 0, 0, H * (.96f - .16f * float(I)) });
			B.Turn = { W.Turn.Pitch + 28 + 24 * Hash(Seed + float(I)), W.Turn.Yaw + 120 * float(I) + 60 * Hash(Seed + 5 + float(I)), 0 };
			Tree(P, B, H * .62f, Depth - 1, Seed * 3 + float(I) + 1);
		}
	}

	EDress FindDress(const char* Name) { const std::string N = Name; return N == "Lanterns" ? EDress::Lanterns : N == "Bones" ? EDress::Bones : EDress::Bells; }

	// A wall across the local Y axis with a pointed window through it. Half is half its width, Hole half the window's.
	static void PiercedWall(FPart& Q, FPart& Edge, const FPlace& W, float Half, float Top, float Hole, float Sill, float Spring, float Rise, float Deep)
	{
		const float D = Deep * .5f; std::vector<FV3> Cut{ { 0, Hole, Sill } };
		for (int I = 0; I <= 6; ++I) { const float A = float(I) / 6 * Tau / 6; Cut.push_back({ 0, (std::cos(A) - .5f) * Hole * 2, Spring + std::sin(A) * Rise / .866f }); }
		for (float Face : { -1.f, 1.f })
		{
			const FV3 F{ Face * D, 0, 0 }, Out = Rotate(W.Turn, { Face, 0, 0 }); const auto At = [&](float Y, float Z) { return W.Apply(F + FV3{ 0, Y, Z }); };
			Q.Face({ At(-Half, -20), At(Half, -20), At(Half, Sill), At(-Half, Sill) }, Out);
			Q.Face({ At(-Half, Spring + Rise), At(Half, Spring + Rise), At(Half, Top), At(-Half, Top) }, Out);
			for (float Side : { -1.f, 1.f }) for (size_t I = 1; I < Cut.size(); ++I) Q.Face({ At(Side * Cut[I - 1].Y, Cut[I - 1].Z), At(Side * Half, Cut[I - 1].Z), At(Side * Half, Cut[I].Z), At(Side * Cut[I].Y, Cut[I].Z) }, Out);
		}
		for (float Side : { -1.f, 1.f }) for (size_t I = 1; I < Cut.size(); ++I)
		{
			const FV3 A{ -D, Side * Cut[I - 1].Y, Cut[I - 1].Z }, B{ -D, Side * Cut[I].Y, Cut[I].Z }, G{ Deep, 0, 0 };
			Edge.Face({ W.Apply(A), W.Apply(B), W.Apply(B + G), W.Apply(A + G) }, Rotate(W.Turn, { 0, -Side, -.3f }));
		}
		Edge.Box({ W.Apply({ -D - 6, 0, Sill - 12 }), W.Turn, 1 }, { Deep + 34, Hole * 2 + 26, 16 });
		Q.Box({ W.Apply({ 0, 0, Top }), W.Turn, 1 }, { Deep, Half * 2, 4 });
	}
	// A stone rib bent through a row of points in the local XZ plane
	static void Rib(FPart& Q, const FPlace& W, const std::vector<FV3>& Way, float Wide, float Tall)
	{
		for (size_t I = 1; I < Way.size(); ++I)
		{
			const FV3 A = Way[I - 1], B = Way[I], U = Unit(B - A), N = Unit(Cross({ 0, 1, 0 }, U)) * (Tall * .5f), S{ 0, Wide * .5f, 0 };
			const FV3 E[4] = { N + S, N - S, N * -1.f - S, N * -1.f + S };
			for (int K = 0; K < 4; ++K) { const FV3 L = E[K], R = E[(K + 1) % 4]; Q.Face({ W.Apply(A + L), W.Apply(A + R), W.Apply(B + R), W.Apply(B + L) }, Rotate(W.Turn, L + R)); }
			if (I == 1 || I + 1 == Way.size()) { const FV3 At = I == 1 ? A : B; Q.Face({ W.Apply(At + E[0]), W.Apply(At + E[1]), W.Apply(At + E[2]), W.Apply(At + E[3]) }, Rotate(W.Turn, U * (I == 1 ? -1.f : 1.f))); }
		}
	}
	static void Skull(FPart* P, FV3 At, float Yaw, float Size)
	{
		const FPlace W{ At, { 0, Yaw, 0 }, Size };	// looks along local X
		P[S_Bone].Gem(W.Apply({ 0, 0, 1 }), FV3{ 1, .86f, .95f } * Size, { 0, Yaw, 0 }); P[S_Bone].Box({ W.Apply({ .42f, 0, -.75f }), W.Turn, Size }, { .8f, .85f, .8f }, 1.2f);
		for (float Side : { -1.f, 1.f }) P[S_EclipseDisc].Gem(W.Apply({ .72f, Side * .32f, .72f }), FV3{ .2f, .22f, .24f } * Size, W.Turn);
	}
	static void Candles(FPart* P, FV3 At, float Seed, int Count)
	{
		for (int I = 0; I < Count; ++I)
		{
			const float H = Hash(Seed + float(I)), A = Tau * (float(I) / float(Count) + H * .1f), R = I ? 9 + 7 * H : 0, Tall = 12 + 22 * Hash(Seed + float(I) + 9); const FV3 C = At + FV3{ std::cos(A) * R, std::sin(A) * R, 0 };
			P[S_Wax].Prism({ C, {}, 1 }, 6, 3.6f, 3.6f, 3, 3, Tall); P[S_FlameCore].Gem(C + FV3{ 0, 0, Tall + 5 }, { 1.5f, 1.5f, 4.6f }, {});
		}
	}
	static void HungChain(FPart& Q, FV3 From, float Length) { for (float Z = 0; Z < Length; Z += 26) ChainLink(Q, From + FV3{ 0, 0, -Z - 13 }, { 90, std::fmod(Z / 26, 2.f) > .5f ? 90.f : 0.f, 0 }, 30, 12, 4); }

	FArena BuildArena(float Radius, FV3 Ember, const FLook& Look, EDress Dress, bool bWayIn)
	{
		FArena A; A.Ember = Ember; FModel& M = A.Model;
		Node(M, ENode::Fixed, -1, {});
		std::vector<FNode> Extra;
		{
			FNode& G = M.Nodes[0]; FPart* P = G.Parts;
			P[S_Shadow].Prism(Put(0, 0, -160), 40, 14000, 14000, 14000, 14000, 100);
			P[S_StoneDark].Prism(Put(0, 0, -62), 28, Radius + 420, Radius + 420, Radius + 330, Radius + 330, 55);
			// Paving in rings. The slabs meet, so the floor reads as one worn surface with fine joints.
			const int Rings = 8; const float First = 182, Edge = Radius + 40, Step = (Edge - First) / float(Rings);
			for (int R = 0; R < Rings; ++R)
			{
				const float In = First + Step * float(R), Mid = In + Step * .5f; const int N = 14 * std::max(1, int(Mid * Tau / 150 / 14 + .5f)); const bool bBorder = R == Rings - 1 || R == 3;
				for (int I = 0; I < N; ++I)
				{
					const float Seed = float(R * 71 + I), Ang = Tau * (float(I) + (R % 2 ? .5f : 0.f)) / float(N), Half = Tau * .5f / float(N) - 1.3f / Mid, Drop = 1.4f * Hash(Seed), Tone = Hash(Seed + 40);
					const auto At = [&](float Rad, float Off) { return FV3{ std::cos(Ang + Off) * Rad, std::sin(Ang + Off) * Rad, -Drop }; };
					P[bBorder ? S_StoneDark : Tone < .8f ? S_Stone : S_StoneLight].Face({ At(In + 1.3f, -Half), At(In + Step - 1.3f, -Half), At(In + Step - 1.3f, Half), At(In + 1.3f, Half) }, { 0, 0, 1 });
				}
			}
			P[S_Dark].Ring({ 0, 0, -4 }, 0, Edge, 0, Tau, 56);	// what shows in the joints
			// Metal set into the floor: a sun around a bell. The bell never burned, so this did not either.
			P[S_StoneDark].Prism(Put(0, 0, -12), 28, 180, 180, 180, 180, 11.4f);
			P[S_Gold].Ring({ 0, 0, .8f }, 158, 168, 0, Tau, 40); P[S_Gold].Ring({ 0, 0, .8f }, First + Step * 3 - 2.5f, First + Step * 3 + 2.5f, 0, Tau, 72); P[S_Gold].Ring({ 0, 0, .8f }, First + Step * 4 - 2.5f, First + Step * 4 + 2.5f, 0, Tau, 72); P[S_Gold].Ring({ 0, 0, .8f }, Edge - Step - 3, Edge - Step + 3, 0, Tau, 84);
			P[S_Gold].Face({ { -62, -48, .9f }, { -48, -48, .9f }, { 10, -34, .9f }, { 58, -14, .9f }, { 66, 0, .9f }, { 58, 14, .9f }, { 10, 34, .9f }, { -48, 48, .9f }, { -62, 48, .9f } }, { 0, 0, 1 });
			P[S_Gold].Ring({ -76, 0, .9f }, 0, 11, 0, Tau, 8);
			for (int I = 0; I < 14; ++I)	// one ray for each pier
			{
				const float Ang = Tau * (float(I) + .5f) / 14, L = Step * 3 - 14, W = .034f; const auto At = [&](float Off, float R) { return FV3{ std::cos(Ang + Off) * R, std::sin(Ang + Off) * R, .8f }; };
				P[S_Gold].Face({ At(-W, 184), At(0, 184 + L), At(W, 184) }, { 0, 0, 1 }); P[S_Gold].Face({ At(-.006f, First + Step * 4 + 8), At(-.004f, Edge - Step - 8), At(.004f, Edge - Step - 8), At(.006f, First + Step * 4 + 8) }, { 0, 0, 1 });
			}

			// A round chapter house of fourteen bays: wall, windows and the ribs of a vault that has fallen in.
			// The way in is bay 6. Bays 13, 0 and 1 have come down, and the dusk and the bell tower stand in the gap.
			const int Bays = 14; const float Wall = Radius + 150, Half = Wall * std::tan(Tau * .5f / Bays), Corner = Wall / std::cos(Tau * .5f / Bays), Deep = 70, Top = 930, Spring = 590, Sill = 340, Hole = 122;
			for (int I = 0; I < Bays; ++I)
			{
				const float Deg = 360.f * (float(I) + .5f) / Bays, Next = 360.f * float(I + 1) / Bays; const bool bDoor = I == 6, bOpen = I == 13 || I == 0 || I == 1;
				const FPlace Bay{ Rotate({ 0, Next, 0 }, { Wall, 0, 0 }), { 0, Next, 0 }, 1 }, Pier{ Rotate({ 0, Deg, 0 }, { Corner, 0, 0 }), { 0, Deg, 0 }, 1 };
				const auto In = [&](float X, float Y, float Z, float Turn = 0) { return FPlace{ Bay.Apply({ X, Y, Z }), { 0, Next + Turn, 0 }, 1 }; };
				const auto On = [&](float X, float Y, float Z) { return FPlace{ Pier.Apply({ X, Y, Z }), Pier.Turn, 1 }; };
				const float Face = -Deep * .5f;
				if (!bDoor)	// two steps round the foot of the wall
				{
					P[S_StoneDark].Box(In(Face - 34, 0, -4), { 72, Half * 2 - 14, 18 }); P[S_Stone].Box(In(Face - 18, 0, 14), { 38, Half * 2 - 30, 17 });
				}
				if (bDoor)
				{
					Arch(P[S_StoneLight], Bay, 380, 440, 270, 44, 104, -1, 2); Arch(P[S_Gold], Bay, 366, 440, 262, 8, 116, -1, 2);
					for (float Side : { -1.f, 1.f }) P[S_StoneLight].Box(In(0, Side * 212, -10), { 104, 44, 452 });
					PiercedWall(P[S_Stone], P[S_StoneLight], Bay, Half, Top - 40, 208, -20, 440, 300, Deep);
				}
				else if (bOpen)
				{
					// The sill is all that is left, and the bare tracery above it
					const float High = I == 0 ? 96.f : 150.f;
					P[S_Stone].Box(In(0, 0, -20), { Deep, Half * 2, High + 20 });
					for (int K = 0; K < 7; ++K) { const float Q = float(I * 17 + K), Sz = 34 + 40 * Hash(Q); P[K % 3 ? S_Stone : S_StoneLight].Box(In((Hash(Q + 1) - .5f) * 14, (float(K) - 3) * Half * .29f, High, (Hash(Q + 2) - .5f) * 26), { Deep * .9f, Half * .28f, Sz * (I == 0 ? .5f : 1.f) }, .86f); }
					Arch(P[S_StoneLight], Bay, Half * 2 - 96, Spring, 300, 40, 66, I == 1 ? 0.f : -1, I == 1 ? .3f : 2);
					for (int K = 0; K < 9; ++K)	// what fell, swept against the wall
					{
						const float Q = float(I * 13 + K), Sz = 20 + 34 * Hash(Q + 5); FPlace Rub = In(-44 - 34 * Hash(Q), (Hash(Q + 1) - .5f) * Half * 1.7f, 4, Hash(Q + 3) * 360); Rub.Turn.Pitch = Hash(Q + 2) * 40 - 20; Rub.Turn.Roll = Hash(Q + 4) * 40 - 20;
						P[K % 3 ? S_Stone : S_StoneLight].Box(Rub, { Sz, Sz * .8f, Sz * .7f }, .85f);
					}
				}
				else
				{
					PiercedWall(P[S_Stone], P[S_StoneLight], Bay, Half, Top, Hole, Sill, Spring, 220, Deep);
					// Two lights and a rose, leaded in small panes
					for (float Side : { -1.f, 1.f }) { FPlace One = In(6, Side * Hole * .5f, 0); Arch(P[S_StoneDark], One, Hole - 12, Spring - 20, 96, 9, 24, -1, 2); P[S_StoneDark].Box(In(6, Side * (Hole - 5), Sill), { 24, 10, Spring - 20 - Sill }); }
					P[S_StoneDark].Box(In(6, 0, Sill), { 26, 13, Spring - 20 - Sill });
					for (int Row = 0; Row < 8; ++Row) for (int Col = 0; Col < 4; ++Col)
					{
						const float Y0 = -Hole + float(Col) * Hole * .5f, Z0 = Sill + 4 + float(Row) * 34, H = Hash(float(I * 41 + Row * 7 + Col)), Far = Z0 + 34 > Spring - 14 ? .18f : 0;
						if (H > .93f) continue;	// a pane is out here and there
						const float L = Y0 + 4 + (Col == 0 ? Far * 60 : 0), R = Y0 + Hole * .5f - 4 - (Col == 3 ? Far * 60 : 0); const bool bDeep = Row % 4 == 3 ? Col == 1 || Col == 2 : Col == 0 || Col == 3;
						for (float F : { -1.f, 1.f }) P[bDeep ? S_GlassDeep : S_Glass].Face({ Bay.Apply({ 8 + F, L, Z0 + 2 }), Bay.Apply({ 8 + F, R, Z0 + 2 }), Bay.Apply({ 8 + F, R, Z0 + 32 }), Bay.Apply({ 8 + F, L, Z0 + 32 }) }, Rotate(Bay.Turn, { F, 0, 0 }));
					}
					{
						const float Z = Spring + 108, R0 = 15, R1 = 44;
						const auto Pane = [&](float Rad, float Ang) { return Bay.Apply({ 7, std::cos(Ang) * Rad, Z + std::sin(Ang) * Rad }); };
						for (int K = 0; K < 8; ++K) { const float B = Tau * float(K) / 8, C = B + Tau / 8 - .1f; P[K % 2 ? S_Glass : S_GlassDeep].Sheet({ Pane(R0, B), Pane(R1, B), Pane(R1, C), Pane(R0, C) }); }
						for (int K = 0; K < 12; ++K) { const float B = Tau * (float(K) + .5f) / 12; FPlace O{ Bay.Apply({ 4, std::cos(B) * 51, Z + std::sin(B) * 51 - 7 }), { 0, Next, 0 }, 1 }; P[S_StoneDark].Box(O, { 22, 27, 14 }); }
						P[S_Glass].Sheet({ Pane(11, 0), Pane(11, 1.57f), Pane(11, 3.14f), Pane(11, 4.71f) });
					}
					// Blind arches along the foot of the wall
					for (int K = -1; K <= 1; ++K)
					{
						const float Y = float(K) * 126; const FPlace N = In(Face - 7, Y, 0); Arch(P[S_StoneLight], N, 92, 196, 74, 12, 20, -1, 2);
						for (float Side : { -1.f, 1.f }) { P[S_StoneLight].Prism(In(Face - 9, Y + Side * 53, 31), 6, 8, 8, 7, 7, 160); P[S_StoneLight].Box(In(Face - 9, Y + Side * 53, 188), { 22, 24, 12 }); }
						P[S_StoneDark].Face({ Bay.Apply({ Face - 1, Y - 46, 31 }), Bay.Apply({ Face - 1, Y + 46, 31 }), Bay.Apply({ Face - 1, Y + 46, 196 }), Bay.Apply({ Face - 1, Y + 24, 244 }), Bay.Apply({ Face - 1, Y, 270 }), Bay.Apply({ Face - 1, Y - 24, 244 }), Bay.Apply({ Face - 1, Y - 46, 196 }) }, Rotate(Bay.Turn, { -1, 0, 0 }));
						if (Dress == EDress::Bones) for (int Z = 0; Z < 5; ++Z) for (int C = -1; C <= 1; ++C) { const float Q = float(I * 101 + K * 31 + Z * 7 + C); if (Hash(Q) > .1f) Skull(P, Bay.Apply({ Face - 5, Y + float(C) * 27 + (Z % 2 ? 6.f : -6.f), 42 + float(Z) * 31 }), Next + 180 + (Hash(Q + 3) - .5f) * 40, 13); }
					}
					P[S_StoneLight].Box(In(Face - 6, 0, 296), { 26, Half * 2 - 60, 14 }); P[S_Gold].Box(In(Face - 7, 0, 310), { 20, Half * 2 - 60, 5 });
					// The broken top of the wall
					for (int K = 0; K < 5; ++K) { const float Q = float(I * 19 + K); if (Hash(Q) > .25f) P[K % 2 ? S_Stone : S_StoneDark].Box(In(0, (float(K) - 2) * Half * .4f, Top, 0), { Deep * .92f, Half * .39f, 26 + 74 * Hash(Q + 1) }, .94f); }
				}

				// Piers, with a rib springing from each
				P[S_StoneDark].Prism(On(0, 0, -14), 8, 92, 92, 78, 78, 62); P[S_StoneLight].Prism(On(0, 0, 48), 8, 78, 78, 66, 66, 12);
				P[S_Stone].Prism(On(0, 0, 58), 8, 58, 58, 55, 55, 640);
				for (float Side : { -1.f, 0.f, 1.f }) { P[S_StoneLight].Prism(On(Side == 0 ? -58.f : -38.f, Side * 42, 50), 6, 14, 14, 13, 13, 630); P[S_Gold].Prism(On(Side == 0 ? -58.f : -38.f, Side * 42, 338), 6, 17, 17, 17, 17, 9); }
				P[S_Gold].Prism(On(0, 0, 672), 8, 74, 74, 78, 78, 9); P[S_StoneLight].Prism(On(0, 0, 681), 8, 76, 76, 94, 94, 36);
				{
					// Whole on the side you come in by, broken off toward the gap
					const float Off = std::fabs(std::fmod(Deg + 180, 360.f) - 180) / 180, Share = Off < .12f ? .2f : Off < .3f ? .42f : I == 4 || I == 10 ? .66f : 1.f; const int N = 9; std::vector<FV3> Way, Trim;
					for (int K = 0; K <= N; ++K) { const float T = float(K) / N; if (T > Share + .01f) break; const float B = T * 1.36f; const FV3 V{ -(Corner - 250) * (1 - std::cos(B)) / (1 - std::cos(1.36f)), 0, 716 + 560 * std::sin(B) / std::sin(1.36f) }; Way.push_back(V); Trim.push_back(V + FV3{ 0, 0, -31 }); }
					Rib(P[S_StoneLight], Pier, Way, 46, 58); Rib(P[S_Gold], Pier, Trim, 12, 9);
					// What hangs from the ribs
					if (Share > .6f && I != 5 && I != 6 + 1)
					{
						const FV3 Hook = Pier.Apply(Way[size_t(I % 2 ? 4 : 5)]); const float Drop = 90 + 120 * Hash(Deg);
						if (Dress == EDress::Bells)
						{
							HungChain(P[S_FoeIron], Hook, Drop); const FV3 B = Hook + FV3{ 0, 0, -Drop }; const float Sz = .55f + .35f * Hash(Deg + 3);
							const auto Ring = [&](float Z, float R0, float R1, float H) { P[S_Bell].Prism({ B + FV3{ 0, 0, Z * Sz }, {}, 1 }, 12, R0 * Sz, R0 * Sz, R1 * Sz, R1 * Sz, H * Sz); };
							Ring(-14, 20, 12, 14); Ring(-34, 52, 20, 20); Ring(-100, 62, 52, 66); Ring(-124, 86, 62, 24); P[S_Gold].Prism({ B + FV3{ 0, 0, -128 * Sz }, {}, 1 }, 12, 88 * Sz, 88 * Sz, 88 * Sz, 88 * Sz, 6); P[S_Dark].Gem(B + FV3{ 0, 0, -132 * Sz }, FV3{ 13, 13, 16 } * Sz, {});
						}
						else if (Dress == EDress::Lanterns)
						{
							for (int K = 0; K < 2; ++K)
							{
								const FV3 Top1 = K ? Pier.Apply(Way[2]) : Hook; const float Long = Drop * (K ? .5f : 1.2f); HungChain(P[S_FoeIron], Top1, Long); const FV3 B = Top1 + FV3{ 0, 0, -Long };
								P[S_FoeIron].Prism({ B + FV3{ 0, 0, -16 }, {}, 1 }, 6, 26, 26, 4, 4, 18); P[S_Window].Prism({ B + FV3{ 0, 0, -58 }, {}, 1 }, 6, 14, 14, 16, 16, 42); P[S_FoeIron].Prism({ B + FV3{ 0, 0, -66 }, {}, 1 }, 6, 22, 22, 22, 22, 8);
								for (int C = 0; C < 6; ++C) P[S_FoeIron].Prism({ B + FV3{ 0, 0, -60 } + Rotate({ 0, float(C) * 60, 0 }, { 20, 0, 0 }), {}, 1 }, 4, 1.8f, 1.8f, 1.8f, 1.8f, 46);
							}
						}
						else
						{
							HungChain(P[S_FoeIron], Hook, Drop); const FV3 B = Hook + FV3{ 0, 0, -Drop };	// a wheel of bones and candles
							for (int C = 0; C < 10; ++C) { const FV3 O = Rotate({ 0, float(C) * 36, 0 }, { 62, 0, 0 }); P[S_Bone].Box({ B + O + FV3{ 0, 0, -30 }, { 0, float(C) * 36, 0 }, 1 }, { 9, 40, 9 }); if (C % 2) Candles(P, B + O + FV3{ 0, 0, -22 }, float(C) + Deg, 1); else Skull(P, B + O * 1.1f + FV3{ 0, 0, -40 }, float(C) * 36, 11); }
							for (int C = 0; C < 5; ++C) { const FV3 O = Rotate({ 0, float(C) * 72, 0 }, { 60, 0, -28 }); const float L = std::sqrt(Dot(O, O)); P[S_FoeIron].Box({ B + O, { std::atan2(60.f, 28.f) * 57.3f, float(C) * 72, 0 }, 1 }, { 3, 3, L }); }
						}
					}
				}
				if (I == 1 || I == 3 || I == 5 || I == 8 || I == 10 || I == 12)
				{
					const FV3 T = Rotate({ 0, Deg, 0 }, { Corner - 118, 0, 196 }); const FPlace W{ T, { 0, Deg, 0 }, 1 };	// an iron basket on a bracket
					P[S_FoeIron].Box({ W.Apply({ 26, 0, -14 }), W.Turn, 1 }, { 62, 9, 9 }); P[S_FoeIron].Prism({ T + FV3{ 0, 0, -22 }, W.Turn, 1 }, 8, 12, 12, 34, 34, 26); P[S_Gold].Prism({ T + FV3{ 0, 0, 3 }, W.Turn, 1 }, 8, 36, 36, 36, 36, 6);
					A.Torches.push_back(T + FV3{ 0, 0, 8 });
				}
				else if (I != 0 && I != 13)
				{
					FNode Cloth; Cloth.Kind = ENode::Banner; Cloth.Index = I; Cloth.Pivot = Pier.Apply({ -80, 0, 640 }); Cloth.Rest = { 0, Deg, 0 };
					Cloth.Parts[Dress == EDress::Bones ? S_Vestment : Dress == EDress::Lanterns ? S_Coat : S_Banner].Sheet({ { 0, -46, 0 }, { 0, 46, 0 }, { 0, 46, -300 }, { 0, 0, -350 }, { 0, -46, -300 } });
					for (float F : { -1.5f, 1.5f })
					{
						Cloth.Parts[S_Gold].Sheet({ { F, -20, -170 }, { F, 0, -125 }, { F, 20, -170 }, { F, 28, -180 }, { F, -28, -180 } }); Cloth.Parts[S_Gold].Sheet({ { F, -7, -184 }, { F, 7, -184 }, { F, 0, -200 } });
						for (float Side : { -1.f, 1.f }) Cloth.Parts[S_Gold].Sheet({ { F, Side * 39, 0 }, { F, Side * 43, 0 }, { F, Side * 43, -298 }, { F, Side * 39, -302 } });
					}
					Cloth.Parts[S_Gold].Prism({ { 0, -58, 0 }, { 0, 0, -90 }, 1 }, 6, 4, 4, 4, 4, 116);
					Extra.push_back(Cloth);
				}
				if (!bDoor && !bOpen && I % 2 == 0) for (float Side : { -1.f, 1.f }) Candles(P, Bay.Apply({ Face - 24, Side * (Half - 64), 31 }), Deg + Side, 5);
				if (Dress == EDress::Lanterns && !bDoor && !bOpen)	// a tide mark, and weed the water left behind
				{
					P[S_Bone].Box(In(Face - 1, 0, 276), { 4, Half * 2 - 60, 5 });
					for (int K = 0; K < 9; ++K) { const float Q = float(I * 23 + K), W0 = 5 + 7 * Hash(Q), Y = (float(K) - 4) * Half * .19f, L = 40 + 120 * Hash(Q + 1); P[S_VestmentDark].Sheet({ Bay.Apply({ Face - 23, Y - W0, 306 }), Bay.Apply({ Face - 23, Y + W0, 306 }), Bay.Apply({ Face - 25, Y + W0 * .6f, 306 - L }), Bay.Apply({ Face - 25, Y - W0 * .2f, 296 - L }) }); }
				}
				if (Dress == EDress::Bones && !bDoor) for (int K = 0; K < 8; ++K) { const float Q = float(I * 29 + K); const FV3 At = Bay.Apply({ Face - 22, (Hash(Q) - .5f) * Half * 1.6f, 36 }); if (Hash(Q + 1) > .55f) Skull(P, At + FV3{ 0, 0, 2 }, Next + 180 + 90 * (Hash(Q + 2) - .5f), 12); else P[S_Bone].Prism({ At, { 0, Hash(Q + 3) * 360, 84 }, 1 }, 5, 3, 3, 3.6f, 3.6f, 44); }
				// Trees that burned where they stood, seen through the gap
				if (bOpen || I == 12 || I == 2) Tree(P[S_Bark], { Rotate({ 0, Deg + 6, 0 }, { Radius + 620 + 160 * Hash(Deg), 0, -70 }), { 4, Deg * 7, 0 }, 1 }, 300, 3, Deg);
			}
			// The ring at the crown of the vault, half of it still up
			for (int I = 0; I < 9; ++I) { const float D = 360.f * (float(I) - 4) / 14 + 180; P[S_StoneLight].Box({ Rotate({ 0, D, 0 }, { 262, 0, 1250 }), { 0, D, 0 }, 1 }, { 44, 118, 56 }); P[S_Gold].Box({ Rotate({ 0, D, 0 }, { 238, 0, 1246 }), { 0, D, 0 }, 1 }, { 8, 112, 10 }); }

			// The passage you come in by: paved, walled and shut behind you
			const float Out = -Radius - 900, Here = -Radius - 118, Side0 = 214;
			for (float X = Out + 40; X < -Radius + 6; X += 88) for (int J = 0; J < 4; ++J) { const float H = Hash(X * .13f + float(J)), Y = (float(J) - 1.5f) * 107, Z = -.4f - H; P[H < .75f ? S_Stone : S_StoneLight].Face({ { X - 43, Y - 52.4f, Z }, { X + 43, Y - 52.4f, Z }, { X + 43, Y + 52.4f, Z }, { X - 43, Y + 52.4f, Z } }, { 0, 0, 1 }); }
			P[S_Dark].Box(Put((Out - Radius) * .5f, 0, -30), { -Radius - Out, Side0 * 2, 26 });
			for (float Side : { -1.f, 1.f })
			{
				P[S_Stone].Box(Put((Out + Here) * .5f, Side * (Side0 + 24), -40), { Here - Out, 48, 540 }); P[S_StoneLight].Box(Put((Out + Here) * .5f, Side * (Side0 - 4), 150), { Here - Out, 16, 12 }); P[S_StoneDark].Box(Put((Out + Here) * .5f, Side * (Side0 - 6), -4), { Here - Out, 20, 34 });
				P[S_Gold].Box(Put((Out + Here) * .5f, Side * (Side0 - 4), 162), { Here - Out, 13, 4 });
			}
			for (int I = 0; I < 4; ++I)
			{
				const float X = Here - 70 - float(I) * 200; Arch(P[S_StoneLight], Put(X, 0, 0), Side0 * 2 - 34, 400, 250, 34, 44, -1, 2);
				for (float Side : { -1.f, 1.f }) { P[S_StoneLight].Box(Put(X, Side * (Side0 - 4), 0), { 40, 30, 404 }); P[S_Gold].Box(Put(X, Side * (Side0 - 6), 386), { 48, 36, 8 }); if (I < 3) Candles(P, { X - 100, Side * (Side0 - 6), 166 }, X + Side, 5); }
			}
			if (bWayIn) { PiercedWall(P[S_Stone], P[S_StoneLight], Put(Out, 0, 0), Side0 + 45, 760, 150, -20, 300, 210, 60); Arch(P[S_Gold], Put(Out - 34, 0, 0), 330, 300, 230, 9, 10, -1, 2); }
			else {
			P[S_Stone].Box(Put(Out, 0, -40), { 60, Side0 * 2 + 90, 720 }); Arch(P[S_StoneLight], Put(Out + 40, 0, 0), 230, 260, 170, 26, 40, -1, 2);
			for (float Side : { -1.f, 1.f }) { P[S_Leather].Box(Put(Out + 34, Side * 57, -4), { 14, 112, 300 }); P[S_Leather].Box(Put(Out + 34, Side * 40, 296), { 14, 78, 96 }, .5f); for (float Z : { 50.f, 150.f, 250.f }) P[S_FoeIron].Box(Put(Out + 43, Side * 60, Z), { 5, 104, 10 }); P[S_StoneLight].Box(Put(Out + 40, Side * 128, -4), { 40, 28, 266 }); P[S_Gold].Gem({ Out + 48, Side * 14, 140 }, { 5, 5, 8 }, {}); }
			}
			// The ember: a ring of stones, ash and a buried sword
			for (int I = 0; I < 9; ++I) { const float D = float(I) * 40; P[I % 2 ? S_StoneDark : S_StoneLight].Box({ Ember + Rotate({ 0, D, 0 }, { 58, 0, -4 }), { 0, D, 0 }, 1 }, { 24, 34, 18.f + 10 * Hash(float(I)) }, .8f); }
			P[S_Shadow].Prism({ Ember + FV3{ 0, 0, -4 }, {}, 1 }, 9, 50, 50, 26, 26, 14);
			P[S_FoeIron].Prism({ Ember + FV3{ 0, 0, 4 }, { 8, 30, 0 }, 1 }, 4, 6, 1.6f, 7, 1.8f, 104, 45); P[S_Gold].Box({ Ember + FV3{ -13, -7, 106 }, { 8, 30, 0 }, 1 }, { 38, 7, 6 }); P[S_Dark].Prism({ Ember + FV3{ -14, -8, 112 }, { 8, 30, 0 }, 1 }, 5, 3, 3, 3, 3, 26);
			// Bell tower behind the arcade, facing the ember
			const FPlace Tower{ { Radius + 900, 0, -62 }, {}, 1 };
			for (float Side : { -1.f, 1.f }) { P[S_StoneDark].Box({ Tower.Apply({ 0, Side * 330, 0 }), {}, 1 }, { 230, 190, 1250 }, .84f); P[S_Gold].Box({ Tower.Apply({ 0, Side * 330, 1250 }), {}, 1 }, { 214, 178, 16 }); P[S_StoneDark].Prism({ Tower.Apply({ 0, Side * 330, 1266 }), {}, 1 }, 4, 130, 110, 0, 0, 520, 0); }
			Arch(P[S_Stone], Tower, 480, 820, 330, 90, 200, -1, 2); Arch(P[S_Gold], Tower, 464, 820, 322, 10, 216, -1, 2);
			P[S_Bark].Box({ Tower.Apply({ 0, 0, 900 }), {}, 1 }, { 50, 560, 40 });
			// Horizon: a drowned-looking city of spires with a few lit windows
			for (int I = 0; I < int(Look.SpireCount); ++I)
			{
				const float Q = float(I) * 7.3f, D = 360.f * (float(I) + .6f * Hash(Q)) / std::max(1.f, Look.SpireCount), Far = 4300 + 3600 * Hash(Q + 1), H = 1100 + 2300 * Hash(Q + 2), W = 210 + 260 * Hash(Q + 3);
				const FPlace C{ Rotate({ 0, D, 0 }, { Far, 0, -100 }), { 0, D, 0 }, 1 };
				P[S_Shadow].Box(C, { W * 1.5f, W * 2.1f, H * .2f }, .8f); P[S_Shadow].Prism({ C.Apply({ 0, W * 1.1f, 0 }), C.Turn, 1 }, 4, W * .4f, W * .4f, W * .3f, W * .3f, H * .45f, 0); P[S_Shadow].Prism({ C.Apply({ 0, W * 1.1f, H * .45f }), C.Turn, 1 }, 4, W * .34f, W * .34f, 0, 0, H * .3f, 0); P[S_StoneDark].Box(C, { W, W, H }, .8f); P[S_Shadow].Prism({ C.Apply({ 0, 0, H }), C.Turn, 1 }, 4, W * .64f, W * .64f, 0, 0, H * .55f);
				for (int K = 0; K < 4; ++K) if (Hash(Q + 9 + float(K)) > .35f)
				{
					const float Z = H * (.3f + .16f * float(K)), X = -W * .5f * (1 - .2f * Z / H) - 6, Y = (Hash(Q + float(K)) - .5f) * W * .4f, S = W * .06f;
					P[S_Window].Face({ C.Apply({ X, Y - S, Z }), C.Apply({ X, Y + S, Z }), C.Apply({ X, Y + S, Z + S * 4 }), C.Apply({ X, Y, Z + S * 6 }), C.Apply({ X, Y - S, Z + S * 4 }) }, Rotate(C.Turn, { -1, 0, 0 }));
				}
			}
			// The eclipse hangs where the light comes from, lifted clear of the spires
			const FTurn Sun = SunTurn(Look); FTurn Up = Sun; Up.Pitch = std::min(-15.f, Sun.Pitch);
			const FV3 Toward = Rotate(Up, { -1, 0, 0 }), Side = Unit(Cross({ 0, 0, 1 }, Toward)), Rise = Cross(Toward, Side), E = Toward * Look.EclipseDistance; const float R = Look.EclipseSize;
			const auto Rim = [&](float Rad, float Ang, float Push) { return E + (Side * std::cos(Ang) + Rise * std::sin(Ang)) * Rad + Toward * Push; };
			const int N = 48; std::vector<FV3> Disc;
			for (int I = 0; I < N; ++I)
			{
				const float A0 = Tau * float(I) / N, A1 = Tau * float(I + 1) / N; Disc.push_back(Rim(R * .5f, A0, -60));
				const float T0 = .5f + .035f * (1 + std::cos(A0 - 2.2f)), T1 = .5f + .035f * (1 + std::cos(A1 - 2.2f));
				P[S_Eclipse].Face({ Rim(R * .49f, A0, 0), Rim(R * T0, A0, 0), Rim(R * T1, A1, 0), Rim(R * .49f, A1, 0) }, Toward * -1.f);
				if (I % 6 == 0) P[S_Eclipse].Face({ Rim(R * .56f, A0 - .012f, 0), Rim(R * (I % 12 ? .66f : .78f), A0, 0), Rim(R * .56f, A0 + .012f, 0) }, Toward * -1.f);
			}
			P[S_EclipseDisc].Face(Disc, Toward * -1.f);
		}
		for (FNode& N : Extra) M.Nodes.push_back(N);
		FNode& Big = Node(M, ENode::BigBell, -1, { Radius + 900, 0, 835 });
		FPart& Br = Big.Parts[S_Bell];
		Br.Prism(Put(0, 0, -40), 10, 14, 14, 14, 14, 40); Br.Prism(Put(0, 0, -100), 12, 120, 120, 60, 60, 60); Br.Prism(Put(0, 0, -290), 12, 158, 158, 120, 120, 190); Br.Prism(Put(0, 0, -360), 12, 212, 212, 158, 158, 70);
		Big.Parts[S_Gold].Prism(Put(0, 0, -372), 12, 218, 218, 218, 218, 14); Big.Parts[S_Gold].Prism(Put(0, 0, -200), 12, 146, 146, 142, 142, 12); Big.Parts[S_Dark].Prism(Put(0, 0, -430), 8, 34, 34, 26, 26, 60);
		return A;
	}

	// ---------- Living light ----------
	void AddFlame(FPart& Outer, FPart& Core, FV3 At, float Size, float Time, float Seed)
	{
		for (int I = 0; I < 5; ++I)
		{
			const float K = float(I), Beat = .72f + .28f * std::sin(Time * (7 + K * 1.7f) + Seed * 5 + K * 2.4f), A = K * 1.256f + Time * .6f + Seed;
			const float Off = I ? Size * .24f : 0, H = Size * (I ? .95f : 1.6f) * Beat;
			const FPlace P{ At + FV3{ std::cos(A) * Off, std::sin(A) * Off, 0 }, { std::sin(Time * 4 + K + Seed) * 10, A * 57, 0 }, 1 };
			Outer.Prism(P, 4, Size * .26f, Size * .26f, 0, 0, H);
			if (!I) Core.Prism({ At + FV3{ 0, 0, -Size * .04f }, {}, 1 }, 4, Size * .33f, Size * .33f, 0, 0, Size * .7f * Beat, 45);
		}
	}
	void AddAura(FPart& Out, int Style, FV3 Feet, int Pieces, float Time)
	{
		for (int I = 0; I < Pieces; ++I)
		{
			const float Q = float(I) + float(Style) * 31, H = Hash(Q), H2 = Hash(Q + 50), H3 = Hash(Q + 90);
			if (Style == 0)
			{
				const float A = Tau * float(I) / float(Pieces) + Time * .35f, Z = 95 + 38 * std::sin(Time * .8f + H * Tau) + (H2 - .5f) * 60;
				Out.Gem(Feet + FV3{ std::cos(A) * 66, std::sin(A) * 66, Z }, { 1.3f, 1.3f, 6 + 5 * H3 }, { 0, A * 57, 0 });
			}
			else if (Style == 1)
			{
				const float A = Time * (4.2f + 2 * H) + H2 * Tau, Z = 15 + std::fmod(H3 * 170 + Time * 60, 170.f), R = 46 + 26 * H + Z * .08f;
				const auto At = [&](float Back, float W) { return Feet + FV3{ std::cos(A - Back) * R, std::sin(A - Back) * R, Z - Back * 14 + W }; };
				for (int K = 0; K < 3; ++K) Out.Ribbon(At(float(K) * .2f, 1.7f - float(K) * .5f), At(float(K) * .2f, -1.7f + float(K) * .5f), At(float(K + 1) * .2f, 1.2f - float(K) * .5f), At(float(K + 1) * .2f, -1.2f + float(K) * .5f));
			}
			else
			{
				const float Life = std::fmod(H + Time * (.45f + .5f * H2), 1.f), A = H3 * Tau + Time * .8f, R = 24 + 26 * H2 + Life * 14, S = 4.4f * (1 - Life);
				Out.Gem(Feet + FV3{ std::cos(A) * R, std::sin(A) * R, 8 + Life * 205 }, { S * .6f, S * .6f, S * 1.5f }, { 0, Time * 90, 0 });
			}
		}
	}
#include "EvoCast.inl"
#include "EvoFoes.inl"
}
