// The sixteen fighters who joined the first four. Included at the end of EvoScene.cpp, inside its namespace.
// Like the others they are ash pressed into a shape, so each one is built round the thing they cannot stop remembering.
// Front is X, right is Y, up is Z. Legs turn at 72 cm, knees at 36, weapon hands lie along X.

	// ---------- Pieces they share ----------
	using FBands = std::vector<FBand>;
	static FPlace Along(float X, float Y = 0, float Z = 0) { return Put(X, Y, Z, -90); }	// rises along the arm
	static FNode& Under(FModel& M) { return M.Nodes[0]; }
	static FModel Body(float Blade, float Grain, float Tall = 1) { FModel M; M.BladeLength = Blade; M.Grain = Grain; M.Tall = Tall; M.bKnees = true; Node(M, ENode::Fixed, -1, {}, 1); return M; }
	static void Legs(FModel& M, int Thigh, int Shin, int Foot, float Thick = 1, float Gap = 9, float Toe = 1, bool bBare = false)
	{
		for (int I = 0; I < 2; ++I)
		{
			const float Side = I ? 1.f : -1.f, T = Thick;
			{ FPart* Q = Node(M, ENode::Leg, 0, { 0, Side * Gap, HipHeight }, I).Parts; Shell(Q[Thigh], Put(0, 0, -KneeDrop - 3), 10, { { 0, 5.2f * T, 5 * T, 0 }, { 5, 6.8f * T, 6.6f * T, .8f }, { 20, 8.4f * T, 8.2f * T, .6f }, { 36, 9.2f * T, 9 * T, 0 }, { 42, 6 * T, 6 * T, 0 } }); }
			const int Up = int(M.Nodes.size()) - 1; FPart* Q = Node(M, ENode::Shin, Up, { 0, 0, -KneeDrop }, I).Parts;
			Shell(Q[Shin], Put(0, 0, -34), 10, { { 0, 4.2f * T, 4 * T, 0 }, { 12, 5.4f * T, 5.2f * T, -.8f }, { 24, 6.6f * T, 6.2f * T, -1 }, { 33, 5.8f * T, 5.6f * T, 0 }, { 37, 4 * T, 4 * T, 0 } });
			if (bBare) { Q[Foot].Box(Put(4 * Toe, 0, -37, 0, Side * 7), { 20 * Toe, 8 * T, 6 }, .6f); for (int K = 0; K < 4; ++K) Q[Foot].Box(Put(14.6f * Toe - std::fabs(float(K) - 1) * .8f, (float(K) - 1.5f) * 2.1f * T, -37, 0, Side * 7), { 4, 1.7f * T, 2.6f }, .8f); }
			else { Q[Foot].Box(Put(4.6f * Toe, 0, -36.4f, 0, Side * 7), { 24 * Toe, 9.4f * T, 8.4f }, .66f); Q[S_Dark].Box(Put(4.6f * Toe, 0, -37.4f, 0, Side * 7), { 25.4f * Toe, 10.2f * T, 1.8f }); }
		}
	}
	static FNode& LegOf(FModel& M, ENode Kind, int I) { for (FNode& N : M.Nodes) if (N.Kind == Kind && N.Index == I) return N; return M.Nodes[0]; }
	static void Fist(FPart& Q, const FPlace& P, float Size) { Q.Box(P, { 7 * Size, 7.4f * Size, 8.6f * Size }, .9f); }
	// The weapon arm: a sleeve in two pieces behind a hand. Returns the hand, whose X runs down the weapon
	static int WeaponArm(FModel& M, FV3 At, float Long, int Upper, int Lower, int Hand, float Thick = 1)
	{
		const float Half = Long * .5f, T = Thick;
		FNode& A = Node(M, ENode::Sleeve, 0, At, 0); A.Long = Long; Shell(A.Parts[Upper], Along(-2), 9, { { 0, 6.8f * T, 6.8f * T, 0 }, { Half * .4f, 7.2f * T, 7 * T, 0 }, { Half + 1, 5.6f * T, 5.4f * T, 0 }, { Half + 4, 3 * T, 3 * T, 0 } });
		FNode& B = Node(M, ENode::Sleeve, 0, At, 1); B.Long = Long; Shell(B.Parts[Lower], Along(-3), 9, { { 0, 3.4f * T, 3.4f * T, 0 }, { 3, 5.6f * T, 5.6f * T, 0 }, { Half * .6f, 6.2f * T, 6 * T, 0 }, { Half, 5 * T, 5 * T, 0 } });
		FNode& H = Node(M, ENode::Arm, 0, At); Fist(H.Parts[Hand], Along(Long - 4), T); for (int I = 0; I < 4; ++I) H.Parts[Hand].Box(Put(Long - 1.6f + float(I) * 2.1f * T, 0, -3.8f * T), { 1.9f * T, 7.4f * T, 4 * T }, .9f);
		return int(M.Nodes.size()) - 1;
	}
	// Any other arm. Returns the forearm: its hand is at -Low
	static int FreeArm(FModel& M, FV3 At, int Index, float Up, float Low, int Upper, int Lower, int Hand, float Thick = 1)
	{
		const float T = Thick;
		{ FPart* Q = Node(M, ENode::Off, 0, At, Index).Parts; Shell(Q[Upper], Put(0, 0, -Up - 2), 9, { { 0, 4.6f * T, 4.6f * T, 0 }, { 5, 5.8f * T, 5.8f * T, 0 }, { Up * .65f, 7 * T, 6.8f * T, 0 }, { Up, 6.6f * T, 6.6f * T, 0 }, { Up + 6, 3.4f * T, 3.4f * T, 0 } }); }
		const int U = int(M.Nodes.size()) - 1; FPart* Q = Node(M, ENode::Elbow, U, { 0, 0, -Up }, Index).Parts;
		Shell(Q[Lower], Put(0, 0, -Low + 3), 9, { { 0, 4.4f * T, 4.2f * T, 0 }, { Low * .55f, 6 * T, 5.8f * T, 0 }, { Low - 3, 5 * T, 5 * T, 0 }, { Low, 3 * T, 3 * T, 0 } });
		Q[Hand].Box(Put(.6f, 0, -Low - 6 * T), { 6 * T, 7.4f * T, 9 * T }, 1.05f); Q[Hand].Box(Put(4 * T, 0, -Low - 3 * T, 20), { 2.4f * T, 2.6f * T, 6 * T }, .8f);
		for (int I = 0; I < 4; ++I) Q[Hand].Box(Put(1.4f, (float(I) - 1.5f) * 1.9f * T, -Low - 10.4f * T, 14), { 2.4f * T, 1.7f * T, 5.4f * T }, 1.1f);
		return U + 1;
	}
	// Strips of cloth hung round the body from one angle to another. 180 is straight behind
	static void Hang(FModel& M, int A, int B, float Z, float Rx, float Ry, int Count, float From, float To, float Wide, float Long, int Seed, float Lift = -8)
	{
		for (int I = 0; I < Count; ++I)
		{
			const float D = From + (To - From) * float(I) / float(std::max(1, Count - 1)); const FV3 O = Rotate({ 0, D, 0 }, { 1, 0, 0 });
			Rag(Node(M, ENode::Strip, 0, { O.X * Rx - 1, O.Y * Ry, Z }, Seed + I, { Lift, D + 180, 0 }).Parts[I % 2 ? B : A], Wide, Long * (.86f + .2f * Hash(float(Seed + I) + 7)), float(Seed + I) + 60);
		}
	}
	static void Eyes(FPart& White, FPart& Dot, float X, float Y, float Z, float Size) { for (float Side : { -1.f, 1.f }) { White.Gem({ X, Side * Y, Z }, { Size, Size * 1.4f, Size * .8f }, {}); Dot.Gem({ X + Size * .7f, Side * Y, Z }, { Size * .5f, Size * .5f, Size * .6f }, {}); } }
	static void Skull(FPart& Q, float Size = 1, float Jaw = 1) { Shell(Q, Put(0, 0, -1), 12, { { 0, 5.8f * Size * Jaw, 5 * Size * Jaw, 3 }, { 4, 9.2f * Size, 8 * Size * Jaw, 1.6f }, { 11 * Size, 11 * Size, 9.8f * Size, .4f }, { 19 * Size, 11.4f * Size, 10.2f * Size, 0 }, { 24 * Size, 8.4f * Size, 8 * Size, 0 }, { 26 * Size, 3, 3, 0 } }); }
	static void Nose(FPart& Q, float X, float Z, float Size) { Q.Prism(Put(X, 0, Z, -10), 4, 2.6f * Size, 1.8f * Size, 1, 1, 6.4f * Size, 45); }
	static void Rope(FPart& Q, const std::vector<FV3>& P, float R) { for (size_t I = 1; I < P.size(); ++I) { const FV3 D = P[I] - P[I - 1]; const float L = std::sqrt(Dot(D, D)); Q.Prism({ P[I - 1], { std::asin(std::min(1.f, std::max(-1.f, -D.X / L))) * 0, 0, 0 }, 1 }, 3, 0, 0, 0, 0, .01f); const FV3 Z = Unit(D), X = Unit(Cross(std::fabs(Z.Z) < .9f ? FV3{ 0, 0, 1 } : FV3{ 1, 0, 0 }, Z)), Y = Cross(Z, X); for (int K = 0; K < 6; ++K) { const float A0 = Tau * float(K) / 6, A1 = Tau * float(K + 1) / 6; const FV3 U = X * std::cos(A0) + Y * std::sin(A0), V = X * std::cos(A1) + Y * std::sin(A1); Q.Face({ P[I - 1] + U * R, P[I - 1] + V * R, P[I] + V * R, P[I] + U * R }, U + V); } } }
	static void Chain(FPart& Q, const std::vector<FV3>& P, float Size)
	{
		for (size_t I = 1; I < P.size(); ++I)
		{
			const FV3 D = P[I] - P[I - 1]; const float L = std::sqrt(Dot(D, D)); const int N = std::max(1, int(L / (Size * 3)));
			for (int K = 0; K < N; ++K) ChainLink(Q, P[I - 1] + D * ((float(K) + .5f) / float(N)), { std::asin(D.Z / L) * 57.29578f, std::atan2(D.Y, D.X) * 57.29578f, (K + int(I)) % 2 ? 90.f : 0.f }, Size * 2, Size, Size * .42f);
		}
	}

	// Squalaef Warrior: a shark who learned to stand. The spear is longer than the tide was high
	static FModel BuildSqualaef()
	{
		FModel M = Body(196, 3100, 1.05f);
		{
			FPart* B = Under(M).Parts;
			Shell(B[S_Tide], Put(0, 0, 70), 14, { { 0, 13, 15, 0 }, { 14, 13, 14.5f, 0 }, { 34, 17, 22, 0 }, { 48, 15, 21, -1 }, { 58, 9, 11, -1 } });
			Shell(B[S_TideScale], Put(1.4f, 0, 74), 10, { { 0, 12.4f, 12, 0 }, { 14, 12.6f, 12, 0 }, { 32, 16.6f, 15, 0 }, { 44, 14.2f, 11, 0 } }, -70, 70);	// pale belly
			for (float Side : { -1.f, 1.f })
			{
				for (int I = 0; I < 4; ++I) B[S_TideDark].Sheet({ { 9.4f - float(I) * 3, Side * (13.6f + float(I) * 1.3f), 126 - float(I) * .6f }, { 11 - float(I) * 3, Side * (14 + float(I) * 1.3f), 126 - float(I) * .6f }, { 9.6f - float(I) * 3, Side * (20 + float(I) * .5f), 113 }, { 8 - float(I) * 3, Side * (20 + float(I) * .5f), 113 } });	// gills
				B[S_TideDark].Prism(Put(-4, Side * 23, 120, 34, 0, Side * -46), 4, 9, 2, .4f, .4f, 30);																				// shoulder fins
				Shell(B[S_TideScale], Put(0, Side * 21, 116, 0, 0, Side * -24), 10, { { -5, 10.6f, 10.6f, 0 }, { 2, 9.6f, 9.6f, 0 }, { 7, 4, 4, 0 } });
			}
			B[S_TideDark].Prism(Put(-13, 0, 96, 30), 4, 12, 2, .6f, .4f, 40);																										// the back fin
			for (int K = 0; K < 2; ++K) for (int I = 0; I < 12; ++I) { const float A = Tau * (float(I) + .5f * float(K)) / 12; B[K ? S_TideDark : S_TideScale].Gem({ std::cos(A) * (15.5f + float(K)), std::sin(A) * (17 + float(K)), 72 - float(K) * 7 }, { 2.4f, 4.6f, 7 }, { 0, A * 57.3f, 0 }); }
			Rope(B[S_Bark], { { 15, -14, 116 }, { 18, -4, 104 }, { 15.5f, 9, 86 }, { 10, 15, 78 } }, 1.5f); for (int I = 0; I < 4; ++I) { const float K = float(I) / 3; B[S_Bone].Prism(Put(17.6f, -9 + 15 * K, 111 - 19 * K, 180), 4, 2.2f, .9f, .1f, .1f, 6, 45); }	// teeth that chose him
		}
		{
			// A blunt head that is mostly jaw, with the eyes far apart
			FPart* Q = Node(M, ENode::Head, 0, { 1, 0, 136 }).Parts;
			Shell(Q[S_Tide], Put(-8, 0, 12, -82), 12, { { -4, 6, 7, 0 }, { 2, 11, 11, 0 }, { 12, 12, 12, 0 }, { 23, 9.4f, 10.4f, 1 }, { 32, 5, 6, 2.4f }, { 36, 1, 2, 3 } });
			Shell(Q[S_TideScale], Put(-4, 0, 5, -84), 10, { { 0, 7, 9, 0 }, { 10, 6.6f, 9.4f, 0 }, { 20, 4, 6, 0 }, { 24, 1, 2, 0 } });
			for (float Side : { -1.f, 1.f }) { Q[S_Dark].Gem({ 9, Side * 10, 14 }, { 2, 1.5f, 2 }, {}); Q[S_Shard].Gem({ 10, Side * 10.8f, 14.8f }, { .8f, .7f, .8f }, {}); for (int I = 0; I < 5; ++I) Q[S_Bone].Prism(Put(20 - float(I) * 3.4f, Side * (2 + float(I) * 1.5f), 8.6f, 180), 3, 1.1f, .8f, .1f, .1f, 3.6f); }
			Q[S_TideDark].Prism(Put(-6, 0, 18, 42), 4, 8, 1.6f, .5f, .3f, 24);
			for (int I = 0; I < 4; ++I) Q[S_Gold].Ring({ -6 + float(I) * .1f, 0, 22 }, 2, 2.4f, 0, Tau, 6);
		}
		// The tail steers
		int Last = 0; for (int I = 0; I < 5; ++I) { const float R = 9.5f - float(I) * 1.6f; Shell(Node(M, ENode::Tail, Last, I ? FV3{ 0, 0, -14 } : FV3{ -12, 0, 78 }, I, { I ? -13.f : -38.f, 0, 0 }).Parts[I % 2 ? S_TideDark : S_Tide], Put(0, 0, -15), 9, { { 0, R * .8f, R * .7f, 0 }, { 15, R, R * .88f, 0 }, { 18, R * .5f, R * .5f, 0 } }); Last = int(M.Nodes.size()) - 1; }
		M.Nodes[size_t(Last)].Parts[S_TideDark].Sheet({ { 3, 0, -8 }, { 12, 0, -32 }, { 0, 0, -20 }, { -22, 0, -38 }, { -4, 0, -6 } });
		Legs(M, S_Tide, S_TideDark, S_TideDark, 1.04f, 9, 1.25f, true); for (int I = 0; I < 2; ++I) LegOf(M, ENode::Shin, I).Parts[S_TideScale].Prism(Put(-6, 0, -26, 140), 4, 5, 1, .3f, .3f, 13);
		Hang(M, S_TideDark, S_Trouser, 78, 14, 16, 8, 60, 300, 9, 38, 300);
		const int F = FreeArm(M, { 1, -25, 118 }, 0, 29, 27, S_Tide, S_TideDark, S_TideScale); M.Nodes[size_t(F)].Parts[S_TideDark].Prism(Put(-4, 0, -14, 146), 4, 6, 1, .3f, .3f, 15);
		FPart* Q = M.Nodes[size_t(WeaponArm(M, { 4, 26, 118 }, 40, S_Tide, S_TideDark, S_TideScale))].Parts;
		// The spear: driftwood, whipped with kelp, and a head ground from something's tooth
		Q[S_Bark].Prism(Along(-56), 7, 1.7f, 1.7f, 2.1f, 2.1f, 206); Q[S_Bell].Gem({ -58, 0, 0 }, { 5, 2.6f, 2.6f }, {}); for (float X : { 20.f, 60.f, 128.f }) Shell(Q[S_TideDark], Along(X), 7, { { 0, 2.6f, 2.6f, 0 }, { 7, 2.8f, 2.8f, 0 } });
		Q[S_Shard].Prism(Along(146), 4, 7.6f, 1.6f, 5.4f, 1.3f, 20); Q[S_Shard].Prism(Along(166), 4, 5.4f, 1.3f, 0, 0, 32); for (float Side : { -1.f, 1.f }) Q[S_Bone].Prism(Put(148, 0, Side * 4, Side > 0 ? 28.f : 152.f), 4, 2.4f, 1, .2f, .2f, 17);
		for (int I = 0; I < 2; ++I) Q[S_Banner].Sheet({ { 138, 1, -2 }, { 143, 1, -2 }, { 138 - float(I) * 7, 3, -26 }, { 133 - float(I) * 7, 2, -24 } });
		return M;
	}

	// Space Cowboy Ranger: half a pressure suit, one poncho, and the last good hat for eleven hundred years
	static FModel BuildRanger()
	{
		FModel M = Body(150, 3300);
		{
			FPart* B = Under(M).Parts;
			Shell(B[S_Suit], Put(0, 0, 72), 14, { { 0, 12.4f, 14.5f, 0 }, { 12, 12, 13.6f, 0 }, { 32, 15, 18, 0 }, { 46, 13, 17, 0 }, { 54, 8.6f, 9.4f, 0 } });
			// The poncho: two layers, and an edge in the colors of a flag nobody flies
			Shell(B[S_Poncho], Put(-1, 0, 82), 18, { { 0, 25, 31, 0 }, { 6, 24.4f, 30.6f, 0 }, { 24, 21, 27, 0 }, { 38, 16, 22, 0 }, { 47, 9, 10.6f, 0 } }); Shell(B[S_PonchoDark], Put(-1, 0, 88), 18, { { 0, 24.9f, 31, 0 }, { 5, 24, 30, 0 } }); Shell(B[S_Gold], Put(-1, 0, 97), 18, { { 0, 23.6f, 29.4f, 0 }, { 1.6f, 23.2f, 29, 0 } });
			for (int I = 0; I < 9; ++I) { const float A = ToRad(-60 + float(I) * 15); B[S_PonchoDark].Prism(Put(-1 + std::cos(A) * 25, std::sin(A) * 31, 82, 180), 4, 1.7f, .8f, .4f, .3f, 7, 0); }
			Shell(B[S_Banner], Put(0, 0, 124), 12, { { 0, 12.6f, 13, 1 }, { 6, 11, 11.4f, .6f }, { 11, 8.6f, 8.8f, 0 } }); B[S_Banner].Sheet({ { 12, -7, 126 }, { 13, 7, 126 }, { 17, 0, 111 } });	// neckerchief
			// Air tanks, a dead radio, and its aerial
			for (float Side : { -1.f, 1.f }) { Shell(B[S_Steel], Put(-24, Side * 7, 92), 10, { { 0, 3, 3, 0 }, { 3, 6, 6, 0 }, { 26, 6, 6, 0 }, { 30, 3, 3, 0 } }); B[S_Neon].Prism(Put(-24, Side * 7, 122), 6, 2, 2, 2, 2, 3); }
			B[S_Mail].Prism(Put(-24, 11, 118, 6), 4, .6f, .6f, .3f, .3f, 40); B[S_Neon].Gem({ -28, 11, 158 }, { 1.4f, 1.4f, 1.4f }, {});
			Shell(B[S_Leather], Put(0, 0, 72), 14, { { 0, 14, 16.4f, 0 }, { 5, 14, 16.4f, 0 } }); B[S_Gold].Box(Put(14, 0, 71), { 2, 8, 6.4f }); B[S_LeatherDark].Box(Put(1, 18, 54, 0, 0, -8), { 8, 5, 20 }, 1.1f); B[S_Mail].Prism(Put(0, 19, 72, 30), 6, 2.2f, 2, 1.8f, 1.6f, 8);
		}
		{
			FPart* Q = Node(M, ENode::Head, 0, { 1, 0, 138 }).Parts; Skull(Q[S_Skin]); Nose(Q[S_Skin], 10.4f, 8.6f, 1);
			// The brim keeps the light off. Under it, a visor that still works
			Shell(Q[S_Neon], Put(1.2f, 0, 11), 10, { { 0, 11.2f, 10, 0 }, { 5, 11.6f, 10.4f, 0 } }, -58, 58); for (float Z : { 10.2f, 16.f }) Shell(Q[S_Dark], Put(.8f, 0, Z), 12, { { 0, 12, 10.8f, 0 }, { 1.3f, 12, 10.8f, 0 } });
			Shell(Q[S_Hair], Put(.6f, 0, -2), 10, { { 0, 7, 6.4f, 3 }, { 5, 10, 8.8f, 1.2f }, { 9, 10.8f, 9.6f, 0 } }, -100, 100); Shell(Q[S_Hair], Put(-2, 0, 2), 9, { { 0, 9, 9.6f, 0 }, { 15, 10.6f, 10.8f, 0 } }, 90, 270);
			const FPlace H = Put(-1, 0, 18, 5); Shell(Q[S_PonchoDark], H, 18, { { 0, 13, 12.4f, 0 }, { 8, 12.4f, 11.2f, 0 }, { 15, 11, 8.6f, 0 }, { 17, 8, 4.6f, 0 }, { 15.4f, 4, 1.6f, 0 } }); Shell(Q[S_Banner], H, 18, { { .6f, 13.4f, 12.8f, 0 }, { 4, 13.2f, 12.4f, 0 } });
			for (int I = 0; I < 18; ++I) { const float A0 = Tau * float(I) / 18, A1 = Tau * float(I + 1) / 18; const auto P = [&](float A, float K) { return H.Apply({ std::cos(A) * (12.6f + K * 14), std::sin(A) * (12 + K * 11), .6f + K * K * 9 * std::fabs(std::sin(A)) - K * 2.4f * std::fabs(std::cos(A)) }); }; Q[S_PonchoDark].Sheet({ P(A0, 0), P(A1, 0), P(A1, 1), P(A0, 1) }); }
			Q[S_Gold].Gem(H.Apply({ 13.6f, 0, 2.4f }), { 1.2f, 2.4f, 2.4f }, {});
		}
		Legs(M, S_Suit, S_LeatherDark, S_LeatherDark, 1, 9.6f); for (int I = 0; I < 2; ++I) { FPart* Q = LegOf(M, ENode::Shin, I).Parts; Shell(Q[S_Leather], Put(0, 0, -8), 9, { { 0, 7, 6.8f, 0 }, { 8, 7.6f, 7.2f, 0 }, { 12, 8, 7.6f, 1 } }); Q[S_Gold].Gem({ -9, 0, -32 }, { 3, .8f, 3 }, {}); FPart* T = LegOf(M, ENode::Leg, I).Parts; Shell(T[S_Leather], Put(0, 0, -34), 8, { { 0, 8.6f, 8.6f, 0 }, { 32, 10.6f, 10.4f, 0 } }, I ? 20.f : 170.f, I ? 190.f : 340.f); }	// chaps
		Hang(M, S_PonchoDark, S_Poncho, 90, 23, 27, 7, 120, 240, 13, 46, 320, -10);
		FreeArm(M, { 1, -21, 118 }, 0, 28, 26, S_Suit, S_Suit, S_Leather);
		FPart* Q = M.Nodes[size_t(WeaponArm(M, { 4, 22, 118 }, 38, S_Suit, S_Suit, S_Leather))].Parts;
		// The star saber: a pistol grip, an emitter and a blade of one good sun
		Shell(Q[S_Steel], Along(27), 8, { { 0, 2, 2, 0 }, { 14, 2.2f, 2.2f, 0 }, { 18, 3.8f, 3.8f, 0 }, { 24, 3.2f, 3.2f, 0 } }); Q[S_Neon].Prism(Along(46), 8, 4, 4, 4, 4, 1.4f); for (float Side : { -1.f, 1.f }) Q[S_Gold].Prism(Put(47, 0, Side * 3, Side > 0 ? 20.f : 160.f), 4, 1.6f, 1, .3f, .3f, 10, 45);
		Shell(Q[S_Shard], Along(51), 8, { { 0, 2.4f, 1.8f, 0 }, { 84, 2.4f, 1.6f, 0 }, { 99, .2f, .2f, 0 } });
		return M;
	}

	// The Deprived: what is left when everything else has been taken, carefully and in order
	static FModel BuildDeprived()
	{
		FModel M = Body(128, 3500);
		{
			FPart* B = Under(M).Parts;
			Shell(B[S_Pallid], Put(0, 0, 70), 14, { { 0, 10.8f, 13.4f, 0 }, { 10, 8.8f, 11, 0 }, { 20, 10, 12.4f, 0 }, { 34, 13.4f, 17.4f, 0 }, { 46, 11.6f, 17, -1 }, { 55, 6.4f, 7.4f, -1 } });
			for (int I = 0; I < 5; ++I) for (float Side : { -1.f, 1.f }) { const float Z = 90 + float(I) * 4.8f; Rope(B[S_Pallid], { { 12.6f, Side * 2, Z + 1 }, { 11.4f, Side * 9, Z - 1 }, { 4, Side * 15.4f, Z + 1 } }, 1.1f); }	// ribs
			for (float Side : { -1.f, 1.f }) Rope(B[S_Pallid], { { 9, Side * 2, 121 }, { 7, Side * 9, 122.4f }, { 0, Side * 17, 121 } }, 1.4f); for (int I = 0; I < 7; ++I) B[S_Pallid].Gem({ -10.6f - .35f * float(I), 0, 80 + float(I) * 6 }, { 2, 2, 2.4f }, {});
			// The brand where a name should be, and one wrap of cloth across the chest
			for (int I = 0; I < 4; ++I) B[S_Banner].Box(Put(14.6f, -8 + float(I) * 2.6f, 110, 6), { .8f, .9f, 6 }); B[S_Banner].Box(Put(14.8f, -4, 112.4f, 6), { .8f, 11, .9f });
			Shell(B[S_RagsDark], Put(0, 0, 66), 12, { { 0, 13, 15.6f, 0 }, { 7, 12.4f, 15, 0 }, { 13, 10, 12.4f, 0 } }); Rope(B[S_Wax], { { 11.6f, -7, 78 }, { 14, 0, 76 }, { 11.6f, 8, 78 } }, 1.3f); B[S_Rags].Sheet({ { 13.6f, -7, 74 }, { 13.6f, 7, 74 }, { 16, 5, 44 }, { 15, 0, 48 }, { 16, -6, 40 } });
			Shell(B[S_Rags], Put(0, 0, 118, 0, 0, 12), 12, { { -3, 13.6f, 19, 0 }, { 4, 11, 16, 0 }, { 9, 8, 9, 0 } });
		}
		{
			// Bandaged, with one eye out. It has not decided what expression to have
			FPart* Q = Node(M, ENode::Head, 0, { 1, 0, 137 }).Parts; Skull(Q[S_Pallid], .98f, .9f); Nose(Q[S_Pallid], 9.8f, 8, .8f);
			for (int I = 0; I < 5; ++I) Shell(Q[S_Wax], Put(0, 0, 11.6f + float(I) * 2.9f, 0, 0, I % 2 ? 9.f : -11.f), 12, { { 0, 11.9f - float(I) * .28f, 10.7f - float(I) * .2f, 0 }, { 3.4f, 11.7f - float(I) * .5f, 10.5f - float(I) * .4f, 0 } });
			Q[S_Dark].Gem({ 10.8f, -4, 10.4f }, { 1.6f, 2.4f, 1.7f }, {}); Q[S_Shard].Gem({ 11.9f, -4, 10.4f }, { .8f, .9f, .9f }, {}); Q[S_Dark].Box(Put(10.2f, 0, 2.8f), { 1.4f, 5, .9f });
			for (int I = 0; I < 9; ++I) { const float A = ToRad(100 + float(I) * 20); Q[S_Bark].Prism(Put(std::cos(A) * 7, std::sin(A) * 7, 22, 150 + 20 * Hash(float(I)), A * 57.3f + 180), 4, 1.8f, 1.4f, .2f, .2f, 14 + 9 * Hash(float(I) + 2)); }
		}
		for (int I = 0; I < 2; ++I) Rag(Node(M, ENode::Strip, 1, { -10, I ? 4.f : -3.f, 14 }, I + 340, { -14, I ? 14.f : -14.f, 0 }).Parts[S_Wax], 3.6f, 34, float(I) + 341);
		Legs(M, S_Pallid, S_Pallid, S_Pallid, .84f, 8, .95f, true); for (int I = 0; I < 2; ++I) { FPart* Q = LegOf(M, ENode::Shin, I).Parts; for (int K = 0; K < 4; ++K) Shell(Q[S_Wax], Put(0, 0, -30 + float(K) * 4.4f, 0, 0, K % 2 ? 8.f : -8.f), 8, { { 0, 4.8f + float(K) * .3f, 4.6f + float(K) * .3f, 0 }, { 3.8f, 5 + float(K) * .3f, 4.8f + float(K) * .3f, -.4f } }); }
		Hang(M, S_Rags, S_RagsDark, 74, 12, 14, 7, 70, 290, 10, 34, 350); Hang(M, S_RagsDark, S_Rags, 124, 11, 15, 4, 140, 220, 11, 48, 360, -6);
		// A broken shackle: they let him keep that
		{ const int F = FreeArm(M, { 0, -20, 118 }, 0, 28, 26, S_Pallid, S_Pallid, S_Pallid, .78f); FPart& Q = M.Nodes[size_t(F)].Parts[S_Steel]; Shell(Q, Put(0, 0, -24), 8, { { 0, 5, 5, 0 }, { 5, 5, 5, 0 } }); Chain(Q, { { 0, 4, -24 }, { 1, 6, -42 } }, 1.7f); }
		FPart* Q = M.Nodes[size_t(WeaponArm(M, { 3, 20, 118 }, 38, S_Pallid, S_Pallid, S_Pallid, .8f))].Parts;
		// A great blade, snapped. No guard, no pommel, a rag for a grip
		Shell(Q[S_Rags], Along(24), 7, { { 0, 2.2f, 2, 0 }, { 24, 2.4f, 2.2f, 0 } }); Q[S_Steel].Prism(Along(46), 4, 6.4f, 1.5f, 6.8f, 1.4f, 58); Q[S_Shard].Face({ { 104, 1.4f, 6.8f }, { 128, 0, 6 }, { 113, 1, -1 }, { 104, 1.4f, -6.8f } }, { 0, 1, 0 }); Q[S_Shard].Face({ { 104, -1.4f, 6.8f }, { 128, 0, 6 }, { 113, -1, -1 }, { 104, -1.4f, -6.8f } }, { 0, -1, 0 });
		Q[S_Shard].Prism(Put(48, 0, -6.4f, -90), 4, 1.4f, .5f, 1.4f, .4f, 56); Q[S_Rags].Sheet({ { 27, 1, -2 }, { 31, 1, -2 }, { 25, 3, -20 }, { 20, 2, -17 } });
		return M;
	}

	// Bell Keeper: raised beside the bronze, so he is dressed like it
	static FModel BuildKeeper()
	{
		FModel M = Body(140, 3700, 1.02f);
		{
			FPart* B = Under(M).Parts;
			Shell(B[S_Keep], Put(0, 0, 68), 14, { { 0, 17, 20, 0 }, { 14, 18, 20.6f, 0 }, { 34, 19, 25, 0 }, { 48, 15.6f, 23, 0 }, { 58, 9, 10, 0 } });
			Shell(B[S_Bronze], Put(1, 0, 78), 12, { { 0, 21, 22, 0 }, { 3, 20, 21, 0 }, { 26, 20, 22, 0 }, { 40, 15, 17, 0 } }, -62, 62); for (float Z : { 79.f, 100.f }) Shell(B[S_Bell], Put(1, 0, Z), 12, { { 0, 21.6f, 23, 0 }, { 2.4f, 21.4f, 22.8f, 0 } }, -62, 62);	// breastplate cast from a cracked bell
			B[S_Dark].Sheet({ { 22, -3, 116 }, { 22.6f, -1, 108 }, { 22.8f, -5, 100 }, { 22.4f, -1, 92 }, { 22.9f, -6, 101 }, { 22.7f, -2.4f, 108 } });
			Shell(B[S_KeepDark], Put(0, 0, 38), 14, { { 0, 24, 25, 0 }, { 20, 21, 23, 0 }, { 36, 18, 20.6f, 0 } }, -50, 50); Shell(B[S_Leather], Put(0, 0, 70), 14, { { 0, 18.6f, 21.6f, 0 }, { 6, 18.8f, 21.8f, 0 } });
			// Small bells on the belt, one for each hour he has missed
			for (int I = 0; I < 6; ++I) { const float A = ToRad(-75 + float(I) * 30); const FPlace P = Put(std::cos(A) * 20, std::sin(A) * 23, 60); Shell(B[S_Bell], P, 8, { { 0, 3.8f, 3.8f, 0 }, { 2, 2.8f, 2.8f, 0 }, { 6, 2, 2, 0 }, { 8, .6f, .6f, 0 } }); B[S_Dark].Gem(P.At, { 1, 1, 1.4f }, {}); }
			for (float Side : { -1.f, 1.f }) Pauldron(B[S_Bronze], B[S_Bell], { 0, Side * 25, 121 }, Side, 14, 3, 20);
		}
		{
			FPart* Q = Node(M, ENode::Head, 0, { 1, 0, 136 }).Parts; Skull(Q[S_Skin], 1, 1.1f); Nose(Q[S_Skin], 10.6f, 8, 1.2f);
			// A bell for a helm, sitting low, with wool stuffed in at the ears. The clapper is tied back
			Shell(Q[S_Bronze], Put(0, 0, 13), 14, { { 0, 16.4f, 15.6f, 0 }, { 2.6f, 14.4f, 13.6f, 0 }, { 9, 12.8f, 12, 0 }, { 17, 10, 9.4f, 0 }, { 21, 5, 5, 0 } }); Shell(Q[S_Bell], Put(0, 0, 12.6f), 14, { { 0, 16.8f, 16, 0 }, { 1.7f, 16.4f, 15.6f, 0 } }); ChainLink(Q[S_Bell], { 0, 0, 36 }, { 90, 0, 0 }, 4, 3, 1);
			for (float Side : { -1.f, 1.f }) { Q[S_Wax].Gem({ 0, Side * 11, 8 }, { 4, 3, 4.6f }, {}); Q[S_Dark].Gem({ 10.6f, Side * 4.2f, 11 }, { 1.2f, 1.8f, 1 }, {}); }
			Shell(Q[S_Bark], Put(1.4f, 0, -9), 10, { { 0, 5, 5, 5 }, { 7, 9.6f, 9, 1.6f }, { 14, 10.4f, 10, 0 } }, -84, 84); Q[S_Bell].Prism(Put(9, 0, -8, 172), 5, 2.2f, 2.2f, 2.2f, 2.2f, 2.6f);
		}
		Legs(M, S_KeepDark, S_Leather, S_LeatherDark, 1.16f, 10.4f); for (int I = 0; I < 2; ++I) Shell(LegOf(M, ENode::Shin, I).Parts[S_Bronze], Put(1, 0, -30), 8, { { 0, 6.4f, 6, 0 }, { 26, 8.6f, 8, 0 }, { 33, 7, 7, 1 } }, -70, 70);
		Hang(M, S_Keep, S_KeepDark, 76, 18, 21, 9, 70, 290, 13, 50, 370); Hang(M, S_KeepDark, S_Keep, 126, 14, 20, 5, 140, 220, 13, 62, 380);
		{ const int F = FreeArm(M, { 1, -28, 118 }, 0, 29, 27, S_Keep, S_Leather, S_LeatherDark, 1.16f); Shell(M.Nodes[size_t(F)].Parts[S_Bronze], Put(0, 0, -24), 8, { { 0, 6.4f, 6.4f, 0 }, { 14, 8.4f, 8, 0 } }); }
		FPart* Q = M.Nodes[size_t(WeaponArm(M, { 4, 29, 118 }, 42, S_Keep, S_Leather, S_LeatherDark, 1.18f))].Parts;
		// The hammer's head is a bell on its side, with an iron striker through it
		Q[S_Bark].Prism(Along(-26), 7, 2.4f, 2.4f, 2.8f, 2.8f, 146); Shell(Q[S_Bell], Along(-29), 8, { { 0, 2, 2, 0 }, { 2, 4, 4, 0 }, { 5, 2.8f, 2.8f, 0 } }); for (float X : { 60.f, 98.f }) Shell(Q[S_Dark], Along(X), 8, { { 0, 3.6f, 3.6f, 0 }, { 5, 3.8f, 3.8f, 0 } });
		{ const FPlace H = Put(118, 0, -22); Shell(Q[S_Bronze], H, 14, { { 0, 18, 18, 0 }, { 5, 15, 15, 0 }, { 16, 12.4f, 12.4f, 0 }, { 32, 11, 11, 0 }, { 40, 7, 7, 0 }, { 44, 3, 3, 0 } }); Shell(Q[S_Bell], H, 14, { { -.6f, 18.6f, 18.6f, 0 }, { 2.4f, 18.2f, 18.2f, 0 } }); Shell(Q[S_Bell], H, 14, { { 19, 12.7f, 12.7f, 0 }, { 21, 12.6f, 12.6f, 0 } }); Shell(Q[S_Shard], H, 10, { { -8, 4, 4, 0 }, { -3, 7, 7, 0 }, { 3, 4, 4, 0 } }); }
		return M;
	}

	// 80s Thriller Villain: he arrives before the storm. Everything about him is pressed
	static FModel BuildVillain()
	{
		FModel M = Body(168, 3900, 1.04f);
		{
			FPart* B = Under(M).Parts;
			Shell(B[S_Bone], Put(1, 0, 84), 12, { { 0, 11, 12, 0 }, { 26, 14, 15, 0 }, { 44, 8, 8, 0 } }); B[S_Neon].Sheet({ { 13.4f, -1.6f, 122 }, { 13.4f, 1.6f, 122 }, { 17, 3, 96 }, { 16, 0, 90 }, { 17, -3, 96 } });					// the tie
			Shell(B[S_Noir], Put(-1, 0, 76), 18, { { 0, 14.6f, 16.6f, 0 }, { 12, 14, 16, 0 }, { 32, 18, 23, 0 }, { 44, 16.4f, 26, 0 }, { 50, 12, 24, 0 }, { 54, 8, 10, 0 } }, 20, 340);													// shoulders you could land on
			Shell(B[S_NoirDark], Put(-1, 0, 26), 18, { { 0, 25, 28, -5 }, { 30, 19, 21.6f, -2 }, { 52, 14.8f, 16.8f, 0 } }, 34, 326);
			for (float Side : { -1.f, 1.f })
			{
				B[S_NoirDark].Sheet({ { 13, Side * 6, 128 }, { 15, Side * 14, 122 }, { 19.6f, Side * 9, 106 }, { 17, Side * 2.6f, 86 }, { 17.6f, Side * 5, 108 } }); B[S_Neon].Sheet({ { 15.4f, Side * 14.2f, 122 }, { 20, Side * 9.2f, 106 }, { 17.4f, Side * 2.6f, 86 }, { 20.4f, Side * 9.9f, 105.8f }, { 15.8f, Side * 15, 122.4f } });
				// The collar stands up by itself
				B[S_Noir].Sheet({ { 8, Side * 9, 126 }, { -8, Side * 11, 126 }, { -10, Side * 12.6f, 150 }, { 6, Side * 13, 142 } }); B[S_Neon].Sheet({ { 6, Side * 13.1f, 142 }, { -10, Side * 12.7f, 150 }, { -10, Side * 12.8f, 151 }, { 6.4f, Side * 13.2f, 143 } });
			}
			B[S_Noir].Sheet({ { -8, -11, 126 }, { -8, 11, 126 }, { -10, 12.6f, 150 }, { -13, 0, 153 }, { -10, -12.6f, 150 } });
			Shell(B[S_Dark], Put(-1, 0, 80), 16, { { 0, 15, 17, 0 }, { 4, 15, 17, 0 } }); B[S_Chrome].Box(Put(14.6f, 0, 79.6f), { 1.6f, 6.4f, 5 });
		}
		{
			FPart* Q = Node(M, ENode::Head, 0, { 1, 0, 138 }).Parts; Skull(Q[S_PaleSkin], 1, 1.08f); Nose(Q[S_PaleSkin], 10.6f, 8, 1); Q[S_Dark].Box(Put(11, 0, 4.4f), { 1, 5.4f, .7f });
			// Mirrored shades. You are in them
			for (float Side : { -1.f, 1.f }) { Q[S_Chrome].Box(Put(11.4f, Side * 4.8f, 11, 8, Side * 12), { 1.6f, 7.4f, 5 }, .86f); Q[S_Dark].Box(Put(4, Side * 10, 14.4f), { 14, .8f, 1.4f }); Q[S_Neon].Box(Put(12.5f, Side * 4.8f, 13.2f, 8, Side * 12), { .5f, 5.4f, .6f }); } Q[S_Dark].Box(Put(11.6f, 0, 15), { 2, 17, 1.2f });
			// The hair took longer than the plan
			Shell(Q[S_HairDark], Put(-2, 0, 12), 12, { { -12, 8.4f, 8.6f, -2 }, { 2, 10.6f, 10.8f, 0 }, { 10, 11.6f, 10.9f, 0 } }, 84, 276); Shell(Q[S_HairDark], Put(0, 0, 20, 8), 12, { { 0, 12, 10.8f, 0 }, { 6, 12.6f, 10.4f, .6f }, { 12, 9, 8, -1 }, { 14, 3, 3, -3 } }); for (int I = 0; I < 5; ++I) Q[S_HairDark].Prism(Put(9, (float(I) - 2) * 3, 24, 62 + float(I % 2) * 9), 5, 3.4f, 2.6f, 1, .8f, 15); Q[S_Chrome].Gem({ 0, -11, 7 }, { 1, 1, 1.8f }, {});
		}
		Legs(M, S_NoirDark, S_NoirDark, S_Dark, .96f, 8.4f); for (int I = 0; I < 2; ++I) LegOf(M, ENode::Shin, I).Parts[S_Chrome].Box(Put(16, 0, -35.4f, 0, I ? 7.f : -7.f), { 3, 6.6f, 3 }, .8f);
		Hang(M, S_Noir, S_NoirDark, 80, 16, 18, 9, 80, 280, 14, 70, 390, -9);
		FreeArm(M, { 0, -27, 119 }, 0, 29, 27, S_Noir, S_Noir, S_Dark, 1.02f);
		const int Hand = WeaponArm(M, { 3, 28, 119 }, 40, S_Noir, S_Noir, S_Dark, 1.02f); FPart* Q = M.Nodes[size_t(Hand)].Parts;
		// The scythe: black tube, chrome, one line of light
		Q[S_Dark].Prism(Along(-46), 7, 1.8f, 1.8f, 1.8f, 1.8f, 190); Q[S_Neon].Prism(Along(62), 6, 2.1f, 2.1f, 2.1f, 2.1f, 4); for (float X : { -48.f, 10.f, 58.f, 134.f }) Shell(Q[S_Chrome], Along(X), 8, { { 0, 2.4f, 2.4f, 0 }, { 3, 2.8f, 2.8f, 0 }, { 6, 2.4f, 2.4f, 0 } });
		{ std::vector<FV3> Back, Edge; for (int I = 0; I <= 9; ++I) { const float K = float(I) / 9; Back.push_back({ 142 + 22 * std::sin(K * 2.6f), 0, 4 - 74 * K }); Edge.push_back({ 142 + 22 * std::sin(K * 2.6f) - 15 * (1 - K) * (.5f + .5f * std::sin(K * 3)), 0, 4 - 74 * K - 3 }); } for (size_t I = 1; I < Back.size(); ++I) { for (float Y : { -1.f, 1.f }) { const FV3 O{ 0, Y * 1.2f, 0 }; Q[S_Chrome].Face({ Back[I - 1] + O, Back[I] + O, Edge[I], Edge[I - 1] }, { 0, Y, 0 }); } Q[S_Shard].Sheet({ Edge[I - 1], Edge[I], Edge[I] + FV3{ -2.4f, 0, -.6f }, Edge[I - 1] + FV3{ -2.4f, 0, -.6f } }); Q[S_Dark].Face({ Back[I - 1] + FV3{ 0, -1.2f, 0 }, Back[I - 1] + FV3{ 0, 1.2f, 0 }, Back[I] + FV3{ 0, 1.2f, 0 }, Back[I] + FV3{ 0, -1.2f, 0 } }, { 1, 0, 0 }); } }
		return M;
	}

	// The Far Ape: more shoulder than anything else, and a beam it pulled out of the wrong house
	static FModel BuildApe()
	{
		FModel M = Body(152, 4100, 1.08f);
		{
			FPart* B = Under(M).Parts;
			Shell(B[S_Fur], Put(0, 0, 66), 14, { { 0, 15, 17, 0 }, { 12, 17, 19, 0 }, { 32, 21, 28, 2 }, { 48, 22, 35, 3 }, { 60, 17, 28, 5 }, { 68, 10, 14, 7 } }); Shell(B[S_Hide], Put(3, 0, 74), 10, { { 0, 15, 14, 0 }, { 14, 17, 16, 0 }, { 30, 20.6f, 22, 1 }, { 44, 19, 22, 3 } }, -60, 60);
			B[S_FurDark].Prism(Put(22, 0, 86, 4), 4, .8f, .8f, .8f, .8f, 28);
			for (int I = 0; I < 34; ++I) { const float A = ToRad(90 + 180 * Hash(float(I) + 400)), Z = 78 + 48 * Hash(float(I) + 440), R = Z > 105 ? 30.f : 21.f; B[I % 3 ? S_Fur : S_FurDark].Prism(Put(2 + std::cos(A) * R * .74f, std::sin(A) * R, Z, 138, A * 57.3f + 180), 4, 4.4f, 2.4f, .3f, .3f, 17 + 9 * Hash(float(I) + 480)); }
			for (float Side : { -1.f, 1.f }) for (int I = 0; I < 7; ++I) B[S_FurDark].Prism(Put(2 - float(I) * 2, Side * (30 + 3 * Hash(float(I))), 122 + 3 * Hash(float(I) + 9), 100, Side * (90 + float(I) * 12) + 180), 4, 4.6f, 2.6f, .3f, .3f, 18);
			// A snapped chain at the neck, and a small tag that says what it was catalogued as
			Shell(B[S_Steel], Put(8, 0, 124, -16), 12, { { 0, 15, 17, 0 }, { 5, 14, 16, 0 } }); Chain(B[S_Steel], { { 21, 4, 122 }, { 25, 7, 104 }, { 24, 9, 92 } }, 2.4f); B[S_Bone].Box(Put(23, -6, 110, -6), { 1, 7, 9 });
		}
		{
			FPart* Q = Node(M, ENode::Head, 0, { 13, 0, 134 }).Parts;
			Shell(Q[S_Fur], Put(-2, 0, -2), 12, { { 0, 9, 10, 0 }, { 8, 12, 12.6f, 0 }, { 18, 11.6f, 11.4f, 0 }, { 26, 8, 7, -2 }, { 33, 2, 2, -5 } }); Shell(Q[S_Hide], Put(4, 0, -5), 10, { { 0, 5, 6.4f, 3 }, { 4, 9.4f, 9, 1.4f }, { 10, 9.6f, 8.8f, .6f }, { 14, 7.6f, 8.6f, 0 }, { 20, 8, 8.6f, -1 } });
			Q[S_FurDark].Box(Put(8.6f, 0, 14.6f, 14), { 7, 20, 4 }, .8f); for (float Side : { -1.f, 1.f }) { Q[S_RedEye].Gem({ 11.6f, Side * 4.2f, 12.6f }, { .9f, 1.3f, .9f }, {}); Q[S_Dark].Gem({ 13.8f, Side * 2, 7 }, { 1.2f, 1.3f, 1 }, {}); Q[S_Bone].Prism(Put(13.6f, Side * 4.4f, 0, 0), 4, 1.6f, 1.4f, .3f, .3f, 7, 45); Q[S_Hide].Gem({ -1, Side * 13, 12 }, { 2.6f, 1.8f, 4 }, {}); }
			Q[S_Dark].Box(Put(12.8f, 0, 1.6f), { 2, 9, 1.2f });
		}
		Legs(M, S_Fur, S_FurDark, S_Hide, 1.3f, 13, 1.1f, true);
		{ const int F = FreeArm(M, { 6, -34, 120 }, 0, 40, 40, S_Fur, S_FurDark, S_Hide, 1.5f); Shell(M.Nodes[size_t(F)].Parts[S_Steel], Put(0, 0, -34), 9, { { 0, 8.4f, 8.2f, 0 }, { 6, 8.8f, 8.6f, 0 } }); for (int I = 0; I < 5; ++I) M.Nodes[size_t(F)].Parts[S_Fur].Prism(Put(-6, (float(I) - 2) * 2.4f, -8 - float(I % 2) * 7, 168), 4, 3, 2, .3f, .3f, 15); }
		FPart* Q = M.Nodes[size_t(WeaponArm(M, { 8, 35, 120 }, 50, S_Fur, S_FurDark, S_Hide, 1.5f))].Parts;
		// The beam: split oak, iron straps, the nails still in it, and the bracket a bell hung from
		Q[S_Bark].Prism(Along(18), 6, 4, 4, 5, 5, 32); Q[S_Bark].Prism(Along(50), 6, 7, 6, 12, 10, 90, 12); for (int I = 0; I < 5; ++I) Q[S_Bark].Prism(Put(134, (float(I) - 2) * 3.6f, 3 * std::sin(float(I) * 2), -90, (float(I) - 2) * 6), 4, 3.6f, 3, .4f, .4f, 14 + 7 * Hash(float(I) + 4));
		for (float X : { 70.f, 104.f, 126.f }) Shell(Q[S_Shard], Along(X), 6, { { 0, 10 + X * .03f, 8.4f + X * .03f, 0 }, { 6, 10.6f + X * .03f, 9 + X * .03f, 0 } }); for (int I = 0; I < 7; ++I) { const float A = float(I) * 2.4f; Q[S_Steel].Prism(Put(84 + float(I) * 7, std::sin(A) * 9, std::cos(A) * 9, 0, 0, -A * 57.3f), 4, 1.1f, 1.1f, .2f, .2f, 10); }
		Shell(Q[S_Bell], Put(110, 0, -34), 10, { { 0, 9, 9, 0 }, { 3, 7, 7, 0 }, { 12, 5.4f, 5.4f, 0 }, { 17, 2, 2, 0 } }); ChainLink(Q[S_Steel], { 110, 0, -14 }, { 90, 0, 0 }, 5, 3, 1.1f);
		return M;
	}

	// The Glutted Oracle: every answer they fed him is still in there
	static FModel BuildOracle()
	{
		FModel M = Body(136, 4300);
		{
			FPart* B = Under(M).Parts;
			Shell(B[S_Feast], Put(0, 0, 52), 18, { { 0, 22, 25, 0 }, { 8, 30, 33, 3 }, { 22, 36, 37, 6 }, { 38, 34, 35, 5 }, { 54, 26, 29, 2 }, { 68, 18, 23, 0 }, { 76, 11, 12, 0 } });
			// A cream vestment that no longer closes, a gold sash that gave up, and the seams letting go
			Shell(B[S_Cream], Put(0, 0, 48), 18, { { 0, 30, 34, 0 }, { 14, 34, 38, 3 }, { 30, 36.6f, 38, 5 }, { 46, 32, 35, 3 }, { 62, 22, 27, 0 }, { 74, 14, 16, 0 } }, 48, 312); for (float Side : { -1.f, 1.f }) for (int I = 0; I < 5; ++I) { const float Z = 62 + float(I) * 11; Rope(B[S_Gold], { { 32 - float(I) * 2.4f, Side * (25 - float(I) * 1.6f), Z }, { 38 - float(I) * 2.6f, Side * 10, Z - 2 } }, .7f); }
			Shell(B[S_Banner], Put(0, 0, 82, -4), 18, { { 0, 35.6f, 36.4f, 5.4f }, { 6, 34.6f, 35.4f, 5 } }); B[S_Gold].Gem({ 40.6f, 0, 82 }, { 2, 5, 5 }, {}); B[S_AshFire].Gem({ 42, 0, 82 }, { 1, 2.4f, 2.4f }, {});
			// Skills by the scroll, tucked wherever there was room
			for (int I = 0; I < 11; ++I) { const float A = ToRad(100 + float(I) * 16), H = Hash(float(I) + 500); const FPlace P = Put(std::cos(A) * 27, std::sin(A) * 30, 88 + 12 * H, 20 + 30 * H, A * 57.3f + 180); B[I % 3 ? S_Wax : S_Cream].Prism(P, 7, 2.6f, 2.6f, 2.6f, 2.6f, 24); B[S_Banner].Prism({ P.Apply({ 0, 0, 10 }), P.Turn, 1 }, 7, 2.9f, 2.9f, 2.9f, 2.9f, 3); }
			B[S_Cream].Sheet({ { 13, -11, 124 }, { 13, 11, 124 }, { 27, 13, 106 }, { 30, 0, 98 }, { 27, -13, 106 } });	// a napkin, tucked in, still hopeful
		}
		{
			FPart* Q = Node(M, ENode::Head, 0, { 2, 0, 130 }).Parts;
			Shell(Q[S_Skin], Put(0, 0, -5), 12, { { 0, 11, 12.6f, 2 }, { 6, 13, 13.6f, 1 }, { 14, 11.6f, 11, 0 }, { 23, 10.4f, 9.6f, 0 }, { 28, 7, 6.6f, 0 }, { 30, 2, 2, 0 } }); Nose(Q[S_Skin], 10.4f, 9, .9f); for (float Side : { -1.f, 1.f }) { Q[S_Skin].Gem({ 8, Side * 7, 7 }, { 4.6f, 4, 3.8f }, {}); Q[S_Dark].Box(Put(11, Side * 4.4f, 13.6f), { 1, 4.2f, .9f }); }	// eyes closed: he is counting
			Q[S_Dark].Box(Put(12.6f, 0, 3.6f), { 1, 4.6f, .8f }); Shell(Q[S_Wax], Put(0, 0, 14), 10, { { 0, 10.9f, 10.8f, 0 }, { 7, 10.6f, 10, 0 } }, 90, 270);
			// A laurel in gold, and a third eye that never got to sleep
			for (int I = 0; I < 12; ++I) for (float Up : { -1.f, 1.f }) { const float A = ToRad(-165 + float(I) * 30); Q[S_Gold].Gem({ std::cos(A) * 11.4f, std::sin(A) * 10.8f, 20 + Up * 1.8f }, { 1, 3.4f, 1.6f }, { 0, A * 57.3f, Up * 28 }); }
			Q[S_Gold].Gem({ 10.8f, 0, 21 }, { 1.4f, 3.4f, 2.4f }, {}); Q[S_RedEye].Gem({ 12, 0, 21 }, { .8f, 1.4f, 1.4f }, {});
		}
		Legs(M, S_Feast, S_Wax, S_Leather, 1.24f, 14, .92f); Hang(M, S_Cream, S_Feast, 66, 28, 33, 11, 55, 305, 17, 44, 410, -14);
		FreeArm(M, { 2, -29, 114 }, 0, 25, 24, S_Cream, S_Skin, S_Skin, 1.18f); { FNode& N = M.Nodes[M.Nodes.size() - 2]; Shell(N.Parts[S_Cream], Put(0, 0, -30), 9, { { 0, 13, 13, 0 }, { 14, 10, 10, 0 }, { 30, 8, 8, 0 } }); Shell(N.Parts[S_Gold], Put(0, 0, -31), 9, { { 0, 13.2f, 13.2f, 0 }, { 2, 13, 13, 0 } }); }
		FPart* Q = M.Nodes[size_t(WeaponArm(M, { 6, 30, 114 }, 38, S_Cream, S_Skin, S_Skin, 1.2f))].Parts;
		// The serving club: a ladle for a cauldron, and the cauldron was for a town
		Q[S_Bark].Prism(Along(8), 7, 2.4f, 2.4f, 2.6f, 2.6f, 84); Q[S_Bell].Gem({ 6, 0, 0 }, { 4, 4, 4 }, {}); for (float X : { 52.f, 84.f }) Shell(Q[S_Gold], Along(X), 8, { { 0, 3.2f, 3.2f, 0 }, { 2, 4, 4, 0 }, { 4, 3.2f, 3.2f, 0 } });
		Shell(Q[S_Steel], Along(88), 12, { { 0, 5, 5, 0 }, { 5, 14, 14, 0 }, { 20, 20, 19, 0 }, { 34, 20, 19, 0 }, { 44, 12, 12, 0 }, { 48, 4, 4, 0 } }); for (int I = 0; I < 6; ++I) { const float A = Tau * float(I) / 6; Q[S_Shard].Prism(Put(114, std::sin(A) * 18, std::cos(A) * 18, 0, 0, -A * 57.3f), 4, 3.6f, 3.6f, .5f, .5f, 9, 45); } Shell(Q[S_AshFire], Along(107), 12, { { 0, 20.4f, 19.4f, 0 }, { 1.4f, 20.4f, 19.4f, 0 } });
		return M;
	}

	// The Stillness Sovereign: given a chair. Everything about it falls straight down
	static FModel BuildSovereign()
	{
		FModel M = Body(186, 4500, 1.1f);
		{
			FPart* B = Under(M).Parts;
			Shell(B[S_Still], Put(0, 0, 70), 16, { { 0, 13, 15, 0 }, { 14, 12, 14, 0 }, { 34, 15, 19, 0 }, { 48, 13, 18, 0 }, { 58, 7, 8, 0 } });
			Shell(B[S_Still], Put(0, 0, 4), 20, { { 0, 27, 29, 0 }, { 8, 25, 27, 0 }, { 40, 19, 21, 0 }, { 68, 14, 16, 0 } }, 24, 336); Shell(B[S_StillDark], Put(0, 0, 4), 20, { { -.4f, 27.4f, 29.4f, 0 }, { 5, 26.2f, 28.2f, 0 } }, 24, 336);
			for (int I = 0; I < 3; ++I) B[I % 2 ? S_Still : S_StillDark].Sheet({ { 15 + float(I) * .6f, -9 + float(I) * 2.4f, 76 }, { 15 + float(I) * .6f, 9 - float(I) * 2.4f, 76 }, { 25 + float(I) * .8f, 8 - float(I) * 2, 8 + float(I) * 13 }, { 25 + float(I) * .8f, -8 + float(I) * 2, 8 + float(I) * 13 } });
			Shell(B[S_Gold], Put(0, 0, 76), 16, { { 0, 14, 16, 0 }, { 5, 13.4f, 15.4f, 0 } }); B[S_Shard].Gem({ 15, 0, 78.4f }, { 1.6f, 3, 3 }, {});
			// A mantle like the back of a throne
			for (float Side : { -1.f, 1.f }) { Shell(B[S_StillDark], Put(-1, Side * 20, 122, 0, 0, Side * -14), 12, { { -10, 12.6f, 15, 0 }, { 0, 11, 13, 0 }, { 5, 5, 6, 0 } }); Shell(B[S_Gold], Put(-1, Side * 20, 122, 0, 0, Side * -14), 12, { { -11, 12.9f, 15.3f, 0 }, { -9, 12.8f, 15.2f, 0 } }); B[S_StillDark].Sheet({ { -13, Side * 3, 112 }, { -13, Side * 19, 116 }, { -17, Side * 25, 160 }, { -16, Side * 13, 178 }, { -15, Side * 4, 166 } }); B[S_Gold].Sheet({ { -17, Side * 25, 160 }, { -16, Side * 13, 178 }, { -15.6f, Side * 12, 175 }, { -16.4f, Side * 23.6f, 159 } }); }
		}
		{
			// A mask with no mouth. Seven points on the crown, and the eighth is missing
			FPart* Q = Node(M, ENode::Head, 0, { 1, 0, 138 }).Parts; Shell(Q[S_StillDark], Put(-2, 0, -4), 12, { { 0, 8, 8, 0 }, { 10, 11, 10.6f, 0 }, { 24, 10.4f, 10, 0 }, { 30, 5, 5, 0 } }, 70, 290);
			Shell(Q[S_Mask], Put(0, 0, -3), 12, { { 0, 6.6f, 5, 3 }, { 7, 10.4f, 8, 1 }, { 16, 11.6f, 9.6f, 0 }, { 26, 9.6f, 9, 0 } }, -80, 80); for (float Side : { -1.f, 1.f }) { Q[S_Dark].Box(Put(11.3f, Side * 4, 12.4f, 0, Side * 14), { 1, 4.6f, .9f }); Q[S_Gold].Prism(Put(11.2f, Side * 4, 11.4f, 186), 4, .4f, .4f, .2f, .2f, 9); }
			Shell(Q[S_Gold], Put(0, 0, 23), 14, { { 0, 11.4f, 10.8f, 0 }, { 3.4f, 11.8f, 11.2f, 0 } }); for (int I = 0; I < 8; ++I) if (I != 4) { const float A = Tau * float(I) / 8; Q[S_Gold].Prism(Put(std::cos(A) * 11, std::sin(A) * 10.4f, 26), 4, 1.9f, 1.4f, .2f, .2f, I ? 13.f : 21.f, A * 57.3f + 45); }
		}
		{ FPart* Q = Node(M, ENode::Halo, 0, { -20, 0, 142 }).Parts; for (int I = 0; I < 7; ++I) { const float A = Tau * float(I) / 7; Q[S_Shard].Gem({ 0, std::cos(A) * 34, std::sin(A) * 34 }, { 1.6f, 2.6f, 4.4f }, { 0, 0, 90 - A * 57.3f }); } for (int I = 0; I < 28; ++I) { const float A0 = Tau * float(I) / 28, A1 = Tau * (float(I) + .7f) / 28; Q[S_Gold].Sheet({ { 0, std::cos(A0) * 28, std::sin(A0) * 28 }, { 0, std::cos(A1) * 28, std::sin(A1) * 28 }, { 0, std::cos(A1) * 29, std::sin(A1) * 29 }, { 0, std::cos(A0) * 29, std::sin(A0) * 29 } }); } }
		Legs(M, S_StillDark, S_Gold, S_Gold, .84f, 8); Hang(M, S_Still, S_StillDark, 126, 14, 19, 9, 110, 250, 15, 108, 430, -5);
		FreeArm(M, { 0, -22, 118 }, 0, 29, 27, S_Still, S_Gold, S_Mask, .92f); { FNode& N = M.Nodes.back(); for (int I = 0; I < 2; ++I) N.Parts[I ? S_StillDark : S_Still].Sheet({ { -4, I ? 5.f : -5.f, -4 }, { 6, I ? 5.f : -5.f, -4 }, { 7, I ? 7.f : -7.f, -24 }, { -6, I ? 8.f : -8.f, -54 }, { -14, I ? 5.f : -5.f, -40 } }); }
		FPart* Q = M.Nodes[size_t(WeaponArm(M, { 4, 23, 118 }, 40, S_Still, S_Gold, S_Mask, .94f))].Parts;
		Q[S_StillDark].Prism(Along(-64), 8, 1.7f, 1.7f, 1.9f, 1.9f, 190); Q[S_Gold].Gem({ -66, 0, 0 }, { 6, 2.6f, 2.6f }, {}); for (float X : { -20.f, 58.f, 116.f }) Shell(Q[S_Gold], Along(X), 8, { { 0, 2.3f, 2.3f, 0 }, { 2, 3, 3, 0 }, { 4, 2.3f, 2.3f, 0 } });
		{ const FV3 L[] = { { 124, 0, 3 }, { 132, 0, 9 }, { 150, 0, 9 }, { 170, 0, 4 }, { 186, 0, -8 }, { 166, 0, -10 }, { 144, 0, -9 }, { 128, 0, -4 } }; for (float Y : { -1.f, 1.f }) for (int I = 0; I < 8; ++I) Q[I > 3 && I < 7 ? S_Shard : S_Mask].Tri(FV3{ 150, Y * 1.7f, 0 }, L[I], L[(I + 1) % 8], { 0, Y, 0 }); Q[S_Gold].Prism(Put(134, 0, 7, 30), 4, 2, 1, .2f, .2f, 14, 45); }
		return M;
	}

	// The King Who Cannot Die: everything that was ever done to him is still in him
	static FModel BuildKing()
	{
		FModel M = Body(170, 4700, 1.1f);
		{
			FPart* B = Under(M).Parts;
			Shell(B[S_Royal], Put(0, 0, 70), 14, { { 0, 14, 16.6f, 0 }, { 14, 13, 15.6f, 0 }, { 34, 17, 23, 0 }, { 48, 15, 22, 0 }, { 58, 8, 9, 0 } }); Shell(B[S_Steel], Put(.6f, 0, 84), 12, { { 0, 15, 17, 0 }, { 20, 18.6f, 22, 0 }, { 34, 16, 19, 0 } }, -72, 72);
			// Eight stones for eight principles. None of them helped
			for (int I = 0; I < 8; ++I) { const float A = Tau * float(I) / 8 + .39f; const int C[] = { S_Shard, S_AshFire, S_Gold, S_Ruby, S_GraveFire, S_Neon, S_Bone, S_Window }; const FV3 At{ 19.6f - std::fabs(std::cos(A)) * 1.8f, std::cos(A) * 7.4f, 103 + std::sin(A) * 7.4f }; B[S_Gold].Gem(At, { 1.4f, 2.6f, 2.6f }, {}); B[C[I]].Gem(At + FV3{ 1.2f, 0, 0 }, { 1, 1.6f, 1.6f }, {}); }
			Shell(B[S_Bone], Put(-1, 0, 118), 16, { { -4, 19, 27, 0 }, { 3, 18, 25, 0 }, { 9, 12, 15, 0 }, { 13, 8.6f, 9.4f, 0 } }); for (int I = 0; I < 11; ++I) { const float A = Tau * float(I) / 11; B[S_Dark].Gem({ -1 + std::cos(A) * 18.4f, std::sin(A) * 25.6f, 118 }, { 1, 1, 2.6f }, {}); }	// ermine
			for (float Side : { -1.f, 1.f }) Pauldron(B[S_Steel], B[S_Gold], { 0, Side * 25, 119 }, Side, 13, 3, 22); Shell(B[S_Gold], Put(0, 0, 72), 14, { { 0, 15.6f, 18, 0 }, { 6, 15, 17.4f, 0 } });
			// Swords, spears and arrows, left where they were put
			const struct { float X, Y, Z, P, W, L; int S; } In[] = { { -10, 8, 116, 52, 158, 46, S_Steel }, { -12, -9, 104, 34, 202, 40, S_Steel }, { -11, 3, 92, 20, 176, 34, S_Bark }, { -8, -16, 118, 62, 220, 38, S_Bark }, { 13, -9, 92, 24, -30, 30, S_Bark }, { -12, 13, 98, 40, 140, 30, S_Bark } };
			for (const auto& K : In) { const FPlace P = Put(K.X, K.Y, K.Z, K.P - 90, K.W); B[K.S].Prism(P, 4, K.S == S_Steel ? 2.4f : .8f, .8f, K.S == S_Steel ? 2.8f : .8f, .8f, K.L); if (K.S == S_Steel) { B[S_Bell].Box({ P.Apply({ 0, 0, K.L }), P.Turn, 1 }, { 15, 2.4f, 2.4f }); B[S_LeatherDark].Prism({ P.Apply({ 0, 0, K.L + 2 }), P.Turn, 1 }, 6, 1.5f, 1.5f, 1.5f, 1.5f, 12); } else for (int F = 0; F < 3; ++F) { const float A = float(F) * 120; const FV3 O = Rotate({ 0, A, 0 }, { 3.4f, 0, 0 }); B[S_Bone].Sheet({ P.Apply({ 0, 0, K.L - 9 }), P.Apply(O + FV3{ 0, 0, K.L - 7 }), P.Apply(O + FV3{ 0, 0, K.L + 1 }), P.Apply({ 0, 0, K.L - 1 }) }); } }
		}
		{
			FPart* Q = Node(M, ENode::Head, 0, { 1, 0, 138 }).Parts; Skull(Q[S_Pallid], 1, .9f); Nose(Q[S_Pallid], 10.2f, 8, 1.1f); for (float Side : { -1.f, 1.f }) { Q[S_Dark].Gem({ 9.8f, Side * 4.2f, 12 }, { 2, 2.6f, 2 }, {}); Q[S_Shard].Gem({ 11.2f, Side * 4.2f, 12 }, { .7f, .8f, .8f }, {}); Q[S_Dark].Gem({ 8.6f, Side * 6.6f, 5.4f }, { 2, 1.4f, 2.6f }, {}); }
			Shell(Q[S_Silver], Put(2, 0, -20), 9, { { 0, 1.4f, 2, 7 }, { 10, 5.4f, 6, 4 }, { 20, 9, 8.6f, 1 }, { 26, 9.8f, 9.4f, -.6f } }, -80, 80); Shell(Q[S_Silver], Put(-3, 0, -10), 10, { { 0, 8, 11, -3 }, { 14, 9.6f, 11, 0 }, { 30, 9.8f, 10.6f, 1 } }, 80, 280);
			// The crown has grown in
			Shell(Q[S_Gold], Put(0, 0, 20), 14, { { 0, 12.2f, 11.2f, 0 }, { 5, 12.8f, 11.8f, 0 } }); for (int I = 0; I < 9; ++I) { const float A = Tau * float(I) / 9; Q[S_Gold].Prism(Put(std::cos(A) * 12.2f, std::sin(A) * 11.2f, 24, -10, A * 57.3f), 4, 1.6f, 2.8f, .3f, .3f, I == 3 || I == 5 ? 5.f : 14.f); } Q[S_Ruby].Gem({ 13, 0, 22.6f }, { 1, 2, 2 }, {});
		}
		Legs(M, S_RoyalDark, S_Steel, S_Steel, 1.04f, 9.4f); Hang(M, S_Royal, S_RoyalDark, 124, 15, 23, 13, 95, 265, 15, 122, 450, -6); Hang(M, S_RoyalDark, S_Royal, 76, 15, 17, 5, -40, 40, 10, 48, 470);
		{ const int F = FreeArm(M, { 0, -26, 118 }, 0, 29, 27, S_Royal, S_Steel, S_Pallid, 1.04f); M.Nodes[size_t(F)].Parts[S_Bark].Prism(Put(3, 3, -12, 62, 40), 4, .8f, .8f, .8f, .8f, 26); }
		FPart* Q = M.Nodes[size_t(WeaponArm(M, { 4, 27, 118 }, 40, S_Royal, S_Steel, S_Pallid, 1.06f))].Parts;
		Shell(Q[S_RoyalDark], Along(18), 8, { { 0, 2, 2, 0 }, { 32, 2.3f, 2.3f, 0 } }); Q[S_Gold].Gem({ 14, 0, 0 }, { 5, 5, 5 }, {}); Q[S_Ruby].Gem({ 14, 5, 0 }, { 2, 1, 2 }, {});
		for (float Side : { -1.f, 1.f }) { Q[S_Gold].Prism(Put(52, 0, 0, Side > 0 ? -14.f : 194.f), 5, 3, 2.6f, 1.8f, 1.6f, 21); Q[S_Gold].Gem({ 57, 0, Side * 20 }, { 3.4f, 2.6f, 3.4f }, {}); } Q[S_Gold].Gem({ 53, 0, 0 }, { 6, 4, 6 }, {});
		Q[S_Steel].Prism(Along(56), 4, 7, 2, 6.4f, 1.7f, 88); Q[S_Steel].Prism(Along(144), 4, 6.4f, 1.7f, 0, 0, 26); for (float Side : { -1.f, 1.f }) Q[S_Shard].Prism(Put(58, 0, Side * 6.2f, -90), 4, 1.3f, .6f, 1.2f, .5f, 86); Q[S_Ruby].Prism(Along(60), 4, 1.4f, 2.3f, .8f, 1.9f, 62);
		return M;
	}

	// Fourswarm, the Four-Armed: he took the farm to war with him, and carries the door he came home to
	static FModel BuildFourswarm()
	{
		FModel M = Body(142, 5100, 1.18f);
		{
			FPart* B = Under(M).Parts;
			Shell(B[S_Clay], Put(0, 0, 68), 14, { { 0, 15, 18, 0 }, { 12, 14.6f, 17.6f, 0 }, { 28, 18, 25, 0 }, { 44, 19, 30, 0 }, { 54, 15, 25, 0 }, { 62, 9, 11, 0 } });
			// Chest and belly are drawn in slabs: a man who lifted things for a living
			for (float Side : { -1.f, 1.f }) { B[S_Clay].Gem({ 14, Side * 9.4f, 110 }, { 6, 9.4f, 7 }, {}); for (int I = 0; I < 3; ++I) B[S_Clay].Gem({ 13.4f, Side * 4.4f, 82 + float(I) * 7 }, { 3, 4.4f, 3.6f }, {}); Shell(B[S_Clay], Put(0, Side * 24, 101, 0, 0, Side * -30), 10, { { -8, 9, 9, 0 }, { 0, 9.6f, 9.6f, 0 }, { 7, 4, 4, 0 } }); }
			Rope(B[S_Bark], { { 13, -24, 122 }, { 21, -10, 108 }, { 18, 6, 90 }, { 12, 17, 78 } }, 2.4f); Rope(B[S_Bark], { { 13, 24, 122 }, { 21.6f, 10, 108 }, { 18.4f, -6, 90 }, { 12, -17, 78 } }, 2.4f); B[S_Steel].Gem({ 21.6f, 0, 100 }, { 2, 5, 5 }, {});
			// Eleven tags on the strap, all in one hand's writing
			for (int I = 0; I < 11; ++I) { const float K = float(I) / 10; B[S_Mail].Box(Put(22.4f - 8 * std::fabs(K - .4f), -19 + 33 * K, 111 - 30 * K, 8), { .8f, 2.6f, 4.6f }); }
			Shell(B[S_Field], Put(0, 0, 64), 14, { { 0, 18.6f, 21, 0 }, { 8, 16.4f, 19.6f, 0 }, { 14, 15.6f, 18.6f, 0 } }); Shell(B[S_Leather], Put(0, 0, 76), 14, { { 0, 16.4f, 19.6f, 0 }, { 5, 16, 19.2f, 0 } }); for (float Side : { -1.f, 1.f }) B[S_Leather].Box(Put(4, Side * 19, 64), { 11, 6, 13 }, .9f);
			// The door of his house. It is burned on one side
			const FPlace P = Put(-23, 0, 74, 6); for (int I = 0; I < 5; ++I) { const float Y = (float(I) - 2) * 9.4f; B[I == 1 ? S_FieldDark : S_Bark].Box({ P.Apply({ 0, Y, 3 * Hash(float(I) + 71) }), P.Turn, 1 }, { 4, 9, 78 - (I > 2 ? 9 * float(I - 2) + 5 * Hash(float(I)) : 0) }); } for (float Z : { 14.f, 56.f }) B[S_Steel].Box({ P.Apply({ -2.6f, 0, Z }), P.Turn, 1 }, { 1.6f, 48, 5 }); B[S_Bell].Gem(P.Apply({ -4, 15, 36 }), { 2, 2.6f, 2.6f }, {}); for (int I = 0; I < 4; ++I) B[S_AshFire].Gem(P.Apply({ -1, 13 + float(I) * 2.4f, 68 - float(I) * 5 }), { 1.6f, 1.4f, 2.4f }, {});
		}
		{
			FPart* Q = Node(M, ENode::Head, 0, { 2, 0, 135 }).Parts; Skull(Q[S_Clay], 1, 1.16f); Nose(Q[S_Clay], 11, 8, 1.2f); Eyes(Q[S_Bone], Q[S_Dark], 10.6f, 4.4f, 12.4f, 1.3f); Q[S_Clay].Box(Put(10.4f, 0, 14.6f, 12), { 4, 14, 2.6f }); Q[S_Dark].Box(Put(11.6f, 0, 4), { 1, 6, .9f }); Rope(Q[S_Ash], { { 11.4f, -7.4f, 19 }, { 12.2f, -4.6f, 12 }, { 10.6f, -6.4f, 5 } }, .8f);
			// A pot helm with the farm's straw still under it, and a cloth his daughter dyed
			for (int I = 0; I < 15; ++I) { const float A = ToRad(70 + float(I) * 15.7f); Q[S_Straw].Prism(Put(std::cos(A) * 9, std::sin(A) * 9, 17, 154 + 14 * Hash(float(I)), A * 57.3f + 180), 4, 1.5f, 1.2f, .3f, .3f, 13 + 7 * Hash(float(I) + 4)); }
			Shell(Q[S_Steel], Put(0, 0, 17, 4), 12, { { 0, 14.4f, 13.4f, 0 }, { 2, 12.6f, 11.8f, 0 }, { 9, 10.8f, 10, 0 }, { 13, 5, 5, 0 }, { 14.4f, 1, 1, 0 } }); Shell(Q[S_Banner], Put(0, 0, 16.4f, 4), 12, { { 0, 12.8f, 11.8f, 0 }, { 3.6f, 12.9f, 12, 0 } }); Q[S_Dark].Sheet({ { 9.4f, 5, 23 }, { 11.6f, 3, 21 }, { 11, 7, 19 }, { 8.8f, 7, 23 } });
		}
		for (int I = 0; I < 2; ++I) Rag(Node(M, ENode::Strip, 1, { -12, I ? 3.f : -3.f, 17 }, I + 500, { -12, I ? 16.f : -12.f, 0 }).Parts[S_Banner], 5, 36, float(I) + 501);
		Legs(M, S_Field, S_FieldDark, S_LeatherDark, 1.24f, 11.4f); for (int I = 0; I < 2; ++I) for (int K = 0; K < 3; ++K) Shell(LegOf(M, ENode::Shin, I).Parts[S_Wax], Put(0, 0, -28 + float(K) * 7, 0, 0, K % 2 ? 8.f : -8.f), 8, { { 0, 6.6f + float(K) * .6f, 6.4f + float(K) * .6f, 0 }, { 4, 7 + float(K) * .6f, 6.8f + float(K) * .6f, -.6f } });
		Hang(M, S_Field, S_FieldDark, 72, 17, 20, 9, 60, 300, 12, 36, 510);
		// Four arms, four tools: billhook, cleaver, sickle and a spade ground to an edge
		const auto Tool = [&](int F, int Kind, float Low)
		{
			FPart* Q = M.Nodes[size_t(F)].Parts; const FPlace P = Put(3, 0, -Low - 5, 0);
			const auto At = [&](float X, float Y, float Z) { return P.Apply({ X, Y, Z }); }; Q[S_Bark].Prism({ At(-14, 0, 0), { -90, 0, 0 }, 1 }, 6, 1.7f, 1.7f, 1.9f, 1.9f, 34);
			std::vector<FV3> L; if (Kind == 0) L = { At(18, 0, 3), At(60, 0, 5), At(70, 0, -7), At(56, 0, -10), At(20, 0, -7) }; else if (Kind == 1) { L = { At(18, 0, 2), At(34, 0, 7), At(56, 0, 6), At(68, 0, -9), At(70, 0, -22), At(56, 0, -12), At(38, 0, -4), At(20, 0, -2) }; } else L = { At(20, 0, 3), At(38, 0, 8), At(68, 0, 6), At(74, 0, 0), At(68, 0, -6), At(38, 0, -8), At(20, 0, -3) };
			FV3 Mid; for (const FV3& V : L) Mid = Mid + V * (1.f / float(L.size())); for (float Y : { -1.f, 1.f }) for (size_t I = 0; I < L.size(); ++I) Q[I + 3 >= L.size() ? S_Steel : S_Shard].Tri(Mid + FV3{ 0, Y * 1.5f, 0 }, L[I], L[(I + 1) % L.size()], { 0, Y, 0 });
		};
		Tool(FreeArm(M, { 1, -33, 120 }, 0, 30, 28, S_Clay, S_Clay, S_Clay, 1.24f), 0, 28); Tool(FreeArm(M, { 4, -26, 100 }, 1, 27, 25, S_Clay, S_FieldDark, S_Clay, 1.06f), 1, 25); Tool(FreeArm(M, { 4, 26, 100 }, 2, 27, 25, S_Clay, S_FieldDark, S_Clay, 1.06f), 2, 25);
		FPart* Q = M.Nodes[size_t(WeaponArm(M, { 4, 34, 120 }, 42, S_Clay, S_Clay, S_Clay, 1.26f))].Parts;
		Q[S_Bark].Prism(Along(18), 7, 2.2f, 2.2f, 2.6f, 2.6f, 44); Q[S_Steel].Gem({ 16, 0, 0 }, { 4, 3.4f, 3.4f }, {}); for (float X : { 56.f, 62.f }) Shell(Q[S_Dark], Along(X), 7, { { 0, 3.6f, 3.6f, 0 }, { 4, 3.6f, 3.6f, 0 } });
		{ const FV3 L[] = { { 64, 0, 4 }, { 116, 0, 7 }, { 134, 0, 2 }, { 142, 0, -12 }, { 128, 0, -11 }, { 104, 0, -12 }, { 66, 0, -5 } }; for (float Y : { -1.f, 1.f }) for (int I = 0; I < 7; ++I) Q[I > 2 && I < 6 ? S_Shard : S_Steel].Tri({ 104, Y * 2, -1 }, L[I], L[(I + 1) % 7], { 0, Y, 0 }); }
		return M;
	}

	// Manishe, of the Hired Pride: teeth in front, an engine behind, and a contract in between
	static FModel BuildManishe()
	{
		FModel M = Body(158, 5300, 1.08f);
		{
			FPart* B = Under(M).Parts;
			Shell(B[S_Pelt], Put(0, 0, 68), 14, { { 0, 12.6f, 14, 0 }, { 12, 11.6f, 13, 0 }, { 30, 18, 21, 2 }, { 46, 18, 25, 2 }, { 56, 13, 19, 3 }, { 64, 8.6f, 9.6f, 5 } }); Shell(B[S_Cream], Put(2, 0, 76), 10, { { 0, 10.6f, 9, 0 }, { 22, 17, 13, 1.4f }, { 40, 16.4f, 13, 2 } }, -58, 58);
			for (int I = 0; I < 5; ++I) for (float Side : { -1.f, 1.f }) B[S_ManeDark].Sheet({ { -13 - float(I % 2) * 2, Side * 3, 82 + float(I) * 8 }, { -8, Side * 14, 86 + float(I) * 8 }, { -9, Side * 15, 83 + float(I) * 8 } });	// stripes
			// The engine: a block, two stacks and a flywheel. It idles
			B[S_Steel].Box(Put(-24, 0, 92, 8), { 15, 24, 26 }, .9f); for (int I = 0; I < 4; ++I) B[S_Dark].Box(Put(-25, 0, 95 + float(I) * 5, 8), { 17, 26, 1.6f }); for (float Side : { -1.f, 1.f }) { Rope(B[S_Rust], { { -26, Side * 9, 114 }, { -32, Side * 13, 122 }, { -34, Side * 14, 146 } }, 3); B[S_EngineHot].Prism(Put(-34, Side * 14, 145), 8, 2.6f, 2.6f, 2.6f, 2.6f, 2.4f); Rope(B[S_Bell], { { -20, Side * 12, 100 }, { -10, Side * 21, 108 }, { 6, Side * 23, 112 } }, 1.5f); }
			Shell(B[S_Bell], Put(-34, 0, 102, 90), 14, { { 0, 9, 9, 0 }, { 3, 9.6f, 9.6f, 0 }, { 5, 4, 4, 0 } }); B[S_EngineHot].Gem({ -39.6f, 0, 102 }, { 1.4f, 3, 3 }, {});
			Rope(B[S_Leather], { { 10, -23, 124 }, { 20, -8, 106 }, { 15, 8, 86 }, { 9, 13, 78 } }, 2.2f); for (int I = 0; I < 4; ++I) B[S_Bone].Prism(Put(21 - float(I) * 1.4f, -9 + float(I) * 5, 106 - float(I) * 6, 176), 4, 1.6f, 1.4f, .2f, .2f, 6.4f);	// one tooth for each contract
			Pauldron(B[S_Steel], B[S_EngineHot], { 2, 25, 121 }, 1, 14, 3, 20); Shell(B[S_Leather], Put(0, 0, 70), 14, { { 0, 13.6f, 15, 0 }, { 6, 13, 14.4f, 0 } }); B[S_Bell].Gem({ 14.6f, 0, 73 }, { 1.4f, 4.4f, 4.4f }, {});
		}
		{
			FPart* Q = Node(M, ENode::Head, 0, { 9, 0, 134 }).Parts;
			// The mane first, then the face looks out of it
			for (int R = 0; R < 3; ++R) for (int I = 0; I < 16; ++I) { const float A = Tau * (float(I) + .5f * float(R % 2)) / 16, L = 15 + 7 * Hash(float(I * 3 + R) + 90); const FV3 O{ -1 - float(R) * 5, std::sin(A) * (9.6f + float(R)), 9 + std::cos(A) * (9.6f + float(R)) }; const FV3 W = Unit(FV3{ -.45f - .4f * float(R), std::sin(A), std::cos(A) }), E = O + W * L, S = Unit(Cross(W, { 1, 0, 0 })) * 4.4f; Q[R == 1 ? S_ManeDark : S_Mane].Sheet({ O + S, E, O - S }); Q[R == 1 ? S_ManeDark : S_Mane].Sheet({ O + FV3{ 2.4f, 0, 0 }, E, O + S }); Q[R == 1 ? S_ManeDark : S_Mane].Sheet({ O + FV3{ 2.4f, 0, 0 }, O - S, E }); }
			Shell(Q[S_Pelt], Put(-6, 0, 10, -86), 12, { { 0, 9, 9.4f, 0 }, { 9, 10.6f, 10.4f, 0 }, { 15, 8.6f, 8.8f, 0 }, { 19, 6, 6.4f, 1.6f }, { 27, 4.8f, 5.6f, 2.4f }, { 30, 2.6f, 3.4f, 2.4f } }); Shell(Q[S_Cream], Put(2, 0, 3.6f, -80), 10, { { 0, 4, 6, 0 }, { 12, 3.4f, 5, 0 }, { 19, 1.4f, 2.6f, 0 } }); Q[S_Dark].Gem({ 23.6f, 0, 11 }, { 1.8f, 2.8f, 1.7f }, {});
			for (float Side : { -1.f, 1.f }) { Q[S_EngineHot].Gem({ 10.6f, Side * 5.6f, 15 }, { 1.4f, 1.9f, 1 }, { 0, Side * 20, Side * -18 }); Q[S_ManeDark].Sheet({ { 9.4f, Side * 2.6f, 17 }, { 11, Side * 5.6f, 17.4f }, { 8.4f, Side * 9.4f, 20 }, { 8, Side * 5, 19 } }); Q[S_Bone].Prism(Put(20, Side * 3.4f, 6.4f, 176), 4, 1.3f, 1.2f, .2f, .2f, 6.4f); Q[S_Bone].Prism(Put(17, Side * 3.8f, 3, -4), 4, 1, 1, .2f, .2f, 4); Q[S_Pelt].Prism(Put(-3, Side * 8.6f, 18, 6, 0, Side * -24), 4, 4.4f, 2, .6f, .4f, 11); Q[S_Bell].Ring({ -3, Side * 13.4f, 27 }, 1.2f, 1.9f, 0, Tau, 8); }
		}
		int Last = 0; for (int I = 0; I < 7; ++I) { Shell(Node(M, ENode::Tail, Last, I ? FV3{ 0, 0, -11 } : FV3{ -11, 0, 76 }, I, { I ? (I < 4 ? -14.f : 16.f) : -48.f, 0, 0 }).Parts[S_Pelt], Put(0, 0, -12), 7, { { 0, 2.3f, 2.3f, 0 }, { 12, 2.7f, 2.7f, 0 } }); Last = int(M.Nodes.size()) - 1; } M.Nodes[size_t(Last)].Parts[S_ManeDark].Gem({ 0, 0, -16 }, { 4.6f, 4.6f, 10 }, {});
		// He stands on his toes, so the heel is a second knee
		for (int I = 0; I < 2; ++I)
		{
			const float Side = I ? 1.f : -1.f; { FPart* Q = Node(M, ENode::Leg, 0, { 0, Side * 9.6f, HipHeight }, I).Parts; Shell(Q[S_Field], Put(0, 0, -34), 10, { { 0, 8, 7.6f, 2 }, { 12, 10, 9, 1 }, { 30, 11.6f, 10, 0 }, { 40, 7, 7, 0 } }); }
			const int U = int(M.Nodes.size()) - 1; FPart* Q = Node(M, ENode::Shin, U, { 0, 0, -KneeDrop }, I).Parts;
			Shell(Q[S_Pelt], Put(-9, 0, -20, -26), 9, { { 0, 3.6f, 3.6f, 0 }, { 12, 6, 5.6f, 0 }, { 24, 6.4f, 6, 0 }, { 27, 3, 3, 0 } }); Shell(Q[S_Pelt], Put(1, 0, -35, 32), 9, { { 0, 4.4f, 4.6f, 0 }, { 17, 3.6f, 3.6f, 0 }, { 20, 2, 2, 0 } }); Shell(Q[S_Steel], Put(-3.6f, 0, -28, 32), 9, { { 0, 5, 5, 0 }, { 6, 4.8f, 4.8f, 0 } }); Q[S_Pelt].Box(Put(5, 0, -37), { 17, 11, 6.4f }, .7f); for (int K = 0; K < 3; ++K) Q[S_Bone].Prism(Put(12, (float(K) - 1) * 3.6f, -34.6f, -102), 4, 1.3f, 1.1f, .2f, .2f, 7);
		}
		Hang(M, S_Leather, S_Banner, 72, 13, 15, 7, 80, 280, 10, 30, 530);
		{ const int F = FreeArm(M, { 4, -26, 118 }, 0, 30, 30, S_Pelt, S_Pelt, S_Pelt, 1.18f); FPart* Q = M.Nodes[size_t(F)].Parts; for (int K = 0; K < 4; ++K) Q[S_Bone].Prism(Put(3.4f, (float(K) - 1.5f) * 2.2f, -44, 168), 4, 1, .9f, .1f, .1f, 9); for (int K = 0; K < 3; ++K) Shell(Q[S_Leather], Put(0, 0, -26 + float(K) * 6), 8, { { 0, 6.8f, 6.8f, 0 }, { 4, 7, 7, 0 } }); }
		FPart* Q = M.Nodes[size_t(WeaponArm(M, { 7, 27, 118 }, 42, S_Pelt, S_Pelt, S_Pelt, 1.2f))].Parts;
		// The engine chain: a motor on a grip, and a bar with the chain running round it
		Shell(Q[S_Dark], Along(26), 7, { { 0, 2.2f, 2.2f, 0 }, { 24, 2.4f, 2.4f, 0 } }); Q[S_Steel].Box(Put(60, 0, -9), { 18, 11, 18 }, .92f); Q[S_EngineHot].Box(Put(60, 5.8f, -3), { 11, 1, 5 }); Q[S_EngineHot].Box(Put(60, -5.8f, -3), { 11, 1, 5 }); Rope(Q[S_Rust], { { 56, 3, 8 }, { 50, 4, 15 }, { 40, 4, 16 } }, 1.9f);
		Q[S_Steel].Prism(Along(69), 4, 6, 1.6f, 5.4f, 1.4f, 80); const auto Edge = [](float K) { const float P = K * 172; return P < 80 ? FV3{ 69 + P, 0, 7.6f } : P < 92 ? FV3{ 149 + 9 * std::sin((P - 80) / 12 * 3.14159f), 0, 7.6f * std::cos((P - 80) / 12 * 3.14159f) } : FV3{ 149 - (P - 92), 0, -7.6f }; };
		for (int I = 0; I < 30; ++I) { const FV3 At = Edge((float(I) + .5f) / 30), D = Unit(Edge((float(I) + .9f) / 30) - Edge((float(I) + .1f) / 30)); const float P = std::atan2(D.Z, D.X) * 57.29578f; ChainLink(Q[S_Dark], At, { P, 0, I % 2 ? 90.f : 0.f }, 3.6f, 2, .9f); if (I % 2) { const FV3 O = At + FV3{ -D.Z, 0, D.X } * 1.4f; Q[S_Shard].Tri(O - D * 2.4f, O + D * 2.4f, O + D * 3.4f + FV3{ -D.Z, 0, D.X } * 5, { 0, 1, 0 }); Q[S_Shard].Tri(O - D * 2.4f, O + D * 2.4f, O + D * 3.4f + FV3{ -D.Z, 0, D.X } * 5, { 0, -1, 0 }); } }
		return M;
	}

	// Asheladd, the Last Guest: dressed for a dinner that ended two hundred years ago. His hands are empty
	static FModel BuildAsheladd()
	{
		FModel M = Body(112, 5500, 1.06f);
		{
			FPart* B = Under(M).Parts;
			Shell(B[S_Night], Put(0, 0, 72), 16, { { 0, 11.6f, 13.6f, 0 }, { 12, 10.4f, 12.4f, 0 }, { 32, 14.6f, 18.6f, 0 }, { 46, 12.6f, 18, 0 }, { 56, 6.6f, 7.4f, 0 } }); Shell(B[S_Lining], Put(.8f, 0, 76), 10, { { 0, 11.4f, 9, 0 }, { 14, 11.6f, 9, 0 }, { 32, 14.4f, 9, 0 } }, -44, 44);
			for (int I = 0; I < 6; ++I) Rivet(B[S_Silver], { 13.4f + 2.4f * std::sin(float(I) * .4f), 0, 78 + float(I) * 5 }, 1.1f); for (int I = 0; I < 4; ++I) B[S_Bone].Sheet({ { 11.6f, -2, 124 - float(I) * 4 }, { 11.6f, 2, 124 - float(I) * 4 }, { 17 - float(I) * .5f, 4.4f - float(I) * .6f, 117 - float(I) * 4 }, { 17 - float(I) * .5f, -4.4f + float(I) * .6f, 117 - float(I) * 4 } }); B[S_Ruby].Gem({ 14, 0, 123 }, { 1.6f, 2.2f, 2.6f }, {});
			// The collar: black outside, blood inside, taller than his head
			for (int I = 0; I < 8; ++I) { const float A0 = ToRad(75 + float(I) * 26.25f), A1 = ToRad(75 + float(I + 1) * 26.25f); const auto P = [&](float A, float K, float In) { const float Up = 17 + 13 * std::fabs(std::sin(A)); return FV3{ -1 + std::cos(A) * (10 + K * 11 - In), std::sin(A) * (11 + K * 13 - In), 124 + K * Up }; }; B[S_Night].Face({ P(A0, 0, 0), P(A1, 0, 0), P(A1, 1, 0), P(A0, 1, 0) }, { std::cos((A0 + A1) * .5f), std::sin((A0 + A1) * .5f), 0 }); B[S_Lining].Face({ P(A0, 0, .7f), P(A1, 0, .7f), P(A1, 1, .7f), P(A0, 1, .7f) }, { -std::cos((A0 + A1) * .5f), -std::sin((A0 + A1) * .5f), 0 }); }
			for (float Side : { -1.f, 1.f }) { Shell(B[S_Night], Put(-1, Side * 19, 121, 0, 0, Side * -16), 10, { { -5, 9.6f, 9.6f, 0 }, { 1, 8.6f, 8.6f, 0 }, { 5, 3, 3, 0 } }); B[S_Silver].Gem({ 9, Side * 14, 121 }, { 1.4f, 2.8f, 2.8f }, {}); B[S_Night].Sheet({ { 12, Side * 9, 74 }, { 4, Side * 14, 74 }, { 0, Side * 18, 44 }, { 9, Side * 14, 48 } }); } Chain(B[S_Silver], { { 10, -14, 120 }, { 17, -6, 113 }, { 17, 6, 113 }, { 10, 14, 120 } }, 1.1f);
		}
		{
			FPart* Q = Node(M, ENode::Head, 0, { 1, 0, 138 }).Parts; Skull(Q[S_Moon], .97f, .8f); Nose(Q[S_Moon], 10, 8, .9f); for (float Side : { -1.f, 1.f }) { Q[S_Dark].Gem({ 9.6f, Side * 4, 11.8f }, { 1.6f, 2.5f, 1.5f }, {}); Q[S_RedEye].Gem({ 10.9f, Side * 4, 11.8f }, { .7f, 1, .8f }, {}); Q[S_HairDark].Box(Put(10, Side * 4.4f, 14.4f, 0, 0, Side * 12), { 1.6f, 4.6f, .9f }); Q[S_Bone].Prism(Put(10.6f, Side * 1.7f, 3.8f, 180), 4, .6f, .6f, .1f, .1f, 3); Q[S_Moon].Prism(Put(-1, Side * 9.6f, 10, 14, 0, Side * -34), 4, 2, .8f, .2f, .2f, 9); } Q[S_Banner].Box(Put(10.8f, 0, 3.6f), { 1, 4.4f, .8f });
			// Silver hair, combed straight back to a widow's peak
			Shell(Q[S_Silver], Put(-1.4f, 0, 15, 12), 12, { { -4, 11.6f, 10.6f, -1 }, { 5, 11.4f, 10.2f, 0 }, { 10, 7.6f, 7, -1 }, { 12, 2, 2, -2 } }, 40, 320); Q[S_Silver].Sheet({ { 9.6f, -8, 21 }, { 11.4f, 0, 17 }, { 9.6f, 8, 21 }, { 4, 6, 26 }, { 4, -6, 26 } });
		}
		for (int I = 0; I < 5; ++I) Rag(Node(M, ENode::Strip, 1, { -9, (float(I) - 2) * 3.6f, 14 }, I + 540, { -5, (float(I) - 2) * 8, 0 }).Parts[S_Silver], 5, 44 + 6 * Hash(float(I)), float(I) + 541);
		Legs(M, S_NoirDark, S_Dark, S_Dark, .86f, 7.6f); for (int I = 0; I < 2; ++I) LegOf(M, ENode::Shin, I).Parts[S_Silver].Box(Put(11, 0, -29, 14, I ? 7.f : -7.f), { 1.4f, 5, 4.4f });
		// The cape has two sides and he is careful which one you see
		Hang(M, S_Night, S_Night, 124, 14, 20, 11, 92, 268, 16, 124, 550, -4); Hang(M, S_Lining, S_Lining, 122, 11.4f, 17.4f, 9, 98, 262, 16, 114, 570, -5);
		for (int Hand : { 0, 2 }) { const int F = FreeArm(M, { 0, Hand ? 20.f : -20.f, 119 }, Hand, 29, 27, S_Night, S_Night, S_Moon, .86f); FPart* Q = M.Nodes[size_t(F)].Parts; Shell(Q[S_Bone], Put(0, 0, -29), 9, { { 0, 6, 6, 0 }, { 5, 4.6f, 4.6f, 0 } }); Shell(Q[S_Lining], Put(0, 0, -25), 9, { { 0, 6, 6, 0 }, { 6, 5.8f, 5.8f, 0 } }); for (int K = 0; K < 4; ++K) Q[S_Moon].Prism(Put(2.4f, (float(K) - 1.5f) * 1.7f, -36, 172), 4, .7f, .6f, .1f, .1f, 6); }
		{
			// His sister's sword. It keeps to her side of the hall
			FPart* Q = Node(M, ENode::Fly, 0, { -16, 38, 104 }, 0, { -76, 0, 0 }).Parts;
			Shell(Q[S_Lining], Along(-10), 7, { { 0, 1.4f, 1.4f, 0 }, { 17, 1.7f, 1.7f, 0 } }); Q[S_Silver].Gem({ -12, 0, 0 }, { 3.4f, 2.4f, 3.4f }, {}); Q[S_Ruby].Gem({ 10, 0, 0 }, { 3, 3, 3 }, {});
			for (float Side : { -1.f, 1.f }) for (int I = 0; I < 4; ++I) Q[S_Silver].Sheet({ { 8, 0, Side * 2 }, { 11 + float(I) * 2, 0, Side * (22 - float(I) * 4) }, { 13 + float(I) * 2.6f, 0, Side * (15 - float(I) * 3) }, { 12, 0, Side * 2 } });	// a guard like two wings
			Q[S_Silver].Prism(Along(12), 4, 3.8f, 1.3f, 3, 1.1f, 76); Q[S_Shard].Prism(Along(88), 4, 3, 1.1f, 0, 0, 24); for (float Side : { -1.f, 1.f }) Q[S_Shard].Prism(Put(14, 0, Side * 3.4f, -90), 4, .9f, .5f, .8f, .4f, 74); Q[S_Ruby].Prism(Along(14), 4, .8f, 1.6f, .4f, 1.3f, 58);
			Q[S_Lining].Sheet({ { -9, 0, -1 }, { -6, 0, -1 }, { -16, 3, -22 }, { -21, 1, -20 } });
		}
		return M;
	}

	// The Glass Cantor: ash that got hot enough to become something else
	static FModel BuildCantor()
	{
		FModel M = Body(134, 5700, .98f);
		{
			FPart* B = Under(M).Parts;
			Shell(B[S_Crystal], Put(0, 0, 74), 9, { { 0, 9.6f, 11.6f, 0 }, { 10, 7.4f, 9, 0 }, { 24, 10.6f, 13, 0 }, { 40, 10, 14, 0 }, { 50, 5, 6, 0 }, { 56, 4, 4, 0 } }); B[S_CrystalLit].Gem({ 4, 0, 104 }, { 5.4f, 3.4f, 9 }, {});	// the note, where a heart would be
			for (int I = 0; I < 7; ++I) { const float A = float(I) * 2.4f; Rope(B[S_CrystalLit], { { 10.6f, -2.f, 106 }, { 10.4f + std::cos(A), std::sin(A) * 6, 106 + std::cos(A) * 8 }, { 8.6f, std::sin(A) * 10.6f, 106 + std::cos(A) * 15 } }, .35f); }
			// A choir robe, worn off one shoulder, with sheet music for a hem
			Shell(B[S_Choir], Put(0, 0, 70), 14, { { 0, 13, 15, 0 }, { 14, 9.6f, 11.4f, 0 }, { 30, 12.6f, 15.6f, 0 } }, 34, 326); Shell(B[S_Choir], Put(0, 0, 116, 0, 0, 16), 12, { { 0, 12.4f, 17.4f, 0 }, { 6, 10.4f, 13, 0 } }, 60, 330); Shell(B[S_Gold], Put(0, 0, 82), 14, { { 0, 10.4f, 12.2f, 0 }, { 3, 10.2f, 12, 0 } });
			for (int I = 0; I < 9; ++I) { const float A = ToRad(-80 + float(I) * 20); const FV3 O{ std::cos(A), std::sin(A), 0 }, S{ -std::sin(A), std::cos(A), 0 }; const float L = 26 + 12 * std::fabs(std::sin(float(I) * 1.9f)); B[I % 2 ? S_Choir : S_Crystal].Sheet({ O * 13 - S * 3 + FV3{ 0, 0, 76 }, O * 13 + S * 3 + FV3{ 0, 0, 76 }, O * 22 + S * 5 + FV3{ 0, 0, 76 - L }, O * 22 - S * 5 + FV3{ 0, 0, 74 - L } }); }
			for (float Side : { -1.f, 1.f }) for (int I = 0; I < 3; ++I) B[S_Crystal].Prism(Put(-1 - float(I) * 3, Side * (14 + float(I)), 121, 20 + float(I) * 12, 0, Side * (-34 - float(I) * 12)), 4, 3, 2, .1f, .1f, 17 - float(I) * 3);
		}
		{
			FPart* Q = Node(M, ENode::Head, 0, { 1, 0, 137 }).Parts; Shell(Q[S_Crystal], Put(0, 0, -2), 9, { { 0, 4.6f, 4, 3 }, { 6, 8.8f, 7.4f, 1.2f }, { 15, 10.4f, 9.2f, 0 }, { 22, 9, 8, 0 }, { 26, 3, 3, 0 } }); Q[S_Crystal].Prism(Put(9.4f, 0, 8, -8), 4, 1.8f, 1.2f, .5f, .5f, 5, 45);
			for (float Side : { -1.f, 1.f }) Q[S_CrystalLit].Gem({ 9.4f, Side * 3.7f, 11.4f }, { .9f, 2.1f, .8f }, {}); Q[S_Dark].Gem({ 9.4f, 0, 3.8f }, { 1, 1.5f, 2.2f }, {});	// singing, always
			for (int I = 0; I < 15; ++I) { const float A = ToRad(75 + float(I) * 15), U = Hash(float(I) + 610); Q[I % 4 ? S_Crystal : S_CrystalLit].Prism(Put(std::cos(A) * 6 - 1, std::sin(A) * 6, 17 + 4 * U, 26 + 62 * U, A * 57.3f + 180), 4, 2.4f, 1.7f, .1f, .1f, 17 + 14 * U); }
			Shell(Q[S_CrystalLit], Put(0, 0, 9, 0, 0, 24), 9, { { 6, 10.7f, 9.5f, 0 }, { 6.5f, 10.7f, 9.5f, 0 } });
		}
		// Thirty-nine other voices, in thirteen pieces
		for (int I = 0; I < 13; ++I) { const float A = Tau * float(I) / 13; Node(M, ENode::Shard, 0, { -14 + 6 * std::cos(A * 2), std::cos(A) * 34, 118 + std::sin(A) * 30 }, I, { 20 * std::cos(A), 0, 90 - A * 57.3f }).Parts[I % 3 ? S_Crystal : S_CrystalLit].Gem({}, { 1.2f, 1.8f, 5 + 3 * Hash(float(I) + 3) }, {}); }
		Legs(M, S_Crystal, S_Crystal, S_Crystal, .74f, 7, .86f); Hang(M, S_Choir, S_Crystal, 80, 10, 12, 9, 80, 280, 9, 58, 590, -13);
		FreeArm(M, { 0, -16, 117 }, 0, 27, 25, S_Crystal, S_Crystal, S_Crystal, .64f);
		FPart* Q = M.Nodes[size_t(WeaponArm(M, { 3, 17, 117 }, 37, S_Choir, S_Crystal, S_Crystal, .68f))].Parts;
		// The tuning fork: it is always just about to sound
		Shell(Q[S_Silver], Along(8), 8, { { 0, 1.2f, 1.2f, 0 }, { 50, 1.8f, 1.8f, 0 }, { 56, 3, 3, 0 } }); Q[S_CrystalLit].Gem({ 6, 0, 0 }, { 4.4f, 2.6f, 2.6f }, {}); for (int I = 0; I < 6; ++I) { const float A0 = -1.5708f + 3.14159f * float(I) / 6, A1 = -1.5708f + 3.14159f * float(I + 1) / 6; Rope(Q[S_Silver], { { 72 - std::cos(A0) * 9, 0, std::sin(A0) * 9 }, { 72 - std::cos(A1) * 9, 0, std::sin(A1) * 9 } }, 2.2f); }
		for (float Side : { -1.f, 1.f }) { Q[S_Silver].Prism(Along(71, 0, Side * 9), 4, 2.6f, 2, 2.2f, 1.7f, 46); Q[S_Shard].Prism(Along(117, 0, Side * 9), 4, 2.2f, 1.7f, 0, 0, 17); Q[S_Shard].Prism(Along(74, 0, Side * 11.6f), 4, .7f, .7f, .6f, .6f, 42); }
		return M;
	}

	// Old Hundredweight: he pulled the ship that brought the bell, and never put down the end of the rope
	static FModel BuildHundredweight()
	{
		FModel M = Body(158, 5900, 1.14f);
		{
			FPart* B = Under(M).Parts;
			Shell(B[S_Sea], Put(0, 0, 62), 16, { { 0, 22, 25, 0 }, { 12, 24, 26, 2 }, { 28, 24, 28, 2 }, { 46, 22, 32, 0 }, { 58, 17, 27, 0 }, { 66, 10, 12, 0 } }); Shell(B[S_SeaDark], Put(0, 0, 28), 16, { { 0, 28, 31, -2 }, { 22, 25, 28, 0 }, { 40, 23, 26, 1 } }, 40, 320);
			for (float Side : { -1.f, 1.f }) { for (int I = 0; I < 5; ++I) B[S_Bell].Gem({ 25.6f - std::fabs(float(I) - 1.6f) * .9f, Side * 7, 68 + float(I) * 10 }, { 1.2f, 2.2f, 2.2f }, {}); B[S_SeaDark].Sheet({ { 13, Side * 8, 125 }, { 10, Side * 21, 122 }, { 21, Side * 19, 108 }, { 25, Side * 8, 112 } }); Shell(B[S_Sea], Put(0, Side * 28, 118, 0, 0, Side * -20), 10, { { -8, 13, 13, 0 }, { 0, 12, 12, 0 }, { 7, 5, 5, 0 } }); }
			// The harness: hawser over both shoulders, and chain wound round him until it became a belt
			for (float Side : { -1.f, 1.f }) { std::vector<FV3> R; for (int I = 0; I <= 7; ++I) { const float K = float(I) / 7; R.push_back({ -22 + 48 * std::sin(K * 2.4f), Side * (10 + 12 * std::sin(K * 3.1f)), 96 + 32 * std::sin(K * 3.14159f) }); } Rope(B[S_Straw], R, 3.4f); } { std::vector<FV3> R; for (int I = 0; I <= 16; ++I) { const float A = Tau * float(I) / 16; R.push_back({ std::cos(A) * 27 + 1, std::sin(A) * 29, 78 + 5 * std::sin(A) }); } Chain(B[S_Rust], R, 3); } Chain(B[S_Rust], { { 27, -6, 77 }, { 30, -10, 60 }, { 27, -13, 44 } }, 3);
			B[S_Steel].Box(Put(-26, 0, 88), { 9, 24, 24 }, .9f); for (int I = 0; I < 3; ++I) B[S_AshFire].Box(Put(-31, 0, 92 + float(I) * 6), { 1, 17, 1.6f });	// the hundredweight itself, and how full it is
		}
		{
			FPart* Q = Node(M, ENode::Head, 0, { 4, 0, 132 }).Parts; Skull(Q[S_Clay], 1.02f, 1.1f); Nose(Q[S_Clay], 11, 7.6f, 1.6f); Eyes(Q[S_Bone], Q[S_Dark], 10.8f, 4.4f, 12, 1.1f); for (float Side : { -1.f, 1.f }) { Q[S_Beard].Box(Put(11.4f, Side * 4.6f, 14, 0, 0, Side * -14), { 3, 7, 2.6f }, .7f); Q[S_Beard].Prism(Put(12.6f, Side * 1, 6.4f, 0, 0, Side * -112), 5, 2.4f, 2.2f, .4f, .4f, 13); }
			// The beard is plaited with net and has a small float in it
			Shell(Q[S_Beard], Put(3, 0, -28), 11, { { 0, 2, 3, 12 }, { 10, 7, 9, 9 }, { 22, 11, 12.4f, 4 }, { 32, 11.6f, 11.4f, 0 }, { 40, 11, 10.8f, -1.6f } }, -96, 96); for (int I = 0; I < 7; ++I) { const float Y = (float(I) - 3) * 3.4f; Q[S_Beard].Prism(Put(16 - std::fabs(Y) * .3f, Y, -14 + std::fabs(Y) * .5f, 176, 0, Y * .8f), 5, 2.6f, 2.2f, .5f, .5f, 17); } Q[S_Banner].Gem({ 18, 3, -23 }, { 3, 3, 3 }, {});
			Shell(Q[S_SeaDark], Put(-1, 0, 16, 6), 12, { { 0, 12.6f, 11.8f, 0 }, { 5, 12.8f, 12, 0 }, { 7, 14.4f, 13.6f, 0 }, { 11, 13, 12.4f, -1 }, { 13, 4, 4, -2 } }); Q[S_Dark].Sheet({ { 9, -9, 18 }, { 12, 0, 17.4f }, { 9, 9, 18 }, { 16, 7, 15.4f }, { 19, 0, 14.4f }, { 16, -7, 15.4f } }); Q[S_Bell].Gem({ 13, 0, 20 }, { 1, 2.4f, 2.4f }, {});
		}
		// Diving boots, because nobody told him to take them off
		Legs(M, S_SeaDark, S_Leather, S_Bell, 1.4f, 13, 1.06f); for (int I = 0; I < 2; ++I) { FPart* Q = LegOf(M, ENode::Shin, I).Parts; for (float Z : { -24.f, -14.f }) Shell(Q[S_Bark], Put(0, 0, Z), 9, { { 0, 9, 8.8f, -.4f }, { 3, 9.2f, 9, -.6f } }); }
		Hang(M, S_Sea, S_SeaDark, 70, 24, 27, 11, 70, 290, 17, 48, 610, -10);
		{ const int F = FreeArm(M, { 1, -32, 116 }, 0, 29, 28, S_Sea, S_Clay, S_Clay, 1.5f); FPart* Q = M.Nodes[size_t(F)].Parts; Shell(Q[S_SeaDark], Put(0, 0, -10), 9, { { 0, 10, 10, 0 }, { 7, 9.6f, 9.6f, 0 } }); Shell(Q[S_Rust], Put(0, 0, -26), 9, { { 0, 8.4f, 8.4f, 0 }, { 5, 8.8f, 8.8f, 0 } }); }
		FPart* Q = M.Nodes[size_t(WeaponArm(M, { 5, 33, 116 }, 44, S_Sea, S_Clay, S_Clay, 1.52f))].Parts;
		// The anchor, held by the ring end, still wearing three links
		Shell(Q[S_Rust], Along(20), 8, { { 0, 3.4f, 3.4f, 0 }, { 60, 4, 4, 0 }, { 122, 6, 5.4f, 0 }, { 130, 4, 4, 0 } }); ChainLink(Q[S_Rust], { 14, 0, 0 }, { 0, 0, 90 }, 8, 6, 1.7f); Chain(Q[S_Rust], { { 8, 0, 0 }, { 0, 0, -10 }, { -4, 0, -28 } }, 3); Q[S_Bark].Prism(Put(62, -28, 0, 0, 0, -90), 6, 3, 3, 3, 3, 56); for (float Side : { -1.f, 1.f }) Q[S_Rust].Gem({ 62, Side * 28, 0 }, { 4.6f, 4, 4.6f }, {});
		for (float Side : { -1.f, 1.f })
		{
			std::vector<FV3> R; for (int I = 0; I <= 6; ++I) { const float K = float(I) / 6; R.push_back({ 146 - 30 * K * K, 0, Side * 40 * std::sin(K * 1.45f) }); } Rope(Q[S_Rust], R, 4.4f);
			const FV3 T = R.back(); for (float Y : { -1.f, 1.f }) { Q[S_Shard].Tri(T + FV3{ -20, 0, Side * 5 }, T + FV3{ 8, Y * 9, Side * -4 }, T + FV3{ 8, 0, Side * 6 }, { 0, Y, Side }); Q[S_Shard].Tri(T + FV3{ -20, 0, Side * 5 }, T + FV3{ 8, Y * 9, Side * -4 }, T + FV3{ 6, 0, Side * -8 }, { 0, Y, -Side }); }
		}
		Q[S_Shard].Gem({ 150, 0, 0 }, { 8, 6, 7 }, {}); for (int I = 0; I < 6; ++I) Q[S_Bone].Gem({ 90 + float(I) * 7, (I % 2 ? 4.4f : -4.4f), 2 - float(I % 3) * 2 }, { 1.5f, 1.2f, 1.5f }, {});	// barnacles
		return M;
	}

	// Squirrel: a burned hood, a hull for a coat, and one hour missing from the clock on his tail
	static FModel BuildSquirrel()
	{
		FModel M = Body(108, 5300, .88f);
		{
			FPart* B = Under(M).Parts;
			Shell(B[S_Dark], Put(0, 0, 68), 14, { { 0, 12, 14, 0 }, { 14, 11.4f, 13.4f, 0 }, { 30, 13, 17, 0 }, { 44, 14, 20, 0 }, { 53, 9, 13, 0 }, { 58, 7, 8, 0 } }); Shell(B[S_Steel], Put(1.4f, 0, 92), 12, { { 0, 13, 15, 0 }, { 12, 15, 18, 0 }, { 24, 13, 18, 0 } }, -80, 80); Shell(B[S_Leather], Put(0, 0, 76), 14, { { 0, 13.4f, 15.4f, 0 }, { 5, 13, 15, 0 } }); B[S_Shard].Gem({ 16.4f, 0, 106 }, { 1.4f, 3.2f, 3.2f }, {});
			for (float Side : { -1.f, 1.f }) Shell(B[S_Steel], Put(0, Side * 21, 110, 0, 0, Side * 16), 10, { { 0, 9, 9, 0 }, { 6, 9.6f, 9.6f, 0 }, { 12, 6, 6, 0 } });
			// The tail, thick as a coat, up his back and over
			const FV3 T[] = { { -12, 0, 80 }, { -28, 0, 78 }, { -42, 0, 94 }, { -48, 0, 118 }, { -47, 0, 144 }, { -50, 0, 168 }, { -62, 0, 176 } };
			for (int I = 0; I < 6; ++I) { const FV3 D = T[I + 1] - T[I]; const float L = std::sqrt(Dot(D, D)), P = std::atan2(D.X, D.Z) * 57.29578f, R = 9 + 8 * std::sin(float(I + 1) * .5f); B[I % 2 ? S_FurDark : S_Fur].Prism({ T[I], { -P, 0, 0 }, 1 }, 9, R, R * 1.1f, R * 1.02f, R * 1.1f, L + 5); for (int K = 0; K < 8; ++K) { const float A = float(K) * .785f + float(I); B[S_FurDark].Prism({ T[I] + FV3{ std::sin(A) * R * .5f, std::cos(A) * R, 6 }, { -P, 0, -std::cos(A) * 34 }, 1 }, 4, 3.4f, 2.4f, .3f, .3f, 19); } }
			for (int I = 0; I < 11; ++I) { const float A = (float(I) + .5f) * .5236f; B[I % 3 ? S_Steel : S_Shard].Box(Put(-52 + std::cos(A) * 25, std::sin(A) * 25, 164, 0, A * 57.29578f), { 5, 2, 3 }); }
		}
		{
			FPart* Q = Node(M, ENode::Head, 0, { 1, 0, 128 }).Parts;
			Shell(Q[S_Fur], Put(0, 0, -2), 12, { { 0, 6, 6.4f, 0 }, { 7, 9.4f, 9, 1 }, { 15, 9, 8.8f, 0 }, { 22, 4, 4, -1 } }); Shell(Q[S_Hide], Put(9, 0, 2), 8, { { 0, 4, 4, 0 }, { 4, 5, 4.4f, 0 }, { 8, 3, 3, 0 } }); Q[S_Dark].Gem({ 14.2f, 0, 8 }, { 1.2f, 1.6f, 1.2f }, {}); Shell(Q[S_Dark], Put(-2, 0, -4), 12, { { 0, 11, 11.4f, 0 }, { 12, 12, 11.6f, 0 }, { 22, 9, 8.6f, 0 }, { 27, 2, 2, -2 } }, 48, 312);
			for (float Side : { -1.f, 1.f }) { Q[S_Shard].Gem({ 9.4f, Side * 4.6f, 12 }, { .8f, 1.6f, .7f }, {}); Q[S_FurDark].Prism(Put(-1, Side * 6.6f, 18, 0, 0, Side * -12), 4, 2.2f, 3.8f, .3f, .3f, 21, 45); }
		}
		Legs(M, S_Dark, S_Steel, S_Fur, 1.05f, 10, 1.06f, true); Hang(M, S_Dark, S_Leather, 110, 15, 20, 9, 110, 250, 15, 58, 720, -10);
		FreeArm(M, { 1, -21, 116 }, 0, 27, 26, S_Dark, S_Steel, S_Hide, 1.05f); FPart* Q = M.Nodes[size_t(WeaponArm(M, { 4, 22, 116 }, 40, S_Dark, S_Steel, S_Hide, 1.05f))].Parts;
		// The Nutcracker: walnut, with a jaw at the top shut on something that has not happened yet
		Q[S_Bark].Prism(Along(-34), 7, 2.4f, 2.4f, 3, 3, 122); for (float X : { -30.f, 16.f, 74.f }) Shell(Q[S_Steel], Along(X), 8, { { 0, 3.6f, 3.6f, 0 }, { 4, 3.6f, 3.6f, 0 } }); Q[S_Shard].Gem({ 104, 0, 0 }, { 11, 7, 7 }, {});
		for (float Side : { -1.f, 1.f }) { Rope(Q[S_Steel], { { 86, Side * 3, 0 }, { 94, Side * 11, 0 }, { 106, Side * 13, 0 }, { 118, Side * 5, 0 } }, 2.8f); for (int I = 0; I < 3; ++I) Q[S_Bone].Gem({ 96 + float(I) * 6, Side * 9.4f, 0 }, { 1.4f, 3, 1.4f }, {}); }
		return M;
	}

	FModel BuildCast(const std::string& Class)
	{
		static const struct { const char* Name; FModel (*Make)(); } All[] = { { "Squalaef", BuildSqualaef }, { "Ranger", BuildRanger }, { "Deprived", BuildDeprived }, { "Keeper", BuildKeeper }, { "Villain", BuildVillain }, { "Ape", BuildApe }, { "Oracle", BuildOracle }, { "Sovereign", BuildSovereign }, { "King", BuildKing },
			{ "Fourswarm", BuildFourswarm }, { "Manishe", BuildManishe }, { "Asheladd", BuildAsheladd }, { "Cantor", BuildCantor }, { "Hundredweight", BuildHundredweight }, { "Squirrel", BuildSquirrel } };
		for (const auto& One : All) if (Class == One.Name) return One.Make();
		// Two of the wardens are playable once beaten. They keep the bodies they fought you in, at a fighter's size
		if (Class == "Lamplighter") { FModel M = BuildVesna(); SplitKnees(M); return M; }
		if (Class == "Saint") { FModel M = BuildCorvane(); M.Tall = .66f; return M; }
		return {};
	}
