// The world between the ember and the warden: ordinary enemies, embers, the bell, and the weapon arts. Part of BoaRules.cpp.
// Each enemy is a small FBoss with its own strikes. While one acts, or while you strike at one, it stands in for B.
namespace Boa
{
	const FArea* FSim::AreaNow() const { const FArea* Best = nullptr; for (const FArea& A : C.Map.Areas) if (P.X >= A.X0 && P.X <= A.X1 && P.Y >= A.Y0 && P.Y <= A.Y1) { Best = &A; break; } return Best; }
	int FSim::EmberNear() const
	{
		if (P.State == EPlayer::Dead || (B.bActive && B.bAlive)) return -1;
		for (size_t I = 0; I < C.Map.Embers.size(); ++I) if (Kept(C.Map.Embers[I]) && Len(P.X - C.Map.Embers[I].X, P.Y - C.Map.Embers[I].Y) < 90) return int(I);
		return -1;
	}
	int FSim::NoteNear() const { for (size_t I = 0; I < C.Map.Notes.size(); ++I) if (Len(P.X - C.Map.Notes[I].X, P.Y - C.Map.Notes[I].Y) < 72) return int(I); return -1; }
	EUse FSim::Use()
	{
		if (!C.Map.bOn) return Rest() ? EUse::Ember : EUse::None;
		if (P.State == EPlayer::Dead) return EUse::None;
		if (Rest()) { Owed(); Say(EEvent::Lit, C.Map.Embers[size_t(J.Ember)].X, C.Map.Embers[size_t(J.Ember)].Y); return EUse::Ember; }
		if (BellNear())
		{
			J.bBell = true; ++Points; Say(EEvent::Bell, C.Map.Bell.X, C.Map.Bell.Y, 0, true); PlaceFoes(true); return EUse::Bell;
		}
		if (const ETale N = TaleNow(); N != ETale::None && N != ETale::Betrayal)
		{
			const int I = int(N) - int(ETale::Paper1); if (I >= 0 && I < 3) { J.Deeds |= D_Paper1 << I; J.Essence += int(C.T.TalePaid); Say(EEvent::Essence, P.X, P.Y); }
			return EUse::Tale;
		}
		if (const int I = LampNear(); I >= 0) { J.Deeds |= D_Lamp1 << I; J.Essence += int(C.T.TalePaid); if ((J.Deeds & D_Lamps) == D_Lamps && B.bAlive && !B.bActive) B.HP = B.HPShown = B.MaxHP * C.T.OruTold; Say(EEvent::Lit, C.Map.Lamps[size_t(I)].X, C.Map.Lamps[size_t(I)].Y); return EUse::Lamp; }
		return NoteNear() >= 0 ? EUse::Note : EUse::None;
	}
	// ---------- From place to place ----------
	int FSim::DeedOf() const { return C.Foe == EFoe::Jailer ? D_Open : C.Foe == EFoe::Vesna ? D_Vesna : C.Foe == EFoe::Corvane ? D_Corvane : C.Foe == EFoe::Oracle ? D_Glutton : D_Ossric; }
	bool FSim::Leads(const FDoor& O) const { return O.Needs == 0 || (O.Needs == 1 ? Opened() : O.Needs == 2 ? Beaten() : WardensDown() >= 3); }
	int FSim::DoorNear(double Reach) const { for (size_t I = 0; I < C.Map.Doors.size(); ++I) if (Len(P.X - C.Map.Doors[I].X, P.Y - C.Map.Doors[I].Y) < Reach) return int(I); return -1; }
	std::vector<int> FSim::CrowdNow() const
	{
		std::vector<int> Out;
		for (size_t K = 0; K < C.Foes.size(); ++K)
		{
			const FFoeKind& F = C.Foes[K]; int Here = F.Manner == EManner::Waits && C.Map.Zone == 0; for (const FSpawn& W : C.Map.Spawns) Here += W.Kind == int(K);
			const int Most = F.Manner == EManner::Waits || F.Health > 250 ? 1 : F.Manner == EManner::Lies ? 4 : F.Manner == EManner::Lantern ? 2 : 3;
			for (int I = 0; I < std::min(Here, Most) && Out.size() < 16; ++I) Out.push_back(int(K));
		}
		return Out;
	}
	int FSim::LampNear() const { for (size_t I = 0; I < C.Map.Lamps.size() && I < 3; ++I) if (!(J.Deeds & (D_Lamp1 << I)) && Len(P.X - C.Map.Lamps[I].X, P.Y - C.Map.Lamps[I].Y) < 80) return int(I); return -1; }
	void FSim::Arrive(int From)
	{
		for (const FDoor& O : C.Map.Doors) if (O.To == From && Leads(O))
		{
			P.X = O.X + std::cos(O.Face) * 95; P.Y = O.Y + std::sin(O.Face) * 95; P.Face = O.Face; return;
		}
	}
	// ---------- The people of the road ----------
	ETale FSim::TaleNow() const
	{
		if (!C.Map.bOn || P.State == EPlayer::Dead || (B.bActive && B.bAlive)) return ETale::None;
		for (const FBoss& F : Foes) if (F.Kind >= 0 && F.bAlive && F.bActive && (KindOf(F).Manner == EManner::Waits || Len(F.X - P.X, F.Y - P.Y) < 300)) return ETale::None;	// not while someone is swinging at you
		const bool bOwed = (J.Deeds & D_Papers) == D_Papers && !(J.Deeds & D_OruDone); if (bOwed && !Met("Oru")) for (const FArea& A : C.Map.Areas) if ((A.Name == "Landing" && P.X > A.X0 + 60 && P.X < A.X1 && std::fabs(P.Y - Room.Y) < 160) || (A.Name == "Door" && P.X > A.X0 && P.X < A.X1 - 160 && std::fabs(P.Y - Room.Y) < 70)) return ETale::Betrayal;
		for (const FBoss& F : Foes) if (F.Kind >= 0 && F.bAlive && KindOf(F).Manner == EManner::Waits && Len(F.X - P.X, F.Y - P.Y) < 95) return KindOf(F).Name == "Oru" ? ETale::Oru : ETale::Elder;
		for (size_t I = 0; I < C.Map.Tales.size() && I < 4; ++I)
		{
			const bool bThere = I < 3 ? !(J.Deeds & (D_Paper1 << I | D_OruDone)) : !(J.Deeds & D_RivalDone) && !Met("Rival");
			if (bThere && Len(P.X - C.Map.Tales[I].X, P.Y - C.Map.Tales[I].Y) < 72) return ETale(int(ETale::Paper1) + int(I));
		}
		return ETale::None;
	}
	bool FSim::Answer(EAnswer To)
	{
		const auto Fight = [&](const char* Name, double X, double Y)
		{
			for (FBoss& F : Foes) if (F.Kind >= 0 && F.bAlive && KindOf(F).Name == Name) { F.bActive = true; F.Called = 1; F.T = 0; F.Wait = 1; LockOn = int(&F - &Foes[0]); bLock = true; return true; }
			for (size_t K = 0; K < C.Foes.size(); ++K) if (C.Foes[K].Name == Name)
			{
				FSpawn W; W.Kind = int(K); W.X = X; W.Y = Y; W.Face = std::atan2(P.Y - Y, P.X - X); FBoss F = MadeOf(W, 0); F.bActive = true; F.Called = 1; F.Wait = 1; Foes.push_back(F); LockOn = int(Foes.size()) - 1; bLock = true; return true;
			}
			return false;
		};
		const auto Gone = [&](const char* Name) { for (FBoss& F : Foes) if (F.Kind >= 0 && KindOf(F).Name == Name) { F.bAlive = false; F.State = EBoss::Dead; F.T = 9; } };
		switch (To)
		{
		case EAnswer::Met: J.Deeds |= D_Met; return true;
		case EAnswer::FightElder: return TaleNow() == ETale::Elder && Fight("Elder", 0, 0);
		case EAnswer::LeaveElder: if (TaleNow() != ETale::Elder) return false; J.Deeds |= D_ElderDone; J.Essence += int(C.T.TalePaid * 2); Gone("Elder"); return true;
		case EAnswer::OpenBox: return TaleNow() == ETale::Box && Fight("Rival", C.Map.Tales[3].X, C.Map.Tales[3].Y);
		case EAnswer::FightOru: return TaleNow() == ETale::Betrayal ? Fight("Oru", P.X + 130, Room.Y) : TaleNow() == ETale::Oru && Fight("Oru", 0, 0);
		case EAnswer::PayOru: if (TaleNow() != ETale::Betrayal || J.Essence < int(C.T.OruPrice)) return false; J.Essence -= int(C.T.OruPrice); J.Deeds |= D_OruDone; return true;
		case EAnswer::SpareOru: if (!(J.Deeds & D_OruDone)) return false; J.Deeds |= D_OruSpared; if (B.bAlive && !B.bActive) B.HP = B.HPShown = B.MaxHP * C.T.OruTold; return true;
		}
		return false;
	}
	// Those who wait are only there while there is something left to say
	bool FSim::Wanted(const FSpawn& W) const
	{
		const FFoeKind& K = C.Foes[size_t(W.Kind)]; if (K.Manner != EManner::Waits) return true;
		return K.Name == "Elder" ? C.bTide && !(J.Deeds & D_ElderDone) : K.Name == "Oru" && !(J.Deeds & D_OruDone) && (J.Deeds & D_Papers) != D_Papers;
	}
	FBoss FSim::MadeOf(const FSpawn& W, int I)
	{
		const FFoeKind& K = C.Foes[size_t(W.Kind)]; FBoss F; F.Kind = W.Kind; F.Spawn = I; F.X = F.HomeX = W.X; F.Y = F.HomeY = W.Y; F.Face = F.HomeFace = W.Face; F.Radius = K.Radius;
		F.HP = F.MaxHP = F.HPShown = K.Health * C.T.FoeHealth * std::sqrt(C.Level.EnemyHealth); F.Wait = K.Manner == EManner::Waits ? .5 : .3 + .4 * Rand(); return F;
	}
	bool FSim::LevelUp(int Stat)
	{
		if (!C.Map.bOn || P.State == EPlayer::Dead || EmberNear() < 0 || Stat < 0 || Stat > 6 || J.Essence < J.Cost()) return false;
		J.Essence -= J.Cost(); ++J.Up[Stat]; double* const Raised[] = { &C.Vigor, &C.Endurance, &C.Strength, &C.Intelligence, &C.Luck, &C.Faith, &C.Still }; *Raised[Stat] += 1;
		P.HP = P.HPShown = MaxHP(); P.Stamina = MaxStamina(); Say(EEvent::Level, P.X, P.Y, 0, true); return true;
	}
	void FSim::Resume(const FJourney& From)
	{
		J = From; C.Vigor += J.Up[0]; C.Endurance += J.Up[1]; C.Strength += J.Up[2]; C.Intelligence += J.Up[3]; C.Luck += J.Up[4]; C.Faith += J.Up[5]; C.Still += J.Up[6]; if (J.Ember < 0 || (J.Zone == C.Map.Zone && size_t(J.Ember) >= C.Map.Embers.size())) J.Ember = 0;
		// Each warden who falls leaves the bell to lean on those who are left
		if (C.Map.Zone > 1) { const int N = WardensDown() - ((J.Deeds & DeedOf() & D_Wardens) != 0); C.Level.EnemyHealth *= 1 + C.T.WorldHealth * N; C.Level.DamageTaken *= 1 + C.T.WorldDamage * N; }
	}
	void FSim::Owed() { if (Stage() + Points < 1 + int(J.bBell || Opened()) + int(J.Ember > 0 || Opened())) ++Points; }
	void FSim::PlaceFoes(bool bBellOnly)
	{
		for (size_t I = 0; I < C.Map.Spawns.size(); ++I)
		{
			const FSpawn& W = C.Map.Spawns[I]; if (size_t(W.Kind) >= C.Foes.size() || (W.bBell && !J.bBell) || (bBellOnly && !W.bBell) || !Wanted(W)) continue;
			Foes.push_back(MadeOf(W, int(I)));
		}
	}
	void FSim::Focus()
	{
		if (Foes.empty() || P.State == EPlayer::Dead || (B.bActive && B.bAlive)) return;
		int I = bLock ? LockOn : -1;
		if (I >= 0 && (size_t(I) >= Foes.size() || !Foes[size_t(I)].bAlive)) { bLock = false; LockOn = I = -1; }
		if (I < 0)
		{
			// Nobody chosen: spells and shots look to the nearest one
			double Least = 300; for (size_t K = 0; K < Foes.size(); ++K) { const double D = Len(Foes[K].X - P.X, Foes[K].Y - P.Y); if (Foes[K].bAlive && Foes[K].bActive && D < Least) { Least = D; I = int(K); } }
		}
		if (I >= 0) { Trade(I); Focused = I; }
	}
	int FSim::BlowNow() const { return P.State == EPlayer::Light ? 0 : P.State == EPlayer::Heavy ? 1 : P.State != EPlayer::Cast ? 9 : P.bShot ? 2 : P.Art == EArt::Sign ? 10 + P.Sign : P.Art == EArt::Free ? 30 + int(Free) : 3 + int(P.Art); }
	void FSim::Fallen()
	{
		if (KindOf(B).Rises > 0 && !B.bRose)
		{
			// He has been here before too
			B.bRose = true; B.HP = B.HPShown = B.MaxHP * KindOf(B).Rises; B.Posture = 0; Go(EBoss::Rest); B.Rest = 1.1; P.Riposte = 0; Say(EEvent::Undying, B.X, B.Y, B.Face, true); return;
		}
		if (KindOf(B).Manner == EManner::Waits) J.Deeds |= KindOf(B).Name == "Oru" ? D_OruDone : KindOf(B).Name == "Rival" ? D_RivalDone : D_ElderDone; if (KindOf(B).Name == "Rival") ++Brew;
		B.HP = 0; B.bAlive = false; B.State = EBoss::Dead; B.T = 0; P.Riposte = 0; J.Essence += int(KindOf(B).Essence * (1 + C.T.LuckEssence * Over(C.Luck)) + .5); Say(EEvent::FoeDown, B.X, B.Y, B.Face, KindOf(B).Essence >= 60);
		if (!bLock || LockOn < 0) return;
		// Your eyes go on to the next one who is after you
		int Next = -1; double Least = 240;
		for (size_t I = 0; I < Foes.size(); ++I) { const FBoss& F = Foes[I]; const double D = Len(F.X - P.X, F.Y - P.Y); if (F.Kind >= 0 && F.bAlive && F.bActive && D < Least) { Least = D; Next = int(I); } }
		LockOn = Next; bLock = Next >= 0;
	}
	bool FSim::Sees() const
	{
		const FFoeKind& K = KindOf(B); const double D = Len(P.X - B.X, P.Y - B.Y), Off = std::fabs(Wrap(std::atan2(P.Y - B.Y, P.X - B.X) - B.Face));
		if (P.State == EPlayer::Dead) return false;
		if (K.Manner == EManner::Lies) { if (D > K.Sees) return false; }
		else if (D > K.Sees * (Off < 1.2 ? 1 : P.bSprint ? .6 : .28)) return false;	// you can creep up on someone's back
		for (double L = 30; L < D; L += 30)
		{
			const double X = B.X + (P.X - B.X) * L / D, Y = B.Y + (P.Y - B.Y) * L / D; bool bIn = false;
			for (const FArea& A : C.Map.Areas) bIn |= X >= A.X0 && X <= A.X1 && Y >= A.Y0 && Y <= A.Y1;
			if (!bIn) return false;
		}
		return true;
	}
	void FSim::UpdateFoes(double Dt)
	{
		if (GoTo < 0 && P.State != EPlayer::Dead && !(B.bActive && B.bAlive))
		{
			const int I = DoorNear(46); if (I >= 0 && Leads(C.Map.Doors[size_t(I)])) { GoTo = C.Map.Doors[size_t(I)].To; bGoRest = false; }
		}
		if (C.Foe == EFoe::Ossric && Beaten() && !J.bEnd && P.State != EPlayer::Dead && P.X > C.Map.EndX - 70 && std::fabs(P.Y - Room.Y) < 70) { J.bEnd = true; Say(EEvent::End, C.Map.EndX, Room.Y, 0, true); }
		for (size_t I = 0; I < Foes.size(); ++I)
		{
			if (Len(Foes[I].X - P.X, Foes[I].Y - P.Y) > 1300) continue;
			Trade(int(I)); UpdateFoe(Dt * (B.Chill > 0 ? C.T.ChillSlow : 1)); Trade(int(I));
			// Nobody stands inside anybody else
			for (size_t K = 0; K < I; ++K)
			{
				FBoss &A = Foes[I], &Z = Foes[K]; if (!A.bAlive || !Z.bAlive) continue; const double DX = A.X - Z.X, DY = A.Y - Z.Y, D = Len(DX, DY), M = A.Radius + Z.Radius + 6;
				if (D < M && D > .01) { const double S = (M - D) * .5 / D; if (Open(A.X + DX * S, A.Y + DY * S, A.Radius)) { A.X += DX * S; A.Y += DY * S; } if (Open(Z.X - DX * S, Z.Y - DY * S, Z.Radius)) { Z.X -= DX * S; Z.Y -= DY * S; } }
			}
		}
	}
	void FSim::UpdateFoe(double Dt)
	{
		const FFoeKind& K = KindOf(B); const FTuning& T = C.T;
		B.HPShown = B.HPShown > B.HP ? std::max(B.HP, B.HPShown - 60 * Dt) : B.HP; B.T += Dt;
		if (!B.bAlive) return;
		const double D = Len(B.X - P.X, B.Y - P.Y), A = std::atan2(P.Y - B.Y, P.X - B.X); B.FightTime += Dt;
		if (!B.bActive)
		{
			const double Home = Len(B.X - B.HomeX, B.Y - B.HomeY);
			if (Home > 14) { const double Q = std::atan2(B.HomeY - B.Y, B.HomeX - B.X); B.Face = TurnTo(B.Face, Q, 4 * Dt); MoveBoss(std::cos(Q) * K.Speed * .6 * Dt, std::sin(Q) * K.Speed * .6 * Dt); } else B.Face = TurnTo(B.Face, B.HomeFace, 2 * Dt);
			if (K.Manner == EManner::Waits ? B.Called > 0 && P.State != EPlayer::Dead && D < T.FoeLeash * .6 : Sees()) { B.bActive = true; B.T = 0; B.Wait = K.Manner == EManner::Lies ? .55 : .35 + .5 * Rand(); Say(EEvent::FoeWake, B.X, B.Y, B.Face, K.Manner == EManner::Lies); }
			return;
		}
		if (K.Manner == EManner::Waits) B.Called = 1;
		if (B.State != EBoss::Broken) B.Posture = std::max(0.0, B.Posture - T.PostureDecay * Dt);
		if (P.State == EPlayer::Dead || D > T.FoeLeash) { if (B.State == EBoss::Idle || B.State == EBoss::Rest) { B.bActive = false; Go(EBoss::Idle); return; } }
		switch (B.State)
		{
		case EBoss::Rest: if (B.T >= B.Rest) { Go(EBoss::Idle); B.Wait = K.Wait * (.6 + .8 * Rand()) * C.Level.BossRest; } return;
		case EBoss::Reel: if (B.T > T.ReelTime) { Go(EBoss::Idle); B.Wait = .4; } return;
		case EBoss::Broken: if (B.T > T.BrokenTime) { Go(EBoss::Idle); B.Wait = .4; } return;
		case EBoss::String: UpdateString(Dt, D, A); return;
		default: break;
		}
		B.Face = TurnTo(B.Face, A, K.TurnRate * Dt); B.Wait -= Dt;
		const double Near = K.Radius + T.BodyRadius, Pace = K.Speed * Dt;
		if (K.Manner == EManner::Lantern && B.Called <= 0 && B.FightTime > .9)
		{
			// Up goes the light, and everyone who can see it turns round
			B.Called = 1; int Woken = 0;
			for (FBoss& F : Foes) if (F.Kind >= 0 && F.bAlive && !F.bActive && Len(F.X - B.X, F.Y - B.Y) < 520) { F.bActive = true; F.T = 0; F.Wait = .8; ++Woken; }
			Say(EEvent::Alarm, B.X, B.Y, B.Face, Woken > 0); RestBoss(.6); return;
		}
		// Only so many at once: the others circle and wait for their turn
		int Busy = 0; for (const FBoss& F : Foes) Busy += F.Kind >= 0 && F.bAlive && F.State == EBoss::String;
		const bool bTurn = Busy < int(T.FoeTokens); const double Far = K.Manner == EManner::Lantern ? 210 : bTurn && B.Wait < .5 ? Near + 14 : K.Near + 34;
		if (D > Far) MoveBoss(std::cos(A) * Pace, std::sin(A) * Pace);
		else if (D < Far - 40) MoveBoss(-std::cos(A) * Pace * .6, -std::sin(A) * Pace * .6);
		else if (B.Wait > 0) { const double Side = B.Spawn % 2 ? 1 : -1; if (MoveBoss(-std::sin(A) * Pace * .45 * Side, std::cos(A) * Pace * .45 * Side)) B.Spawn ^= 1; }
		if (B.Wait > 0 || !bTurn || K.Strings.empty()) return;
		std::vector<std::pair<int, double>> Options; double Sum = 0;
		for (size_t I = 0; I < K.Strings.size(); ++I) { const FCombo& S = K.Strings[I]; const double V = D < K.Near ? S.Near : D < K.Near * 3.4 ? S.Far : 0; if (V > 0 && !S.Strikes.empty()) { Options.push_back({ int(I), V }); Sum += V; } }
		if (Options.empty()) return;
		double Roll = Rand() * Sum; int Picked = Options[0].first; for (const auto& O : Options) if ((Roll -= O.second) < 0) { Picked = O.first; break; }
		Go(EBoss::String); B.String = K.Strings[size_t(Picked)].Strikes; B.Index = 0; BeginStrike();
	}

