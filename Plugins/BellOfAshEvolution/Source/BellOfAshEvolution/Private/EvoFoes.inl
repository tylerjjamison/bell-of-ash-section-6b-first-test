// The people the bell called back wrong, their Jailer, and the ground between the first ember and his court.
// Included at the end of EvoScene.cpp, inside its namespace, after EvoCast.inl, whose pieces it shares.

	// ---------- Those who walk ----------
	// The Gravedigger: bent from a life of digging, with a sack over a face he no longer uses
	static FModel BuildDigger()
	{
		FModel M = Body(118, 5100);
		{
			FPart* B = Under(M).Parts;
			Shell(B[S_Rags], Put(-2, 0, 68), 13, { { 0, 16, 18, 0 }, { 16, 15, 17, 1 }, { 34, 18, 22, 2 }, { 48, 17, 22, 5 }, { 58, 9, 10, 8 } });
			Shell(B[S_RagsDark], Put(0, 0, 36), 13, { { 0, 25, 24, 0 }, { 18, 21, 21, 0 }, { 38, 17, 19, 0 } }, -200, 90);
			Shell(B[S_Leather], Put(1, 0, 52), 11, { { 0, 18, 17, 0 }, { 26, 16.6f, 17, 0 }, { 46, 17, 15, 1 } }, -60, 60);	// an apron, stiff with clay
			Shell(B[S_Leather], Put(-1, 0, 72), 12, { { 0, 17, 19, 0 }, { 5, 17.2f, 19.2f, 0 } }); B[S_FoeIron].Box(Put(16.6f, 0, 71), { 3, 7, 7 });
			Rope(B[S_Straw], { { 14, -15, 118 }, { 19, -3, 102 }, { 17, 8, 86 }, { 10, 17, 76 } }, 1.7f);
			for (int I = 0; I < 3; ++I) B[S_Bone].Prism(Put(12 - float(I) * 4, 18 + float(I), 60, 176, 0, 6), 4, 1.5f, 1.5f, .3f, .3f, 13 + 3 * float(I));	// pegs for the next grave
			for (float Side : { -1.f, 1.f }) Shell(B[S_Rags], Put(0, Side * 21, 116, 0, 0, Side * -26), 9, { { -5, 9.6f, 10, 0 }, { 3, 9, 9, 0 }, { 8, 3, 3, 0 } });
		}
		{
			FPart* Q = Node(M, ENode::Head, 0, { 7, 0, 131 }).Parts;
			Shell(Q[S_Cloth], Put(0, 0, -3), 11, { { 0, 6.6f, 7, 1 }, { 3, 9, 8.6f, 1 }, { 12, 11, 10.4f, 1 }, { 20, 9.6f, 9, 0 }, { 25, 3, 3, -1 } });	// the sack
			Rope(Q[S_Straw], { { 8.4f, -7, -1 }, { 10.4f, 0, -1.6f }, { 8.4f, 7, -1 } }, 1.1f);
			Q[S_Dark].Gem({ 11.6f, -4, 11 }, { 1.4f, 2.4f, 2 }, {}); Q[S_FoeEye].Gem({ 12.4f, -4, 11 }, { .7f, 1, .9f }, {}); Q[S_Dark].Gem({ 11.8f, 4.4f, 10 }, { 1.2f, 2, 1.6f }, {});
			Shell(Q[S_RagsDark], Put(0, 0, 18), 12, { { 0, 19, 18, 0 }, { 2, 18, 17, 0 }, { 3, 10.4f, 10, 0 }, { 12, 8.4f, 8, -1 }, { 14, 3, 3, -1 } });	// hat
		}
		Legs(M, S_RagsDark, S_Rags, S_LeatherDark, 1.05f); Hang(M, S_Rags, S_RagsDark, 74, 16, 18, 7, 90, 270, 11, 42, 510);
		FreeArm(M, { 2, -25, 115 }, 0, 29, 28, S_Rags, S_RagsDark, S_FoeSkin, 1.06f);
		FPart* Q = M.Nodes[size_t(WeaponArm(M, { 5, 25, 115 }, 39, S_Rags, S_RagsDark, S_FoeSkin, 1.06f))].Parts;
		Q[S_Bark].Prism(Along(-12), 6, 2.1f, 2.1f, 1.9f, 1.9f, 112); Q[S_Bark].Box(Put(-14, 0, 0), { 4, 15, 4 });
		Q[S_Shard].Box(Put(99, 0, -.8f, -90), { 2, 19, 6 }); Q[S_FoeIron].Box(Put(100, 0, 0, -90), { 2.2f, 21, 22 }, .92f); Q[S_FoeIron].Prism(Put(121, 0, 0, -90), 4, 1.2f, 15, .4f, 2, 15, 45); Q[S_FoeIron].Prism(Along(88), 6, 3, 3, 3.6f, 3.6f, 14);	// the spade
		return M;
	}
	// The Unburied: all elbows. It never had a grave, so nothing has worn off it but the skin
	static FModel BuildCrawler()
	{
		FModel M = Body(58, 5200);
		{
			FPart* B = Under(M).Parts;
			Shell(B[S_FoeSkin], Put(0, 0, 66), 11, { { 0, 11, 13, 0 }, { 12, 8, 9, 1 }, { 30, 12, 16, 1 }, { 46, 13, 19, 0 }, { 56, 7, 8, 1 } });
			for (int I = 0; I < 5; ++I) for (float Side : { -1.f, 1.f }) Rope(B[S_Bone], { { -9, Side * 4, 104 - float(I) * 6.5f }, { -2, Side * (17 - float(I)), 101 - float(I) * 6.5f }, { 12, Side * (11 - float(I)), 98 - float(I) * 6.5f }, { 14, Side * 2, 97 - float(I) * 6 } }, 1.3f);	// ribs
			for (int I = 0; I < 8; ++I) B[S_Bone].Gem({ -10 - std::sin(float(I) * .4f) * 3, 0, 70 + float(I) * 7 }, { 3.4f, 2.6f, 2.6f }, {});
			Shell(B[S_Cloth], Put(0, 0, 58), 11, { { 0, 14, 15, 0 }, { 14, 12.4f, 14, 0 } }, -150, 120); Hang(M, S_Cloth, S_RagsDark, 72, 11, 13, 6, 40, 320, 10, 34, 520);
			for (float Side : { -1.f, 1.f }) B[S_Bone].Gem({ 0, Side * 19, 117 }, { 5, 5, 4.4f }, {});
		}
		{
			FPart* Q = Node(M, ENode::Head, 0, { 5, 0, 130 }).Parts; Skull(Q[S_Bone], .92f, .8f); Q[S_FoeSkin].Gem({ -3, 0, 16 }, { 9, 9.4f, 6 }, {});
			for (float Side : { -1.f, 1.f }) { Q[S_Dark].Gem({ 9, Side * 4.2f, 10 }, { 2.4f, 2.8f, 2.8f }, {}); Q[S_RedEye].Gem({ 10.4f, Side * 4.2f, 10 }, { .9f, 1, 1 }, {}); }
			Q[S_Bone].Box(Put(6, 0, -9, -16), { 9, 9, 4 }, .8f); Q[S_Dark].Gem({ 7.6f, 0, -1 }, { 2.4f, 5, 3.4f }, {}); for (int I = 0; I < 6; ++I) Q[S_Bone].Prism(Put(10, (float(I) - 2.5f) * 1.7f, 0, 180), 3, .9f, .8f, .1f, .1f, 3.4f);
		}
		Legs(M, S_FoeSkin, S_FoeSkin, S_Bone, .74f, 9, 1.2f, true); for (int I = 0; I < 2; ++I) LegOf(M, ENode::Shin, I).Parts[S_Bone].Gem({ 3, 0, 0 }, { 5, 4.6f, 5 }, {});
		const int F = FreeArm(M, { 2, -21, 116 }, 0, 34, 34, S_FoeSkin, S_FoeSkin, S_Bone, .78f); for (int I = 0; I < 4; ++I) M.Nodes[size_t(F)].Parts[S_Bone].Prism(Put(3, (float(I) - 1.5f) * 2.3f, -45, 168), 4, 1, 1, .1f, .1f, 13);
		FPart* Q = M.Nodes[size_t(WeaponArm(M, { 4, 21, 116 }, 50, S_FoeSkin, S_FoeSkin, S_Bone, .78f))].Parts; for (int I = 0; I < 4; ++I) { Q[S_Bone].Prism(Put(54, (float(I) - 1.5f) * 2.6f, 0, -100), 4, 1.3f, 1.2f, .7f, .7f, 9); Q[S_Shard].Prism(Put(62, (float(I) - 1.5f) * 3.2f, 1.4f, -122), 4, 1.1f, .9f, .1f, .1f, 13); }
		return M;
	}
	static void Halberd(FPart* Q, float Long)
	{
		Q[S_Bark].Prism(Along(-46), 6, 2.2f, 2.2f, 2, 2, Long); const float E = Long - 46;
		Q[S_FoeIron].Prism(Along(E - 26), 6, 3.2f, 3.2f, 3.6f, 3.6f, 27); Q[S_Shard].Prism(Along(E), 4, 1.4f, 5, .2f, .3f, 34, 0); Q[S_Bronze].Box(Put(E - 4, 0, 0, -90), { 8, 9, 5 });
		Q[S_FoeIron].Face({ { E - 24, 1, -3 }, { E - 32, 1, -23 }, { E - 14, 1, -28 }, { E + 2, 1, -20 }, { E - 4, 1, -3 } }, { 0, 1, 0 }); Q[S_FoeIron].Face({ { E - 24, -1, -3 }, { E - 32, -1, -23 }, { E - 14, -1, -28 }, { E + 2, -1, -20 }, { E - 4, -1, -3 } }, { 0, -1, 0 }); Q[S_Shard].Prism(Put(E - 15, 0, 4, 0), 4, 5, 1, .3f, .2f, 17);
	}
	// The Last Watch, and their captain, who is broader, crowned with bells and carries no shield he would admit to needing
	static FModel BuildWatch(bool bCaptain)
	{
		FModel M = Body(bCaptain ? 168.f : 150.f, bCaptain ? 5400.f : 5300.f); const int Plate = bCaptain ? S_Bronze : S_Steel, Trim = bCaptain ? S_Gold : S_Bronze;
		{
			FPart* B = Under(M).Parts;
			Shell(B[S_Mail], Put(0, 0, 66), 13, { { 0, 17, 19, 0 }, { 14, 15, 17, 0 }, { 34, 17, 22, 0 }, { 50, 14, 21, 0 }, { 58, 8, 9, 0 } });
			Shell(B[Plate], Put(1, 0, 84), 12, { { 0, 16.4f, 18.6f, 0 }, { 14, 19.6f, 23, 0 }, { 28, 18, 23, 0 }, { 37, 11, 14, 0 } }); Shell(B[Trim], Put(1, 0, 83), 12, { { 0, 17.4f, 19.6f, 0 }, { 3, 17.4f, 19.6f, 0 } });
			B[Trim].Prism(Put(20, 0, 100, 84), 8, 5, 5, 6.4f, 6.4f, 2); B[S_Dark].Box(Put(21.6f, 0, 97), { 1, 1.4f, 7 });
			Shell(B[S_FoeCloth], Put(0, 0, 34), 13, { { 0, 23, 23, 0 }, { 20, 20, 21, 0 }, { 36, 17.6f, 19.8f, 0 } }, -34, 34); Shell(B[S_Leather], Put(0, 0, 70), 13, { { 0, 18, 20, 0 }, { 6, 18.2f, 20.2f, 0 } });
			for (float Side : { -1.f, 1.f }) { Pauldron(B[Plate], B[Trim], { 0, Side * 25, 119 }, Side, bCaptain ? 14.f : 12.f, 3, 20); for (int I = 0; I < 2; ++I) Shell(B[Plate], Put(1, Side * 13, 50 + float(I) * 9, 0, Side * 38), 7, { { 0, 9, 11, 0 }, { 11, 8, 10, 0 } }, -60, 60); }
			if (bCaptain) for (int I = 0; I < 7; ++I) { const float A = ToRad(-78 + float(I) * 26); Shell(B[S_Bell], Put(std::cos(A) * 19, std::sin(A) * 22, 59), 8, { { 0, 4.2f, 4.2f, 0 }, { 2, 3, 3, 0 }, { 7, 2.2f, 2.2f, 0 }, { 9, .6f, .6f, 0 } }); }
		}
		{
			FPart* Q = Node(M, ENode::Head, 0, { 1, 0, 134 }).Parts;
			Shell(Q[Plate], Put(0, 0, -4), 12, { { 0, 10.4f, 9.6f, 1 }, { 8, 12, 11, 1 }, { 18, 12, 11, 0 }, { 26, 7.6f, 7, -1 }, { 30, 1, 1, -1 } }); Q[S_Dark].Box(Put(12.6f, 0, 10), { 2, 15, 3 }); Q[Trim].Box(Put(13, 0, -2, -4), { 2, 2.4f, 27 }, .7f);
			for (float Side : { -1.f, 1.f }) Q[S_FoeEye].Gem({ 13.4f, Side * 4.4f, 11.4f }, { .6f, 1.8f, .8f }, {});
			if (bCaptain) { for (int I = 0; I < 9; ++I) { const float A = Tau * float(I) / 9; Q[S_Gold].Prism(Put(std::cos(A) * 11, std::sin(A) * 10, 16, 0, A * 57.3f, 0), 4, 2.6f, 1, .3f, .2f, I % 2 ? 11.f : 17.f); } Shell(Q[S_Gold], Put(0, 0, 14), 12, { { 0, 12.8f, 11.8f, 0 }, { 3.4f, 12.8f, 11.8f, 0 } }); }
			else { Q[S_FoeCloth].Prism(Put(-3, 0, 24, 22), 4, 5, 1.6f, 9, 1, 13); Q[S_FoeCloth].Prism(Put(-9, 0, 33, 78), 4, 9, 1.4f, 3, .8f, 22); }
		}
		Legs(M, S_Mail, Plate, S_FoeIron, bCaptain ? 1.16f : 1.06f, 9.6f); for (int I = 0; I < 2; ++I) LegOf(M, ENode::Shin, I).Parts[Trim].Gem({ 6, 0, 0 }, { 3.6f, 5.4f, 5.4f }, {});
		Hang(M, S_FoeCloth, S_Banner, 126, 15, 19, bCaptain ? 7 : 5, 135, 225, 14, bCaptain ? 96.f : 74.f, 530); Hang(M, S_FoeCloth, S_RagsDark, 70, 17, 19, 6, 80, 280, 11, 34, 540);
		const int F = FreeArm(M, { 1, -27, 116 }, 0, 29, 27, S_Mail, Plate, S_FoeIron, 1.08f);
		if (!bCaptain)
		{
			// The gate's own door, cut down until one man could hold it
			FPart* Q = M.Nodes[size_t(F)].Parts; const FPlace W{ { 9, 0, -20 }, { 0, 0, 0 }, 1 };
			for (int I = 0; I < 4; ++I) Q[I % 2 ? S_Leather : S_LeatherDark].Box({ W.Apply({ 0, (float(I) - 1.5f) * 13, -44 }), { 0, (float(I) - 1.5f) * -5, 0 }, 1 }, { 4, 12.6f, I == 0 || I == 3 ? 78.f : 90.f });
			for (float Z : { -34.f, -2.f, 30.f }) Q[S_FoeIron].Box({ W.Apply({ 2.4f, 0, Z }), {}, 1 }, { 3.4f, 54, 6 }); Q[S_Bronze].Gem(W.Apply({ 5, 0, 4 }), { 5, 11, 11 }, {}); Q[S_Dark].Box({ W.Apply({ 9, 0, 0 }), {}, 1 }, { 1.4f, 2, 8 });
		}
		else Shell(M.Nodes[size_t(F)].Parts[S_Bronze], Put(0, 0, -25), 8, { { 0, 7, 7, 0 }, { 20, 8.4f, 8, 0 } });
		FPart* Q = M.Nodes[size_t(WeaponArm(M, { 4, 27, 116 }, 40, S_Mail, Plate, S_FoeIron, 1.08f))].Parts; Halberd(Q, bCaptain ? 178.f : 160.f);
		if (bCaptain) { Q[S_Gold].Prism(Along(92), 8, 3.6f, 3.6f, 3.6f, 3.6f, 3); for (float Side : { -1.f, 1.f }) Shell(Q[S_Bell], Put(108, Side * 5, -8), 7, { { 0, 3.4f, 3.4f, 0 }, { 5, 2, 2, 0 }, { 7, .5f, .5f, 0 } }); }
		return M;
	}
	// The Lantern-Bearer: a hood, a pole, and a light held up so that everyone can be found
	static FModel BuildLanternist()
	{
		FModel M = Body(120, 5500);
		{
			FPart* B = Under(M).Parts;
			Shell(B[S_Robe], Put(0, 0, 14), 14, { { 0, 27, 27, 0 }, { 24, 22, 23, 0 }, { 56, 15, 17, 0 }, { 86, 16, 21, 0 }, { 100, 14, 20, 1 }, { 111, 8, 9, 2 } }); Shell(B[S_RobeTrim], Put(0, 0, 12), 14, { { 0, 28, 28, 0 }, { 5, 27, 27, 0 } });
			B[S_RobeTrim].Box(Put(17, 0, 28, 8), { 2.4f, 12, 66 }, .7f); Rope(B[S_Gold], { { 14, -12, 118 }, { 19, 0, 98 }, { 14, 12, 118 } }, 1.1f); B[S_Gold].Gem({ 19.6f, 0, 95 }, { 1.6f, 4, 5 }, {});
			for (int I = 0; I < 5; ++I) { const float A = ToRad(-70 + float(I) * 35); B[S_Wax].Prism(Put(std::cos(A) * 17, std::sin(A) * 19, 62), 6, 2.4f, 2.4f, 2, 2, 9 + 4 * Hash(float(I))); }
		}
		{
			FPart* Q = Node(M, ENode::Head, 0, { 3, 0, 134 }).Parts; Skull(Q[S_Dark], .9f); Shell(Q[S_Robe], Put(-1, 0, -8), 12, { { 0, 14, 14, 1 }, { 10, 14.6f, 13.6f, 1 }, { 22, 13, 12, 0 }, { 32, 6, 6, -4 }, { 40, 1, 1, -9 } }, 52, 308);
			for (float Side : { -1.f, 1.f }) Q[S_FoeEye].Gem({ 9.4f, Side * 3.8f, 10 }, { .8f, 1.2f, 1.2f }, {}); Shell(Q[S_RobeTrim], Put(-1, 0, -8), 12, { { 0, 15, 15, 1 }, { 5, 15, 14.6f, 1 } }, 52, 308);
		}
		Legs(M, S_Robe, S_RobeTrim, S_LeatherDark, .9f, 8); Hang(M, S_Robe, S_RobeTrim, 112, 14, 18, 6, 110, 250, 13, 88, 560);
		FreeArm(M, { 1, -22, 114 }, 0, 28, 27, S_Robe, S_RobeTrim, S_Bone, .94f);
		FPart* Q = M.Nodes[size_t(WeaponArm(M, { 3, 22, 114 }, 38, S_Robe, S_RobeTrim, S_Bone, .94f))].Parts; Q[S_Bark].Prism(Along(-52), 6, 2, 2, 1.7f, 1.7f, 156); Rope(Q[S_FoeIron], { { 103, 0, 0 }, { 114, 0, 5 }, { 120, 0, 0 } }, 1.2f);
		// The lamp hangs from the end of the pole
		const FV3 L{ 120, 0, -8 }; Q[S_FoeIron].Prism({ L + FV3{ 0, 0, -4 }, {}, 1 }, 6, 12, 12, 2, 2, 11); Q[S_FoeIron].Prism({ L + FV3{ 0, 0, -36 }, {}, 1 }, 6, 11, 11, 11, 11, 4); for (int I = 0; I < 6; ++I) Q[S_FoeIron].Prism({ L + FV3{ 0, 0, -32 } + Rotate({ 0, float(I) * 60, 0 }, { 9.6f, 0, 0 }), {}, 1 }, 4, .9f, .9f, .9f, .9f, 29); Q[S_Flame].Gem(L + FV3{ 0, 0, -18 }, { 5, 5, 9 }, {}); Q[S_FlameCore].Gem(L + FV3{ 0, 0, -19 }, { 3, 3, 5.6f }, {});
		return M;
	}
	// The Forgotten Jailer: dark plate, a spiked crown and a spiked halo, a red cape, and every key but one
	static FModel BuildJailer()
	{
		FModel M = Body(212, 5600, 1.92f);
		{
			FPart* B = Under(M).Parts;
			Shell(B[S_FoeIron], Put(0, 0, 66), 14, { { 0, 18, 20, 0 }, { 14, 16, 18.6f, 0 }, { 32, 21, 26, 0 }, { 48, 17, 24, 0 }, { 58, 9, 10, 0 } }); Shell(B[S_Dark], Put(1, 0, 88), 12, { { 0, 18, 20, 0 }, { 12, 22.4f, 26, 0 }, { 26, 20, 25.6f, 0 }, { 34, 12, 15, 0 } }, -78, 78);
			for (int I = 0; I < 4; ++I) Shell(B[I % 2 ? S_FoeIron : S_Dark], Put(1, 0, 68 + float(I) * 5), 12, { { 0, 18.8f - float(I) * .4f, 20.8f, 0 }, { 5.6f, 18 - float(I) * .4f, 20, 0 } }, -88, 88);
			Shell(B[S_Gold], Put(1, 0, 87), 12, { { 0, 18.8f, 21, 0 }, { 2, 19, 21.4f, 0 } }, -80, 80); B[S_Gold].Prism(Put(23, 0, 106, 82), 8, 6, 6, 3, 3, 3); for (int I = 0; I < 8; ++I) B[S_Gold].Prism(Put(23.4f, std::sin(Tau * float(I) / 8) * 6, 106 + std::cos(Tau * float(I) / 8) * 6, 0, 0, -float(I) * 45), 4, .8f, 1.6f, .1f, .1f, 8);
			Shell(B[S_FoeIron], Put(0, 0, 40), 14, { { 0, 25, 27, 0 }, { 18, 22, 24, 0 }, { 32, 19, 21.6f, 0 } }, -52, 52); Shell(B[S_Leather], Put(0, 0, 70), 14, { { 0, 20, 22, 0 }, { 7, 20, 22, 0 } });
			for (float Side : { -1.f, 1.f })
			{
				Pauldron(B[S_Dark], B[S_Gold], { 0, Side * 28, 121 }, Side, 17, 4, 24); for (int I = 0; I < 3; ++I) B[S_FoeIron].Prism(Put(float(I - 1) * 9, Side * 33, 128, 0, 0, Side * -(24 + 8 * float(I))), 4, 2.6f, 2.6f, .2f, .2f, 20 - 3 * std::fabs(float(I - 1)));
			}
			// The chain and the keys at the hip
			Chain(B[S_Steel], { { 18, 14, 74 }, { 24, 22, 60 }, { 14, 27, 54 }, { 0, 26, 62 }, { -12, 22, 74 } }, 2.4f); B[S_Gold].Ring({ 20, 25, 52 }, 4.4f, 5.6f, 0, Tau, 12);
			for (int I = 0; I < 5; ++I) { const FPlace K = Put(17 + float(I) * 1.9f, 27 - std::fabs(float(I) - 2) * .7f, 54, 180, 0, (float(I) - 2) * 9); B[I % 2 ? S_Gold : S_Bronze].Box(K, { 1.4f, 1.8f, 19 + 2 * float(I % 3) }); B[I % 2 ? S_Gold : S_Bronze].Box({ K.Apply({ 0, 2.6f, 15 }), K.Turn, 1 }, { 1.4f, 4.4f, 2 }); B[I % 2 ? S_Gold : S_Bronze].Box({ K.Apply({ 0, 2, 11 }), K.Turn, 1 }, { 1.4f, 3.4f, 1.6f }); }
		}
		{
			FPart* Q = Node(M, ENode::Head, 0, { 2, 0, 136 }).Parts;
			Shell(Q[S_FoeIron], Put(0, 0, -5), 12, { { 0, 9.6f, 9, 1.4f }, { 8, 12, 10.6f, 1.4f }, { 19, 12, 10.8f, 0 }, { 28, 8, 7, -1 }, { 31, 2, 2, -1 } }); Q[S_Dark].Box(Put(12.8f, 0, 8), { 2, 16, 4 }); Q[S_FoeIron].Box(Put(13.4f, 0, -4, -6), { 2.4f, 2.6f, 25 }, .6f);
			for (float Side : { -1.f, 1.f }) Q[S_FoeEye].Gem({ 13.8f, Side * 4.6f, 10 }, { .7f, 2.2f, 1 }, {}); for (int I = 0; I < 6; ++I) Q[S_Dark].Box(Put(12.6f, (float(I) - 2.5f) * 2.4f, -2), { 1.4f, .9f, 7 });
			Shell(Q[S_Gold], Put(0, 0, 14), 12, { { 0, 13, 11.8f, 0 }, { 4, 13.4f, 12.2f, 0 } }); for (int I = 0; I < 11; ++I) { const float A = Tau * float(I) / 11; Q[S_Gold].Prism(Put(std::cos(A) * 12.4f, std::sin(A) * 11.2f, 17, -8 * std::cos(A), 0, 8 * std::sin(A)), 4, 2.4f, 1.4f, .2f, .2f, I % 2 ? 13.f : 21.f); }
			const int H = int(M.Nodes.size()) - 1; FPart* R = Node(M, ENode::Halo, H, { -15, 0, 15 }).Parts;
			for (int I = 0; I < 28; ++I) { const float A = Tau * float(I) / 28; R[S_Gold].Box({ { 0, std::sin(A) * 27, std::cos(A) * 27 }, { 0, 0, -A * 57.29578f }, 1 }, { 2.4f, 6.6f, 3.2f }); if (I % 2 == 0) R[S_Gold].Prism({ { 0, std::sin(A) * 30, std::cos(A) * 30 }, { 0, 0, -A * 57.29578f }, 1 }, 4, 1.4f, 2.4f, .1f, .1f, I % 4 ? 9.f : 17.f); }
		}
		Legs(M, S_FoeIron, S_Dark, S_FoeIron, 1.24f, 11); for (int I = 0; I < 2; ++I) { FPart* Q = LegOf(M, ENode::Shin, I).Parts; Q[S_Gold].Gem({ 8, 0, 0 }, { 3, 5, 6 }, {}); Q[S_FoeIron].Prism(Put(9, 0, 2, -40), 4, 2, 2, .2f, .2f, 13); }
		// The cape, with the sun he was sworn to
		Hang(M, S_Cape, S_Banner, 128, 17, 24, 9, 112, 248, 17, 116, 570, -5); Hang(M, S_Cape, S_Banner, 124, 20, 22, 5, 145, 215, 16, 104, 590, -3); Hang(M, S_Banner, S_Cape, 72, 21, 23, 5, -24, 24, 9, 40, 600, 4);
		{ FPart& B = Under(M).Parts[S_Gold]; B.Prism(Put(-24, 0, 108, -84), 12, 9, 9, 9, 9, 2); for (int I = 0; I < 12; ++I) { const float A = Tau * float(I) / 12; B.Prism({ { -25, std::sin(A) * 9.6f, 108 + std::cos(A) * 9.6f }, { 0, 0, -A * 57.29578f }, 1 }, 4, .8f, 1.7f, .1f, .1f, I % 2 ? 7.f : 12.f); } }
		{ const int F = FreeArm(M, { 1, -30, 118 }, 0, 29, 27, S_Dark, S_FoeIron, S_FoeIron, 1.2f); Shell(M.Nodes[size_t(F)].Parts[S_FoeIron], Put(0, 0, -26), 8, { { 0, 7.4f, 7.4f, 0 }, { 16, 9.4f, 9, 0 }, { 22, 6, 6, 0 } }); Chain(M.Nodes[size_t(F)].Parts[S_Steel], { { 0, 6, -24 }, { 4, 9, -44 }, { 0, 7, -66 } }, 2.2f); }
		FPart* Q = M.Nodes[size_t(WeaponArm(M, { 4, 30, 118 }, 41, S_Dark, S_FoeIron, S_FoeIron, 1.2f))].Parts;
		// A long serrated sword. The teeth are cut like a key's
		Q[S_Leather].Prism(Along(26), 6, 2.4f, 2.4f, 2.4f, 2.4f, 34); Q[S_Gold].Gem({ 24, 0, 0 }, { 4, 4, 4 }, {}); Q[S_Gold].Box(Put(58, 0, 0, -90), { 5, 34, 5 }); for (float Side : { -1.f, 1.f }) Q[S_Gold].Prism(Put(60, Side * 17, 0, -90, 0, 0), 4, 2, 3, .2f, .2f, 12);
		Q[S_Steel].Box(Put(62, 0, 0, -90), { 2.6f, 13, 128 }, .72f); Q[S_Dark].Box(Put(64, 0, 0, -90), { 3.4f, 3.6f, 104 }, .6f); Q[S_Steel].Prism(Put(190, 0, 0, -90), 4, 1, 6.6f, .1f, .2f, 22, 45);
		for (int I = 0; I < 10; ++I) for (float Side : { -1.f, 1.f }) { const float X = 70 + float(I) * 12, H = I % 3 == 1 ? 7.f : 4.6f; Q[S_Shard].Face({ { X, Side * 5.8f, .8f }, { X + 7, Side * (5.8f + H), .2f }, { X + 10, Side * 5.6f, .8f } }, { 0, 0, 1 }); Q[S_Shard].Face({ { X, Side * 5.8f, -.8f }, { X + 7, Side * (5.8f + H), -.2f }, { X + 10, Side * 5.6f, -.8f } }, { 0, 0, -1 }); }
		return M;
	}
	FModel BuildFoe(const std::string& Name) { if (Name == "Rival" || Name == "Elder" || Name == "Oru") { FModel M = BuildHero(Name == "Rival" ? "Squirrel" : Name == "Elder" ? "Shrimp" : "Manishe"); M.Tall *= Name == "Rival" ? 1.12f : Name == "Elder" ? 1.4f : 1.1f; return M; } return Name == "Crawler" ? BuildCrawler() : Name == "Watch" ? BuildWatch(false) : Name == "Captain" ? BuildWatch(true) : Name == "Lantern" ? BuildLanternist() : Name == "Jailer" ? BuildJailer() : BuildDigger(); }

	// ---------- The ground ----------
	static bool Starts(const std::string& A, const char* B) { return A.rfind(B, 0) == 0; }
	static void Cross(FPart& Stone, FPart& Gold, const FPlace& W, float S)
	{
		Stone.Box(W, { 13 * S, 17 * S, 92 * S }, .84f); Stone.Box({ W.Apply({ 0, 0, 58 * S }), W.Turn, 1 }, { 12 * S, 58 * S, 14 * S }); Gold.Box({ W.Apply({ 0, 0, 63 * S }), W.Turn, 1 }, { 14 * S, 40 * S, 4 * S }); Gold.Box({ W.Apply({ 0, 0, 30 * S }), W.Turn, 1 }, { 14.4f * S, 4.4f * S, 54 * S }, .9f);
	}
	static void Tomb(FPart* P, float X, float Y, float R, float Q)
	{
		const float H = Hash(Q), Yaw = 180 + 34 * (Hash(Q + 1) - .5f), Tip = 12 * (Hash(Q + 2) - .5f), S = R / 26; const FPlace W = Put(X - 4 * S, Y, -6, Tip, Yaw, 9 * (Hash(Q + 3) - .5f));
		P[S_Bark].Prism(Put(X + 34 * S, Y, -4, 0, Yaw), 8, 58 * S, 27 * S, 40 * S, 17 * S, 13);	// the mound
		if (H < .42f) Cross(P[S_StoneLight], P[S_Gold], W, 1.05f * S);
		else if (H < .8f)	// a pointed slab with a gold cross let into it
		{
			P[S_Stone].Box(W, { 15 * S, 50 * S, 66 * S }, .97f); P[S_Stone].Prism({ W.Apply({ 0, 0, 65 * S }), W.Turn, 1 }, 4, 9 * S, 34 * S, 5 * S, 2 * S, 26 * S, 45); P[S_StoneDark].Box({ W.Apply({ 0, 0, 0 }), W.Turn, 1 }, { 25 * S, 62 * S, 12 * S });
			P[S_Gold].Box({ W.Apply({ 8 * S, 0, 24 * S }), W.Turn, 1 }, { 1.6f, 4 * S, 40 * S }); P[S_Gold].Box({ W.Apply({ 8 * S, 0, 49 * S }), W.Turn, 1 }, { 1.6f, 22 * S, 4 * S });
		}
		else	// a raised chest, its lid pushed aside from inside
		{
			P[S_Stone].Box(Put(X, Y, -4, 0, Yaw), { 46 * S, 48 * S, 46 }); P[S_StoneLight].Box(Put(X + 5, Y + 8, 43, 5, Yaw + 14), { 54 * S, 56 * S, 9 }); P[S_Dark].Box(Put(X, Y, 42, 0, Yaw), { 38 * S, 40 * S, 1.5f }); P[S_Gold].Box(Put(X + 5, Y + 8, 52, 5, Yaw + 14), { 40 * S, 4, 1.4f }); P[S_Gold].Box(Put(X + 5, Y + 8, 52, 5, Yaw + 14), { 4, 30 * S, 1.4f });
		}
		if (Hash(Q + 5) > .72f) Candles(P, { X + 32 * S, Y + 17 * (H - .5f), 3 }, Q, 3);
	}
	FWorld BuildWorld(const std::vector<FYard>& Yards, const std::vector<FMark>& Marks)
	{
		FWorld O; FModel& M = O.Model; const auto Inside = [&](float X, float Y, size_t But) { for (size_t I = 0; I < Yards.size(); ++I) if (I != But && X > Yards[I].X0 && X < Yards[I].X1 && Y > Yards[I].Y0 && Y < Yards[I].Y1) return true; return false; };
		for (size_t N = 0; N < Yards.size(); ++N)
		{
			const FYard& A = Yards[N]; FPart* P = Node(M, ENode::Fixed, -1, {}).Parts; if (A.Name == "Door") continue;	// the passage belongs to the court
			const bool bEarth = A.Name == "Graves" || A.Name == "WestGraves", bBridge = A.Name == "Bridge", bSquare = A.Name == "Square", bTall = bSquare || A.Name == "Lane" || A.Name == "Shortcut" || A.Name == "Arch", bLanding = A.Name == "Landing";
			const float Wide = A.X1 - A.X0, Deep = A.Y1 - A.Y0;
			// The floor: trodden earth between broken slabs, or worn paving
			const float Slab = bEarth ? 118.f : 104.f; const int Nx = std::max(1, int(Wide / Slab + .5f)), Ny = std::max(1, int(Deep / Slab + .5f)); const float Sx = Wide / float(Nx), Sy = Deep / float(Ny);
			P[bEarth ? S_RagsDark : S_Dark].Box(Put((A.X0 + A.X1) * .5f, (A.Y0 + A.Y1) * .5f, bEarth ? -61.f : -63.f), { Wide + 40, Deep + 40, 58 });
			for (int I = 0; I < Nx; ++I) for (int J = 0; J < Ny; ++J)
			{
				const float X = A.X0 + (float(I) + .5f) * Sx, Y = A.Y0 + (float(J) + .5f) * Sy, Q = float(I * 53 + J * 17) + float(N) * 900, H = Hash(Q); if (Inside(X, Y, N) && N > 0) { bool bEarlier = false; for (size_t K = 0; K < N; ++K) bEarlier |= X > Yards[K].X0 && X < Yards[K].X1 && Y > Yards[K].Y0 && Y < Yards[K].Y1 && Yards[K].Name != "Door"; if (bEarlier) continue; }
				if (bEarth)
				{
					const float Mid = std::fabs(Y - (A.Name == "Graves" ? 60.f : -1960.f)); const bool bPath = Mid < 90;
					if (bPath ? H > .12f : H > .8f) P[H > .6f ? S_Stone : S_StoneDark].Face({ { X - Sx * .46f, Y - Sy * .44f, -1.2f - 2 * H }, { X + Sx * .45f, Y - Sy * .47f, -.6f }, { X + Sx * .47f, Y + Sy * .43f, -2 }, { X - Sx * .42f, Y + Sy * .47f, -.8f } }, { 0, 0, 1 });
					else if (H < .3f) P[S_Bark].Prism(Put(X + 30 * H, Y - 40 * H, -9, 0, H * 900), 7, 62, 48, 34, 24, 11);	// ash and earth heaped up
					else if (H < .42f) for (int K = 0; K < 5; ++K) { const float Z = Q + float(K); P[S_FieldDark].Sheet({ { X + 50 * (Hash(Z) - .5f), Y + 50 * (Hash(Z + 1) - .5f), -3 }, { X + 50 * (Hash(Z) - .5f) + 5, Y + 50 * (Hash(Z + 1) - .5f) + 4, -3 }, { X + 50 * (Hash(Z) - .5f) + 14 * (Hash(Z + 2) - .5f), Y + 50 * (Hash(Z + 1) - .5f), 20 + 22 * Hash(Z + 3) } }); }
				}
				else P[H < .16f ? S_StoneLight : H < .84f ? S_Stone : S_StoneDark].Face({ { X - Sx * .5f + 1.4f, Y - Sy * .5f + 1.4f, -1.6f * H }, { X + Sx * .5f - 1.4f, Y - Sy * .5f + 1.4f, -1.6f * H }, { X + Sx * .5f - 1.4f, Y + Sy * .5f - 1.4f, -1.6f * H }, { X - Sx * .5f + 1.4f, Y + Sy * .5f - 1.4f, -1.6f * H } }, { 0, 0, 1 });
			}
			// Walls stand wherever nothing leads on. Each side is cut into bays
			for (int Side = 0; Side < 4; ++Side)
			{
				const bool bX = Side < 2; const float From = bX ? A.Y0 : A.X0, Long = bX ? Deep : Wide, Bay = bSquare ? 200.f : 170.f; const int Bays = std::max(1, int(Long / Bay + .5f)); const float L = Long / float(Bays), Yaw = Side == 0 ? 180.f : Side == 1 ? 0.f : Side == 2 ? -90.f : 90.f;
				for (int I = 0; I < Bays; ++I)
				{
					// A bay is cut again where only a part of it stands open
					const int Cuts = 8; int Start = -1;
					for (int C = 0; C <= Cuts; ++C)
					{
						const float T = From + (float(I) + (float(C) + .5f) / Cuts) * L, Px = bX ? (Side ? A.X1 + 14 : A.X0 - 14) : T, Py = bX ? T : (Side == 3 ? A.Y1 + 14 : A.Y0 - 14);
						const bool bWall = C < Cuts && !Inside(Px, Py, N); if (bWall && Start < 0) Start = C; if (bWall || Start < 0) continue;
						const float W0 = float(C - Start) / Cuts * L, Mid = From + (float(I) + float(Start + C) * .5f / Cuts) * L, Q = float(I) * 7.7f + float(Side) * 131 + float(N) * 57, H = Hash(Q); const bool bFull = C - Start == Cuts; Start = -1;
						const FPlace W{ { bX ? (Side ? A.X1 : A.X0) : Mid, bX ? Mid : (Side == 3 ? A.Y1 : A.Y0), 0 }, { 0, Yaw, 0 }, 1 }; const auto In = [&](float X, float Y, float Z) { return FPlace{ W.Apply({ X, Y, Z }), W.Turn, 1 }; };	// X goes out through the wall
						if (bTall)
						{
							const float High = bSquare ? 560 + 130 * H : 400 + 40 * H;
							P[S_Stone].Box(In(26, 0, -40), { 46, W0 + 1, High + 40 }); P[S_StoneDark].Box(In(3, 0, -6), { 16, W0, 34 }); P[S_StoneLight].Box(In(4, 0, High - 70), { 14, W0, 14 });
							if (bFull)
							{
								P[S_StoneLight].Box(In(4, L * .5f, 0), { 34, 40, High - 40 }); P[S_Gold].Box(In(2, L * .5f, High - 84), { 38, 46, 8 }); P[S_StoneLight].Prism(In(4, L * .5f, High - 40), 4, 26, 30, 3, 3, 86, 45);
								if (bSquare)	// tall blind windows, a few still lit from inside
								{
									Arch(P[S_StoneLight], In(4, 0, 0), L - 74, 330, 120, 15, 16, -1, 2); const bool bLit = Hash(Q + 9) > .58f; const float Y = (L - 100) * .5f; P[bLit ? S_Window : S_EclipseDisc].Face({ W.Apply({ 1.5f, -Y, 120 }), W.Apply({ 1.5f, Y, 120 }), W.Apply({ 1.5f, Y, 330 }), W.Apply({ 1.5f, 0, 426 }), W.Apply({ 1.5f, -Y, 330 }) }, Rotate(W.Turn, { -1, 0, 0 }));
									P[S_StoneDark].Box(In(-1, 0, 118), { 8, 7, 300 }); for (float Z : { 170.f, 230.f, 290.f }) P[S_StoneDark].Box(In(-1, 0, Z), { 7, L - 96, 6 }); P[S_StoneLight].Box(In(-3, 0, 106), { 24, L - 70, 13 });
								}
								if (bSquare ? I % 3 == 1 : I % 2 == 0) { const FV3 Lit = W.Apply({ -40, bSquare ? L * .5f : 0.f, 186 }); P[S_FoeIron].Box({ W.Apply({ -16, bSquare ? L * .5f : 0.f, 172 }), W.Turn, 1 }, { 54, 8, 8 }); P[S_FoeIron].Prism({ Lit + FV3{ 0, 0, -20 }, W.Turn, 1 }, 8, 10, 10, 24, 24, 22); P[S_Gold].Prism({ Lit, W.Turn, 1 }, 8, 25, 25, 25, 25, 5); O.Torches.push_back(Lit + FV3{ 0, 0, 6 }); }
								if (bSquare && I % 3 == 0) { P[S_Banner].Sheet({ W.Apply({ -4, L * .5f - 30, High - 110 }), W.Apply({ -4, L * .5f + 30, High - 110 }), W.Apply({ -8, L * .5f + 28, 210 }), W.Apply({ -9, L * .5f, 176 }), W.Apply({ -8, L * .5f - 28, 206 }) }); P[S_Gold].Sheet({ W.Apply({ -11, L * .5f - 13, 300 }), W.Apply({ -11, L * .5f, 330 }), W.Apply({ -11, L * .5f + 13, 300 }), W.Apply({ -11, L * .5f, 268 }) }); }
							}
							for (int K = 0; K < 3; ++K) if (Hash(Q + float(K) * 3) > .35f) P[K % 2 ? S_Stone : S_StoneDark].Box(In(26, (float(K) - 1) * W0 * .32f, High), { 42, W0 * .3f, 18 + 46 * Hash(Q + float(K)) }, .93f);
						}
						else if (bBridge || bLanding)
						{
							// A parapet you can see over, and nothing under it
							P[S_Stone].Box(In(19, 0, -30), { 36, W0 + 1, 92 }); P[S_StoneLight].Box(In(19, 0, 62), { 46, W0 + 1, 11 });
							if (bFull) { P[S_StoneLight].Box(In(19, L * .5f, -120), { 54, 46, 218 }); P[S_StoneLight].Prism(In(19, L * .5f, 98), 4, 38, 34, 4, 4, 34, 45); if (I % 2 == 0) { const FV3 Lit = W.Apply({ 19, L * .5f, 138 }); P[S_FoeIron].Prism({ Lit + FV3{ 0, 0, -14 }, W.Turn, 1 }, 8, 8, 8, 22, 22, 22); O.Torches.push_back(Lit + FV3{ 0, 0, 8 }); } else if (bBridge) { P[S_FoeIron].Prism(In(19, L * .5f, 128), 5, 2.4f, 2.4f, 1.6f, 1.6f, 70); P[S_Banner].Sheet({ W.Apply({ 19, L * .5f, 196 }), W.Apply({ 19, L * .5f, 138 }), W.Apply({ 34, L * .5f + 44, 150 }), W.Apply({ 24, L * .5f + 52, 186 }) }); } }
						}
						else
						{
							// What is left of the churchyard wall, with iron on top
							const float High = 74 + 62 * H; P[H > .5f ? S_Stone : S_StoneDark].Box(In(24, 0, -30), { 40, W0 + 1, High + 30 }, .97f); P[S_StoneLight].Box(In(24, 0, High), { 48, W0 * (.7f + .3f * H), 9 });
							if (bFull) { P[S_StoneLight].Box(In(24, L * .5f, -30), { 52, 48, 210 }); P[S_StoneLight].Prism(In(24, L * .5f, 180), 4, 40, 38, 3, 3, 38, 45); if (H > .55f) Cross(P[S_StoneLight], P[S_Gold], { W.Apply({ 24, L * .5f, 200 }), { 0, Yaw, 0 }, 1 }, .55f); }
							const int Bars = std::max(1, int(W0 / 19)); for (int K = 0; K < Bars; ++K) { const float Y = (float(K) + .5f) / float(Bars) * W0 - W0 * .5f; if (Hash(Q + float(K)) < .2f) continue; const FPlace B{ W.Apply({ 24, Y, High }), { 7 * (Hash(Q + float(K) + 2) - .5f), Yaw, 7 * (Hash(Q + float(K) + 4) - .5f) }, 1 }; P[S_FoeIron].Prism(B, 4, 1.7f, 1.7f, 1.7f, 1.7f, 78); P[S_FoeIron].Prism({ B.Apply({ 0, 0, 78 }), B.Turn, 1 }, 4, 3.4f, 1.6f, .1f, .1f, 13); }
							if (bFull) for (float Z : { 18.f, 60.f }) P[S_FoeIron].Box(In(24, 0, High + Z), { 3, W0, 4 });
							// Beyond it the graves go on, and so do the dead trees
							if (bFull && I % 2 == 0) { const FV3 Far = W.Apply({ 250 + 240 * H, 70 * (H - .5f), -20 }); if (!Inside(Far.X, Far.Y, N) && H > .3f) Tree(P[S_Bark], { Far, { 6 * H, H * 700, 0 }, 1 }, 210 + 90 * H, 3, Q); const FV3 G = W.Apply({ 130 + 90 * H, 60, -10 }); if (!Inside(G.X, G.Y, N)) Tomb(P, G.X, G.Y, 26, Q + 77); }
							if (bFull) { const FV3 G = W.Apply({ 420, 0, -70 }); if (!Inside(G.X, G.Y, N)) P[S_Shadow].Prism({ G, W.Turn, 1 }, 9, 560, 260, 260, 110, 110 + 60 * H); }
						}
					}
				}
			}
			if (bBridge) for (int I = 0; I < 4; ++I)	// piers going down into the dark, and the arches between them
			{
				const float X = A.X0 + 420 + float(I) * 480; if (X > A.X1 - 60) break; P[S_StoneDark].Box(Put(X, (A.Y0 + A.Y1) * .5f, -1500), { 150, Deep + 110, 1440 }, .86f); P[S_Stone].Box(Put(X, (A.Y0 + A.Y1) * .5f, -140), { 176, Deep + 130, 90 });
				Arch(P[S_Stone], Put(X, A.Y0 - 60, 0), Deep + 200, 210, 300, 34, 60, -1, 2); for (float Side : { -1.f, 1.f }) P[S_Stone].Box(Put(X, (A.Y0 + A.Y1) * .5f + Side * (Deep * .5f + 60), -40), { 66, 66, 260 }, .92f);
			}
			if (A.Name == "Arch") for (float Y : { A.Y0 + 60, A.Y1 - 60 }) { const float X = (A.X0 + A.X1) * .5f; Arch(P[S_StoneLight], Put(X, Y, 0, 0, 90), Wide - 34, 230, 150, 34, 70, -1, 2); Arch(P[S_Gold], Put(X, Y, 0, 0, 90), Wide - 46, 230, 144, 7, 80, -1, 2); }
			if (A.Name == "Lane" || A.Name == "Shortcut") for (int I = 0; I < 3; ++I) { const float X = A.X0 + Wide * (.2f + .3f * float(I)); Arch(P[S_StoneLight], Put(X, (A.Y0 + A.Y1) * .5f, 0), Deep - 20, 250, 150, 30, 50, -1, 2); }
		}
		Node(M, ENode::Fixed, -1, {}); const size_t Ground = M.Nodes.size() - 1;
		for (size_t I = 0; I < Marks.size(); ++I)
		{
			const FMark& K = Marks[I]; const float Q = float(I) * 3.7f + 5; FPart* P = M.Nodes[Ground].Parts;
			if (Starts(K.Kind, "Tomb")) Tomb(P, K.X, K.Y, K.R, Q);
			else if (Starts(K.Kind, "Tree")) { Tree(P[S_Bark], Put(K.X, K.Y, -12, 5, Q * 90), 260, 4, Q); for (int R = 0; R < 5; ++R) P[S_Bark].Prism(Put(K.X, K.Y, 8, 78, float(R) * 72 + Q), 5, 11, 9, 2, 2, 66); }
			else if (Starts(K.Kind, "Pillar")) { P[S_StoneDark].Prism(Put(K.X, K.Y, -10), 8, K.R * 1.15f, K.R * 1.15f, K.R, K.R, 44); P[S_Stone].Prism(Put(K.X, K.Y, 30), 8, K.R * .78f, K.R * .78f, K.R * .7f, K.R * .7f, 270 + 170 * Hash(Q)); P[S_Gold].Prism(Put(K.X, K.Y, 118), 8, K.R * .86f, K.R * .86f, K.R * .86f, K.R * .86f, 7); for (int R = 0; R < 3; ++R) P[S_Stone].Box(Put(K.X + 70 * std::cos(Q + float(R) * 2), K.Y + 70 * std::sin(Q + float(R) * 2), -4, 14 * Hash(Q + float(R)), Q * 40 + float(R) * 50), { 26, 20, 15 }); }
			else if (Starts(K.Kind, "Orders") || Starts(K.Kind, "Marks"))
			{
				P[S_StoneDark].Box(Put(K.X - 26, K.Y, -6), { 44, 104, 24 }); const FPlace W = Put(K.X - 26, K.Y, 16, 0, 0); P[S_StoneLight].Box(W, { 18, 78, 132 }, .96f); P[S_StoneLight].Prism({ W.Apply({ 0, 0, 131 }), W.Turn, 1 }, 4, 11, 54, 4, 4, 38, 45);
				for (int R = 0; R < 7; ++R) P[S_Gold].Box(Put(K.X - 16.4f, K.Y - 5 * Hash(Q + float(R)), 48 + float(R) * 12), { 1.4f, 46 - 18 * Hash(Q + float(R) * 3), 3 }); Candles(P, { K.X + 6, K.Y - 40, 8 }, Q, 5); Candles(P, { K.X + 6, K.Y + 42, 8 }, Q + 4, 4);
			}
			else if (Starts(K.Kind, "Box"))
			{
				// Badly buried: turned earth, a lead box, a clock face for a lid with one hour gone
				for (int R = 0; R < 9; ++R) P[S_RagsDark].Prism(Put(K.X + 62 * std::cos(float(R) * .7f), K.Y + 70 * std::sin(float(R) * .7f), -8, 8 * Hash(Q + float(R)), float(R) * 40), 6, 40, 34, 10, 9, 14 + 14 * Hash(Q + float(R))); const FPlace B0 = Put(K.X, K.Y, -6, 7, 18, 4);
				P[S_FoeIron].Box(B0, { 78, 104, 34 }, .94f); P[S_StoneDark].Box({ B0.Apply({ 0, 0, 34 }), B0.Turn, 1 }, { 86, 112, 8 }); P[S_Gold].Prism({ B0.Apply({ 0, 0, 42 }), B0.Turn, 1 }, 18, 37, 37, 36, 36, 2); P[S_Dark].Prism({ B0.Apply({ 0, 0, 43 }), B0.Turn, 1 }, 18, 33, 33, 33, 33, 2);
				for (int R = 0; R < 11; ++R) { const float A = (float(R) + .5f) * .5236f; P[S_Gold].Box({ B0.Apply({ std::cos(A) * 27, std::sin(A) * 27, 45 }), B0.Turn, 1 }, { 4, 4, 2 }); } P[S_Gold].Box({ B0.Apply({ 9, 0, 46 }), B0.Turn, 1 }, { 20, 2.6f, 1.6f });
			}
			else if (Starts(K.Kind, "Ember"))
			{
				const FV3 E{ K.X, K.Y, 0 }; O.Embers.push_back(E); if (Inside(K.X, K.Y, Yards.size()) && K.X > -1700) continue;	// the last one is in the passage already
				for (int R = 0; R < 9; ++R) P[R % 2 ? S_StoneDark : S_StoneLight].Box({ E + Rotate({ 0, float(R) * 40, 0 }, { 58, 0, -4 }), { 0, float(R) * 40, 0 }, 1 }, { 24, 34, 18.f + 10 * Hash(float(R)) }, .8f);
				P[S_Shadow].Prism({ E + FV3{ 0, 0, -4 }, {}, 1 }, 9, 50, 50, 26, 26, 14); P[S_FoeIron].Prism({ E + FV3{ 0, 0, 4 }, { 8, 30, 0 }, 1 }, 4, 6, 1.6f, 7, 1.8f, 104, 45); P[S_Gold].Box({ E + FV3{ -13, -7, 106 }, { 8, 30, 0 }, 1 }, { 38, 7, 6 }); P[S_Dark].Prism({ E + FV3{ -14, -8, 112 }, { 8, 30, 0 }, 1 }, 5, 3, 3, 3, 3, 26);
			}
			else if (Starts(K.Kind, "BellPost"))
			{
				// The great bell hangs between four legs of black oak
				P[S_StoneDark].Prism(Put(K.X, K.Y, -10), 8, K.R * 1.5f, K.R * 1.5f, K.R * 1.4f, K.R * 1.4f, 20); P[S_StoneLight].Prism(Put(K.X, K.Y, 9), 8, K.R * 1.32f, K.R * 1.32f, K.R * 1.26f, K.R * 1.26f, 14);
				for (int R = 0; R < 4; ++R) { const float Dg = 45 + float(R) * 90; const FV3 F = Rotate({ 0, Dg, 0 }, { K.R * 1.06f, 0, 20 }); P[S_Bark].Box({ FV3{ K.X, K.Y, 0 } + F, { 9, Dg, 0 }, 1 }, { 22, 22, 440 }, .82f); }
				P[S_Bark].Box(Put(K.X, K.Y, 420), { 34, K.R * 2.1f, 30 }); P[S_Bark].Box(Put(K.X, K.Y, 420), { K.R * 1.7f, 26, 26 }); P[S_Gold].Prism(Put(K.X, K.Y, 450), 4, 30, 30, 3, 3, 76, 45);
				FPart* B = Node(M, ENode::Gate, -1, { K.X, K.Y, 418 }, 1).Parts; const auto Ring = [&](FPart& F, float Z, float R0, float R1, float H) { F.Prism(Put(0, 0, Z), 16, R0, R0, R1, R1, H); };
				Ring(B[S_Bark], -34, 9, 9, 34); Ring(B[S_Bell], -64, 62, 26, 32); Ring(B[S_Bell], -176, 82, 62, 112); Ring(B[S_Bell], -226, 112, 82, 50); Ring(B[S_Gold], -234, 116, 116, 9); Ring(B[S_Gold], -120, 75, 73, 7); Ring(B[S_Gold], -72, 66, 65, 6); Ring(B[S_Dark], -233, 100, 100, 2); B[S_FoeIron].Prism(Put(0, 0, -262), 8, 5, 5, 4, 4, 60); B[S_FoeIron].Gem({ 0, 0, -262 }, { 17, 17, 20 }, {});
			}
			else if (Starts(K.Kind, "Gate"))
			{
				Arch(P[S_StoneLight], Put(K.X, K.Y, 0), 300, 260, 160, 44, 90, -1, 2); for (float Side : { -1.f, 1.f }) P[S_StoneLight].Box(Put(K.X, K.Y + Side * 170, -6), { 96, 44, 270 }); P[S_Gold].Box(Put(K.X, K.Y, 400), { 100, 40, 20 });
				FPart* G = Node(M, ENode::Gate, -1, { K.X, K.Y, 0 }, 0).Parts; for (int R = 0; R < 11; ++R) { const float Y = (float(R) - 5) * 28; G[S_FoeIron].Box(Put(0, Y, 12), { 7, 7, 330 }); G[S_FoeIron].Prism(Put(0, Y, 12, 180), 4, 6, 6, .3f, .3f, 16); } for (float Z : { 60.f, 150.f, 240.f }) G[S_FoeIron].Box(Put(0, 0, Z), { 11, 300, 10 }); G[S_Gold].Prism(Put(-7, 0, 156, 90), 8, 22, 22, 22, 22, 3);
			}
		}
		return O;
	}