	// ---------- Weapon arts ----------
	void FSim::UpdateWeaponArt(const FSign& S, double Since)
	{
		const double Hurt = S.Damage * (1 + Might() * C.T.ArtPerStrength); const int N = std::max(1, int(S.Count));
		const auto Land = [&](double Reach, double Arc, bool bBig) { Each([&] { if (P.State == EPlayer::Cast && InArc(P.X, P.Y, C.T.BodyRadius, P.Face, B.X, B.Y, C.T.BossRadius, Reach, Arc)) { HitBoss(Hurt, bBig, true, S.Posture); Touch(S); if (!bBig) Stop = std::min(Stop, .025); } }); };
		const double Aim = std::atan2(B.Y - P.Y, B.X - P.X), Gap = Len(B.X - P.X, B.Y - P.Y) - C.T.BossRadius - C.T.BodyRadius;
		switch (S.Kind)
		{
		case EKind::Leap:
			// Up, over whatever is on the floor, and down on their heads
			if (Since < S.Time) { P.bSafe = true; if (!bLock || Gap > 10) MoveP(std::cos(P.Face) * S.Speed * Step, std::sin(P.Face) * S.Speed * Step); }
			else if (!P.Beat) { P.Beat = 1; Say(EEvent::ArtBeat, P.X + std::cos(P.Face) * 26, P.Y + std::sin(P.Face) * 26, P.Face, true); Land(S.Reach, 3.2, true); }
			else if (P.Beat < N && Since > S.Time + .22 * P.Beat) { ++P.Beat; Say(EEvent::ArtBeat, P.X, P.Y, P.Face, true); Land(S.Reach * (1 + .35 * (P.Beat - 1)), 3.2, true); }
			break;
		case EKind::Spin:
			if (Since < S.Time) { const double M = Len(MoveX, MoveY); if (M > .15) MoveP(MoveX / M * S.Speed * Step, MoveY / M * S.Speed * Step); }
			if (P.Beat < N && Since >= S.Time * P.Beat / N) { ++P.Beat; Say(EEvent::ArtBeat, P.X, P.Y, P.Face + P.Beat * 2.1, P.Beat == N); Land(S.Reach, 3.2, P.Beat == N); }
			break;
		case EKind::Flurry:
			if (bLock && Target()) P.Face = TurnTo(P.Face, Aim, 6 * Step);
			if (Since < S.Time && (Gap > 8 || !Target())) MoveP(std::cos(P.Face) * S.Speed * Step, std::sin(P.Face) * S.Speed * Step);
			if (P.Beat < N && Since >= S.Time * P.Beat / N) { ++P.Beat; Say(EEvent::ArtBeat, P.X, P.Y, P.Face + (P.Beat % 2 ? .16 : -.16), P.Beat == N); Land(S.Reach, S.Width, P.Beat == N); }
			break;
		case EKind::Behind:
			if (!P.Beat)
			{
				// Gone, and then standing where they are not looking
				P.Beat = 1; P.Safe = .45;
				if (Target() && Gap < S.Reach) for (int I = 0; I < 9; ++I)
				{
					const double Q = B.Face + 3.14159265358979323846 + (I + 1) / 2 * (I % 2 ? .35 : -.35), Far = C.T.BossRadius + C.T.BodyRadius + 8, X = B.X + std::cos(Q) * Far, Y = B.Y + std::sin(Q) * Far;
					if (WalkP(X, Y)) { P.X = X; P.Y = Y; P.Face = std::atan2(B.Y - Y, B.X - X); break; }
				}
				Say(EEvent::Appear, P.X, P.Y, P.Face);
			}
			else if (P.Beat == 1 && Since > S.Time) { P.Beat = 2; Say(EEvent::ArtBeat, P.X, P.Y, P.Face, true); Land(S.Width, 1.4, true); }
			break;
		default: break;	// a stance waits. HurtP answers for it
		}
	}
}
