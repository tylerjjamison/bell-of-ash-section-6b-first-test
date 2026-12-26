// What the road to the warden looks like: the people on it, the weapon arts, the bell, the embers and what you dropped.
// Part of BoaGame.cpp. Tools/Reveal and Tools/Web run it too.

// The people of the later places stand and move like the ones they were made from
static FName FoeLike(const FString& Model)
{
	const auto Is = [&Model](std::initializer_list<const TCHAR*> All) { for (const TCHAR* One : All) { if (Model == One) { return true; } } return false; };
	return Is({ TEXT("Drowned"), TEXT("Starveling") }) ? FName(TEXT("Crawler")) : Is({ TEXT("TideWatch"), TEXT("BoneWatch"), TEXT("AshKnight") }) ? FName(TEXT("Watch")) : Is({ TEXT("LampSister"), TEXT("Mourner"), TEXT("Chorister") }) ? FName(TEXT("Lantern")) : Is({ TEXT("Butcher"), TEXT("Ringer") }) ? FName(TEXT("Captain")) : Is({ TEXT("Wight"), TEXT("Carver"), TEXT("Penitent") }) ? FName(TEXT("Digger")) : FName(*Model);
}

// How each of them walks: a tired man, something on all fours, a soldier in step, a careful one, a heavy one
EvoScene::FGait ABoaPawn::FoeGait(int32 Kind)
{
	//                 Stride Knee Bob Sway Twist Lean Arm Elbow Cadence
	static const float Rows[][9] = { { 17, 30, 3, 8, 5, -9, 12, 18, 0.8f }, { 36, 84, 6, 5, 12, -16, 30, 40, 1.25f }, { 21, 40, 2, 3, 3, -4, 8, 50, 1.f }, { 15, 34, 3, 5, 4, -3, 6, 40, 1.05f }, { 23, 38, 5, 7, 8, -6, 16, 26, 0.7f }, { 36, 84, 4, 4, 10, -22, 24, 50, 1.1f }, { 18, 34, 2, 6, 6, -4, 10, 30, 0.75f }, { 32, 62, 5, 6, 8, -16, 26, 40, 0.85f } };
	const FName Like = FoeLike(FString(FoeModel(Kind))); int32 Row = 0; for (const TCHAR* One : { TEXT("Digger"), TEXT("Crawler"), TEXT("Watch"), TEXT("Lantern"), TEXT("Captain"), TEXT("Rival"), TEXT("Elder"), TEXT("Oru") }) { if (Like == FName(One)) { break; } ++Row; }
	const float* R = Rows[FMath::Min(Row, 7)]; EvoScene::FGait G; G.Stride = R[0]; G.Knee = R[1]; G.Bob = R[2]; G.Sway = R[3]; G.Twist = R[4]; G.Lean = R[5]; G.Arm = R[6]; G.Elbow = R[7]; G.Cadence = R[8]; return G;
}

FVector ABoaPawn::FoeAt(int32 Foe) const
{
	for (int32 I = 0; I < Bodies.Num(); ++I) { if (Bodies[I].Foe == Foe && Bodies[I].bPlaced) { return Bodies[I].At; } }
	const Boa::FBoss& F = Sim.Foes[static_cast<size_t>(Foe)]; return BoaLook::At(F.X, F.Y);
}
FVector ABoaPawn::LockedAt() const { return Sim.LockOn >= 0 && Sim.LockOn < static_cast<int32>(Sim.Foes.size()) ? FoeAt(Sim.LockOn) : BossAt; }
float ABoaPawn::LockedTall() const { return Sim.LockOn >= 0 ? 125.f : Sim.C.Foe == Boa::EFoe::Vesna ? 112.f : Sim.C.Foe == Boa::EFoe::Jailer ? 165.f : 190.f; }
int32 ABoaPawn::BodyNear(const FVector& Where, float Most) const
{
	int32 Best = -1; double Least = Most;
	for (int32 I = 0; I < Bodies.Num(); ++I) { if (Bodies[I].Foe < 0) { continue; } FVector Gap = Bodies[I].At - Where; Gap.Z = 0; const double D = Gap.Size(); if (D < Least) { Least = D; Best = I; } }
	return Best;
}
// Can the camera be there? Low walls and parapets may be looked over
bool ABoaPawn::Clear(const FVector& At) const
{
	if (!Sim.C.Map.bOn) { return FVector2D(At.X, At.Y).Size() < Boa::Room.R * BoaLook::Scale - 12.0 || (At.X < 0.0 && At.X > -1660.0 && FMath::Abs(static_cast<float>(At.Y)) < 148.f); }
	if (FVector2D(At.X, At.Y).Size() < Boa::Room.R * BoaLook::Scale - 12.0) { return true; }
	for (const Boa::FArea& A : Sim.C.Map.Areas)
	{
		const double Over = A.Look == "Bridge" || A.Look == "Parapet" ? 90.0 : A.Look == "Earth" ? 20.0 : -14.0;
		const FVector Low = BoaLook::At(A.X0, A.Y0), High = BoaLook::At(A.X1, A.Y1);
		if (At.X > Low.X - Over && At.X < High.X + Over && At.Y > Low.Y - Over && At.Y < High.Y + Over) { return true; }
	}
	return false;
}

// ---------- Bodies ----------
// Anyone who is built like a person and holds something heavy
void ABoaPawn::ShowFigure(FBody& U, AEvoFighterVisual& V, const Boa::FBoss& B, const Boa::FStrike* S, float Wind, const FVector& Where, const FName& Model, float Dt)
{
	using Boa::EBoss;
	const float T = static_cast<float>(B.T), Seed = static_cast<float>(B.Spawn % 97) * 1.7f;
	const bool bCrawler = Model == TEXT("Crawler"), bWatch = Model == TEXT("Watch"), bLantern = Model == TEXT("Lantern"), bCaptain = Model == TEXT("Captain"), bJailer = Model == TEXT("Jailer");
	EvoScene::FStance Want; Want.bOn = true;
	float Swing = 38.f, Lift = -48.f, Lean = 0.f, Air = 0.f, Rate = 9.f, Turn = 0.f, Low = 0.f;
	const auto Hand = [&Want](float Pitch, float YawTo, float Roll, float Elbow, float Share) { Want.Off.Pitch = Pitch; Want.Off.Yaw = YawTo; Want.Off.Roll = Roll; Want.Elbow = Elbow; Want.OffShare = Share; };
	if (bCrawler) { Swing = 24.f; Lift = -34.f; Lean = B.bActive ? -46.f : -30.f; Want.Crouch = 0.9f; Hand(24.f, 0.f, 16.f, 20.f, 0.8f); }
	else if (bWatch) { Swing = 14.f; Lift = 58.f; Want.Crouch = B.bActive ? 0.45f : 0.f; Want.Pull = 30.f; if (B.bActive) { Want.Twist = 12.f; Hand(66.f, 14.f, -8.f, 84.f, 1.f); } else { Hand(20.f, 8.f, 4.f, 60.f, 0.7f); } }
	else if (bCaptain) { Swing = 22.f; Lift = B.bActive ? 26.f : 64.f; Want.Crouch = B.bActive ? 0.3f : 0.f; Want.Pull = 34.f; }
	else if (bLantern) { Swing = 12.f; Lift = B.bActive ? 54.f : 38.f; Want.Pull = 20.f; Hand(40.f, 10.f, 4.f, 70.f, 0.7f); }
	else if (bJailer) { Swing = 52.f + 4.f * FMath::Sin(Clock * 1.7f); Lift = -34.f; Want.Crouch = 0.25f; }
	else { Lift = B.bActive ? -26.f : -52.f; Lean = -8.f; }
	if (S && S->Pose != "")
	{
		const float Side = static_cast<float>(S->Side), W0 = FMath::Clamp(T / Wind, 0.f, 1.f), W = BoaLook::InOut(FMath::Min(1.f, W0 * 1.25f)), A = FMath::Clamp((T - Wind) / static_cast<float>(S->Active), 0.f, 1.f), O = BoaLook::Out(A);
		const bool bOn = T >= Wind; const float After = FMath::Clamp((T - Wind - static_cast<float>(S->Active)) / FMath::Max(0.05f, static_cast<float>(S->Recover)), 0.f, 1.f), Hold = 1.f - BoaLook::InOut(After);
		Rate = bOn ? 60.f : 16.f; Want.OffShare = 0.f;
		if (S->Pose == "Chop" || S->Pose == "Sweep")
		{
			const bool bFlat = S->Pose == "Sweep"; Swing = bOn ? FMath::Lerp(112.f, -104.f, O) * Side : FMath::Lerp(40.f, 112.f * Side, W); Lift = bOn ? FMath::Lerp(bFlat ? 14.f : 44.f, bFlat ? -4.f : -20.f, O) : FMath::Lerp(-10.f, bFlat ? 14.f : 44.f, W);
			Want.Twist = (bOn ? FMath::Lerp(34.f, -34.f, O) : 34.f * W) * Side; Want.Lunge = bOn ? 0.8f * Hold : -0.6f * W; Want.Pull = bOn ? 0.f : 30.f * W; Lean = bOn ? -10.f : 5.f * W; Hand(bOn ? -30.f : 44.f, 0.f, 24.f, 24.f, 0.8f);
		}
		else if (S->Pose == "Down" || S->Pose == "Fall")
		{
			Swing = 6.f; Lift = bOn ? FMath::Lerp(116.f, -38.f, O) : FMath::Lerp(-20.f, 116.f, W); Want.Lunge = bOn ? 0.9f * Hold : -0.8f * W; Want.Crouch = bOn ? 0.5f : 0.f; Lean = bOn ? -26.f * Hold : 13.f * W; Hand(bOn ? 30.f : 122.f, 16.f, 0.f, 30.f, 0.9f);
			if (S->BellPhase > 0 && !bOn) { Swing = 0.f; Lift = 60.f + 30.f * W; Hand(60.f + 60.f * W, 30.f, 6.f, 50.f, 1.f); }
		}
		else if (S->Pose == "Claw") { Swing = bOn ? FMath::Lerp(78.f, -62.f, O) * Side : 78.f * W * Side; Lift = bOn ? FMath::Lerp(48.f, -14.f, O) : 48.f * W; Lean = bOn ? -40.f : -24.f; Want.Twist = (bOn ? -30.f * O : 30.f * W) * Side; Want.Lunge = bOn ? 0.9f * Hold : -0.4f * W; Hand(bOn ? 30.f : 70.f, 0.f, 20.f, 40.f, 1.f); }
		else if (S->Pose == "Pounce")
		{
			const float Left = Wind - T; if (!bOn && Left < 0.36f) { Air = FMath::Sin((0.36f - Left) / 0.36f * UE_PI); }
			Swing = 20.f; Lift = bOn ? FMath::Lerp(70.f, -40.f, O) : 70.f * W; Lean = bOn ? -44.f : -18.f + 10.f * Air; Want.Crouch = Left > 0.36f ? 1.3f : 0.6f; Want.Lunge = Air > 0.f ? 0.7f : 0.f; Hand(bOn ? 20.f : 110.f, 6.f, 8.f, 30.f, 1.f);
		}
		else if (S->Pose == "Stab" || S->Pose == "Charge")
		{
			Swing = bOn ? 3.f : 3.f + 14.f * W; Lift = bOn ? -2.f : 6.f * W; Want.Pull = bOn ? 0.f : 82.f * W; Want.Twist = bOn ? -26.f * Hold : 34.f * W; Want.Lunge = bOn ? Hold : -0.8f * W; Lean = bOn ? -18.f * Hold : 4.f * W; if (bWatch) { Hand(bOn ? 30.f : 72.f, 20.f, -4.f, 70.f, 1.f); }
			if (bJailer && !bOn) { Want.Crouch = 0.5f; }
		}
		else if (S->Pose == "Bash") { Lift = 40.f; Swing = 34.f; Want.Twist = bOn ? 34.f * Hold : -26.f * W; Want.Lunge = bOn ? 0.9f * Hold : -0.6f * W; Lean = bOn ? -16.f : 6.f * W; Hand(bOn ? 88.f : 40.f, bOn ? 6.f : 40.f, 0.f, bOn ? 6.f : 104.f, 1.f); }
		else if (S->Pose == "Lift") { Swing = 4.f; Lift = bOn ? FMath::Lerp(98.f, 10.f, O) : FMath::Lerp(54.f, 98.f, W); Lean = bOn ? -14.f : 9.f * W; Hand(bOn ? 40.f : 116.f, 0.f, 20.f, 14.f, 1.f); }
	}
	else if (B.State == EBoss::Rest && bLantern && B.Called > 0.0 && T < 0.7f && B.FightTime < 3.0) { Lift = 104.f; Swing = 0.f; Lean = 8.f; Hand(110.f, 0.f, 24.f, 14.f, 1.f); Rate = 20.f; }
	else if (B.State == EBoss::Rest) { const float K = FMath::Sin(FMath::Min(1.f, T / FMath::Max(0.01f, static_cast<float>(B.Rest))) * UE_PI); Lean -= 13.f * K; Lift -= 22.f * K; Want.Crouch += 0.3f * K; }
	else if (B.State == EBoss::Reel) { Lean = 22.f; Want.Twist = 24.f; Swing = 80.f; Lift = 20.f; Hand(70.f, 0.f, 50.f, 30.f, 1.f); Rate = 26.f; }
	else if (B.State == EBoss::Broken) { Lean = -30.f + FMath::Sin(Clock * 16.f); Lift = -62.f; Want.Crouch = 1.4f; Hand(12.f, 0.f, 12.f, 10.f, 1.f); Rate = 14.f; }
	else if (B.State == EBoss::Shift) { Lift = 104.f + 5.f * FMath::Sin(T * 11.f); Swing = 0.f; Lean = 10.f; Hand(96.f, 0.f, 60.f, 12.f, 1.f); Rate = 14.f; }
	if (B.Braced > 0.0 && !S) { Swing = -46.f; Lift = 40.f; Want.Crouch = 0.8f; Want.Twist = -16.f; Want.Pull = 54.f; Hand(64.f, 30.f, -6.f, 76.f, 1.f); Rate = 26.f; }	// he has seen this one before

	const float K = BoaLook::Near(Rate, Dt); const auto Ease = [K](float& Value, float To) { Value = FMath::Lerp(Value, To, K); };
	Ease(U.Yaw, Swing); Ease(U.Pitch, Lift); Ease(U.Lean, Lean); Ease(U.Stand.Crouch, Want.Crouch); Ease(U.Stand.Lunge, Want.Lunge); Ease(U.Stand.Twist, Want.Twist); Ease(U.Stand.Pull, Want.Pull); Ease(U.Stand.OffShare, Want.OffShare);
	if (Want.OffShare > 0.f) { Ease(U.Stand.Off.Pitch, Want.Off.Pitch); Ease(U.Stand.Off.Yaw, Want.Off.Yaw); Ease(U.Stand.Off.Roll, Want.Off.Roll); Ease(U.Stand.Elbow, Want.Elbow); }
	// Which way the feet go, compared with where they look
	FVector Gone = Where - U.At; Gone.Z = 0; U.Stand.bOn = true;
	if (Dt > 0.f && Gone.Size() > 20.0 * Dt) { U.Stand.Along += static_cast<float>(Boa::AngleBetween(U.Stand.Along, Boa::AngleBetween(B.Face, FMath::Atan2(Gone.Y, Gone.X)))) * BoaLook::Near(9.f, Dt); }
	U.At = Where; V.Stance = U.Stand;

	// Lying down: before they wake, and after they fall
	EvoScene::FDodgeCue& Fall = V.Dodge; float Down = 0.f;
	if (!B.bAlive) { Down = FMath::Clamp(T / (bJailer ? 1.8f : 0.95f), 0.f, 1.f); Low = -FMath::Max(0.f, T - (bJailer ? 2.6f : 1.7f)) * 60.f; }
	else if (bCrawler && !B.bActive && FVector(B.X - B.HomeX, B.Y - B.HomeY, 0).Size() < 15.0) { Down = 1.f; }
	else if (bCrawler && B.bActive && B.FightTime < 0.5) { Down = 1.f - BoaLook::InOut(static_cast<float>(B.FightTime) / 0.5f); }
	U.Down = B.bAlive ? FMath::Lerp(U.Down, Down, BoaLook::Near(14.f, Dt)) : Down;
	Fall.bOn = U.Down > 0.02f; Fall.Class = "Any"; Fall.Way = 5; Fall.bMirror = B.Spawn % 2 == 1; Fall.K = U.Down;
	U.Flash = FMath::Max(0.f, U.Flash - (Dt > 0.f ? Dt : 0.008f));
	V.Animate(Where + FVector(0, 0, 120.f * Air + Low), BoaLook::Deg(B.Face) + Turn, U.Yaw, U.Pitch, U.Lean + U.Flash * 90.f, 0.f, 34.f, Dt, 0.f, 3.f + 3.f * FMath::Sin(Clock * 1.3f + Seed));
	const bool bWarn = S && T < Wind && (Wind - T < 0.22f || FMath::Sin(Clock * 30.f) > 0.4f);
	if (U.Flash > 0.f) { V.SetTint(U.bHeavy ? BoaLook::Red : FLinearColor::White, 0.8f); }
	else if (B.Braced > 0.0) { V.SetTint(BoaLook::Gold, 0.28f + 0.1f * FMath::Sin(Clock * 14.f)); }
	else { const bool bCold = B.Chill > 0.0 && !bWarn; V.SetTint(bCold ? Tables->PowerColor(Boa::EPrinciple::Cold) : BoaLook::Ember, bWarn ? 0.3f : bCold ? 0.35f : 0.f); }
	Crumble(V, Where, B.bAlive ? static_cast<float>(B.HP / FMath::Max(1.0, B.MaxHP)) : 0.f, U.Flash, 30.f, bJailer ? 290.f : 160.f, Dt);
	if (B.bAlive && Dt > 0.f && B.Burn > 0.0 && FMath::FRandRange(0.f, 1.f) < Dt * 16.f) { Linger(Where + FVector(0, 0, 95), 44.f, 1, BoaLook::Ember, 8.f); }
}

void ABoaPawn::ShowFoes(float Dt)
{
	if (!Sim.C.Map.bOn) { return; }
	const std::vector<int> Made = Sim.CrowdNow(); if (Bodies.Num() != static_cast<int32>(Made.size())) { Bodies.Reset(); for (int Kind : Made) { FBody U; U.Kind = Kind; Bodies.Add(U); } }
	// The nearest of each kind are given a body, and keep it while they stay near
	const auto Worth = [this](size_t I) { const Boa::FBoss& F = Sim.Foes[I]; const double D = FVector(F.X - Sim.P.X, F.Y - Sim.P.Y, 0).Size(); return D > 1150.0 || (!F.bAlive && F.T > 4.0) ? 1e9 : D; };
	int32 First = 0;
	while (First < Bodies.Num())
	{
		const int32 Kind = Made[static_cast<size_t>(First)]; int32 Many = 0; while (First + Many < Bodies.Num() && Made[static_cast<size_t>(First + Many)] == Kind) { ++Many; }
		std::vector<std::pair<double, int32>> Near;
		for (size_t I = 0; I < Sim.Foes.size(); ++I) { if (Sim.Foes[I].Kind == Kind && Worth(I) < 1e8) { Near.push_back({ Worth(I), static_cast<int32>(I) }); } }
		std::sort(Near.begin(), Near.end()); if (Near.size() > static_cast<size_t>(Many)) { Near.resize(static_cast<size_t>(Many)); }
		for (int32 I = First; I < First + Many; ++I) { bool bKeep = false; for (const auto& N : Near) { bKeep |= N.second == Bodies[I].Foe; } if (!bKeep) { Bodies[I].Foe = -1; Bodies[I].bPlaced = false; } }
		for (const auto& N : Near)
		{
			bool bHas = false; for (int32 I = First; I < First + Many; ++I) { bHas |= Bodies[I].Foe == N.second; }
			for (int32 I = First; !bHas && I < First + Many; ++I) { if (Bodies[I].Foe < 0) { FBody U; U.Kind = Kind; U.Foe = N.second; const Boa::FBoss& F = Sim.Foes[static_cast<size_t>(N.second)]; U.Down = !F.bAlive || (!F.bActive && Sim.KindOf(F).Manner == Boa::EManner::Lies) ? 1.f : 0.f; Bodies[I] = U; bHas = true; } }
		}
		First += Many;
	}
	float Light = 0.f;
	for (int32 I = Bodies.Num(); I < Crowd.Num(); ++I) { Crowd[I]->SetActorHiddenInGame(true); }
	for (int32 I = 0; I < Bodies.Num() && I < Crowd.Num(); ++I)
	{
		FBody& U = Bodies[I]; AEvoFighterVisual& V = *Crowd[I]; V.SetActorHiddenInGame(U.Foe < 0); if (U.Foe < 0) { continue; }
		const Boa::FBoss& F = Sim.Foes[static_cast<size_t>(U.Foe)]; const bool bBlow = F.State == Boa::EBoss::String && F.bAlive;
		const FVector To = BoaLook::At(F.X, F.Y); FVector At = U.bPlaced && (To - U.At).Size() < 160.0 ? FMath::Lerp(U.At, To, BoaLook::Near(26.f, Dt)) : To;
		if (!U.bPlaced) { U.At = At; U.bPlaced = true; }
		V.Gait = FoeGait(U.Kind);
		const Boa::FStrike* S = bBlow ? &Sim.C.Strikes[static_cast<size_t>(F.String[static_cast<size_t>(F.Index)])] : nullptr; const float Wind = S ? FMath::Max(0.05f, static_cast<float>(Sim.StrikeWindUp(F))) : 1.f;
		ShowFigure(U, V, F, S, Wind, At, FoeLike(FString(FoeModel(U.Kind))), Dt);
		if (S) { ShowTell(F, *S, Wind, At); }
		if (F.bAlive && Sim.P.Riposte > 0.0 && F.State == Boa::EBoss::Reel) { Ring(At, 60.f + 5.f * FMath::Sin(Clock * 14.f), 8.f, BoaLook::Gold, 4.f); }
		if (F.bAlive && F.State == Boa::EBoss::Broken) { Ring(At, 56.f, 6.f, BoaLook::Gold, 3.f); }
		if (Sim.C.Foes[static_cast<size_t>(U.Kind)].Manner == Boa::EManner::Lantern && F.bAlive)
		{
			// Their lamp is a real light, and it burns brighter while it calls
			EvoScene::FV3 Base, Tip; V.GetBlade(Base, Tip); const float Bright = (F.State == Boa::EBoss::Rest && F.FightTime < 3.0 ? 7.f : 2.6f) * (0.92f + 0.08f * FMath::Sin(Clock * 11.f));
			if (Bright > Light && (At - HeroAt).Size() < 1100.0) { Light = Bright; LampLight->SetWorldLocation(FVector(Tip.X, Tip.Y, Tip.Z)); LampLight->SetLightColor(FLinearColor(1.f, 0.55f, 0.2f)); }
		}
	}
	if (Light > 0.f) { LampLight->SetIntensity(Light); }
}

// ---------- Weapon arts ----------
bool ABoaPawn::IsArt() const { return Sim.P.State == Boa::EPlayer::Cast && !Sim.P.bShot && Sim.P.Art == Boa::EArt::Sign && Sim.P.Sign == Sim.C.WeaponArt && Sim.C.WeaponArt >= 0; }
ABoaPawn::FArtPose ABoaPawn::ArtPose() const
{
	FArtPose O; const Boa::FSign& S = Sim.Sign(); const float T = static_cast<float>(Sim.P.T), At = static_cast<float>(S.CastAt), Long = FMath::Max(0.05f, static_cast<float>(S.Time)), Since = T - At, W = BoaLook::InOut(T / At), K = FMath::Clamp(Since / Long, 0.f, 1.f);
	const float Out = FMath::Clamp((Since - Long) / FMath::Max(0.1f, static_cast<float>(S.CastTime) - At - Long), 0.f, 1.f), Hold = 1.f - BoaLook::InOut((Out - 0.35f) / 0.65f); const int32 N = static_cast<int32>(S.Count);
	switch (S.Kind)
	{
	case Boa::EKind::Leap:
		if (Since < 0.f) { O.Yaw = 30.f; O.Pitch = 100.f * W; O.Crouch = 1.2f * W; O.Lean = 8.f * W; O.Pull = 30.f * W; }
		else if (K < 1.f) { O.Air = FMath::Sin(K * UE_PI) * FMath::Clamp(static_cast<float>(S.Speed) * 0.5f, 60.f, 170.f); O.Yaw = 6.f; O.Pitch = 118.f; O.Lean = 16.f - 34.f * K; O.Lunge = 0.7f; O.Pull = 24.f; }
		else
		{
			// Down, and up again for as many times as it strikes
			const float Beat = N > 1 ? FMath::Fmod(Since - Long, 0.22f) / 0.22f : 1.f; const bool bMore = N > 1 && Since - Long < 0.22f * (N - 1); const float Rise = bMore ? BoaLook::InOut((Beat - 0.35f) / 0.6f) : 0.f;
			O.Yaw = 4.f; O.Pitch = FMath::Lerp(-42.f, 104.f, Rise) * (bMore ? 1.f : Hold) - 30.f * (1.f - Hold); O.Lean = FMath::Lerp(-28.f, 8.f, Rise) * Hold; O.Lunge = 0.9f * Hold * (1.f - 0.6f * Rise); O.Crouch = 0.5f * Hold;
		}
		O.Rate = 46.f; break;
	case Boa::EKind::Spin:
	{
		const float Turns = FMath::Max(2.f, N * 0.5f);
		if (Since < 0.f) { O.Yaw = FMath::Lerp(40.f, 112.f, W); O.Pitch = 8.f; O.Twist = 36.f * W; O.Crouch = 0.6f * W; O.Lunge = -0.6f * W; }
		else { O.Turn = -360.f * Turns * (K < 1.f ? K : 1.f); O.Yaw = FMath::Lerp(78.f, 46.f, 1.f - Hold); O.Pitch = 4.f * FMath::Sin(Since * 9.f); O.Lean = -5.f * Hold; O.Crouch = 0.5f * Hold; O.OffPitch = 40.f; O.OffRoll = 74.f; O.OffShare = Hold; }
		O.Rate = 40.f; break;
	}
	case Boa::EKind::Flurry:
	{
		const bool bThrust = S.Width < 0.9 || S.Reach > 200.0; const float Beat = FMath::Frac(K * N), Hit = FMath::Sin(Beat * UE_PI); const int32 Which = static_cast<int32>(K * N);
		if (Since < 0.f) { O.Yaw = bThrust ? 10.f : 80.f; O.Pitch = 10.f; O.Pull = 80.f * W; O.Twist = 30.f * W; O.Lunge = -0.7f * W; }
		else if (K < 1.f) { if (bThrust) { O.Yaw = Which % 2 ? 9.f : -7.f; O.Pitch = Which % 3 * 9.f - 8.f; O.Pull = 84.f * (1.f - Hit); O.Twist = 16.f - 38.f * Hit; } else { O.Yaw = (Which % 2 ? -1.f : 1.f) * FMath::Lerp(84.f, -84.f, BoaLook::Out(Beat)); O.Pitch = Which % 2 ? 22.f : -10.f; O.Twist = O.Yaw * 0.35f; } O.Lunge = 0.75f; O.Lean = -9.f; O.OffPitch = -30.f; O.OffRoll = 40.f; O.OffShare = 0.9f; }
		else { O.Yaw = 0.f; O.Pitch = 2.f; O.Lunge = Hold; O.Twist = -28.f * Hold; O.Lean = -13.f * Hold; O.OffPitch = -40.f; O.OffRoll = 30.f; O.OffShare = Hold; }
		O.Rate = 70.f; break;
	}
	case Boa::EKind::Stance:
		if (!Sim.P.bHitBoss) { const float Ready = Since < 0.f ? W : K < 1.f ? 1.f : Hold; O.Yaw = FMath::Lerp(51.f, 104.f, Ready); O.Pitch = -16.f; O.Pull = 34.f * Ready; O.Twist = 34.f * Ready; O.Crouch = 0.9f * Ready; O.OffPitch = 34.f; O.OffShare = 0.8f * Ready; O.Rate = 22.f; }
		else { const float Cut = BoaLook::Out((Since - Long) / 0.12f); O.Yaw = FMath::Lerp(108.f, -98.f, Cut); O.Pitch = 6.f; O.Twist = FMath::Lerp(34.f, -40.f, Cut) * Hold; O.Lunge = Cut * Hold; O.Lean = -14.f * Cut * Hold; O.OffPitch = -40.f; O.OffRoll = 40.f; O.OffShare = Hold; O.Rate = 80.f; }
		break;
	default:
		if (Since < Long) { O.Yaw = 118.f; O.Pitch = 26.f; O.Twist = 36.f; O.Crouch = 0.7f; O.Pull = 30.f; }
		else { const float Cut = BoaLook::Out((Since - Long) / 0.12f); O.Yaw = FMath::Lerp(118.f, -96.f, Cut); O.Pitch = FMath::Lerp(26.f, -12.f, Cut); O.Twist = FMath::Lerp(36.f, -38.f, Cut) * Hold; O.Lunge = Cut * Hold; O.Lean = -13.f * Cut * Hold; }
		O.Rate = 70.f; break;
	}
	return O;
}
bool ABoaPawn::ArtCuts() const
{
	if (!IsArt()) { return false; }
	const Boa::FSign& S = Sim.Sign(); const double Since = Sim.P.T - S.CastAt;
	if (S.Kind == Boa::EKind::Stance) { return Sim.P.bHitBoss && Since < S.Time + 0.2; }
	return S.Kind == Boa::EKind::Leap ? Since > S.Time - 0.06 && Since < S.Time + 0.12 + 0.22 * (S.Count - 1) : S.Kind == Boa::EKind::Behind ? Since > S.Time - 0.02 && Since < S.Time + 0.18 : Since > 0.0 && Since < S.Time + 0.1;
}
// Each blow of an art, where it falls
void ABoaPawn::ShowBeat(const FVector& Where, const FVector& Way, bool bBig)
{
	const Boa::FSign& S = Sim.Sign(); const FLinearColor Color = Tables->SpellColor(S); const float Reach = static_cast<float>(S.Reach) * static_cast<float>(BoaLook::Scale); const FString Look = Tables->SpellLook(S);
	const auto Sound = [this](EEvoSound Kind, float Volume, float Tone) { Noise(Kind, Volume, Tone * FMath::FRandRange(0.96f, 1.04f)); };
	switch (S.Kind)
	{
	case Boa::EKind::Leap:
	{
		const float Wide = Reach * (0.62f + 0.2f * Sim.P.Beat); Sound(EEvoSound::Whack, 1.f, 0.4f); Sound(Look == TEXT("Bronze") ? EEvoSound::Bell : EEvoSound::Stone, 1.f, Look == TEXT("Bronze") ? 0.62f - 0.06f * Sim.P.Beat : 0.45f); Shake = FMath::Max(Shake, 15.f); Kick = 18.f; Flash = FMath::Max(Flash, 0.2f);
		Pulse(Where, Wide * 1.15f, Color, 6.f, 0.5f); Eruption(Where, Wide * 0.8f, 18, 64.f, BoaLook::Rock, 0.f, false); Eruption(Where, Wide * 0.5f, 7, 90.f, Color, 4.f, true); Fx->Burst(Where, FVector(0, 0, 1), 24, 620.f, 0.9f, 11.f, 1.f, BoaLook::Rock, 0.f); Linger(Where + FVector(0, 0, 20), Wide * 0.7f, 20, Color, 6.f);
		break;
	}
	case Boa::EKind::Spin:
		Sound(Look == TEXT("Engine") ? EEvoSound::Steel : EEvoSound::Whack, 0.55f, Look == TEXT("Engine") ? 0.55f : 1.5f); Shake = FMath::Max(Shake, bBig ? 8.f : 3.f);
		Pulse(Where + FVector(0, 0, 70), Reach, Color, bBig ? 6.f : 3.5f, 0.3f); for (int32 I = 0; I < 5; ++I) { const float A = FMath::FRandRange(0.f, UE_TWO_PI); const FVector Side(FMath::Cos(A), FMath::Sin(A), 0); Fx->Burst(Where + Side * (Reach * 0.8f) + FVector(0, 0, 90), FVector(-Side.Y, Side.X, 0.1), 4, 420.f, 0.3f, 4.f, 0.35f, Color, 8.f); }
		break;
	case Boa::EKind::Flurry:
	{
		const bool bFar = S.Reach > 200.0; const FVector From = bFar && Sim.LockOn < 0 && !Sim.B.bActive ? Where + Way * (Reach * 0.55f) : bFar ? LockedAt() : Where + Way * (Reach * 0.55f);
		Sound(EEvoSound::Steel, 0.5f, 1.5f + 0.06f * Sim.P.Beat); if (bBig) { Sound(EEvoSound::Clang, 0.7f, 1.2f); Shake = FMath::Max(Shake, 8.f); Kick = 14.f; }
		const float A = Sim.P.Beat * 2.4f; const FVector Side = S.Width < 0.9 ? Way : FVector(FMath::Cos(A), FMath::Sin(A), 0); FCut Line; Line.At = From + FVector(0, 0, 105 + 22.f * FMath::Sin(A * 1.7f)); Line.Way = Side; Line.Rise = S.Width < 0.9 ? 0.f : FMath::Sin(A) * 0.5f; Line.Length = bBig ? Reach * 0.9f : FMath::Min(Reach * 0.7f, 150.f); Line.Color = Color; Cuts.Add(Line);
		Fx->Burst(From + FVector(0, 0, 110), Side, bBig ? 14 : 5, 520.f, 0.4f, 4.f, 0.35f, Color, 9.f);
		break;
	}
	default:
	{
		Sound(EEvoSound::Steel, 1.f, 0.75f); Sound(EEvoSound::Whack, 0.9f, 1.4f); Flash = FMath::Max(Flash, 0.35f); Shake = FMath::Max(Shake, 11.f); Kick = 20.f; Zoom = 4.f; const FVector Side(-Way.Y, Way.X, 0);
		FCut Line; Line.At = Where + Way * 70.0 + FVector(0, 0, 108); Line.Way = Side; Line.Length = 330.f; Line.Rise = 0.18f; Line.Color = Color; Cuts.Add(Line); Pulse(Where, Reach * 0.6f, Color, 5.f, 0.4f); Fx->Burst(Where + Way * 80.0 + FVector(0, 0, 110), Way, 22, 760.f, 0.7f, 5.f, 0.5f, Color, 9.f);
		break;
	}
	}
}

// ---------- The road ----------
void ABoaPawn::ShowWorld(float Dt)
{
	for (int32 I = Cuts.Num() - 1; I >= 0; --I)
	{
		FCut& Cut = Cuts[I]; Cut.Age += Dt; if (Cut.Age > 0.2f) { Cuts.RemoveAt(I); continue; }
		const float K = Cut.Age / 0.2f, Wide = 7.f * (1.f - K); const FVector End = Cut.Way * (Cut.Length * 0.5f * BoaLook::Out(0.4f + K)) + FVector(0, 0, Cut.Rise * Cut.Length * 0.5f); EvoScene::FV3 Up; Up.Z = 1.f; const FVector Side(-Cut.Way.Y * Wide, Cut.Way.X * Wide, 0), Tall(0, 0, Wide);
		Fx->Batch(Cut.Color, 11.f).Face({ BoaLook::Scene(Cut.At - End), BoaLook::Scene(Cut.At + Side), BoaLook::Scene(Cut.At + End), BoaLook::Scene(Cut.At - Side) }, Up); Fx->Batch(BoaLook::Bright, 9.f).Face({ BoaLook::Scene(Cut.At - End), BoaLook::Scene(Cut.At + Tall), BoaLook::Scene(Cut.At + End), BoaLook::Scene(Cut.At - Tall) }, BoaLook::Scene(Side + FVector(0, 0, 0.01)));
	}
	if (!Sim.C.Map.bOn) { return; }
	const Boa::FMap& M = Sim.C.Map;
	// The iron gate goes up with the bell, and the bell keeps swinging for a while
	BellFor += Dt; LandPose.Sway = Sim.J.bBell ? 30.f * FMath::Exp(-0.35f * BellFor) * FMath::Sin(BellFor * 2.6f) : 0.6f * FMath::Sin(Clock * 0.7f);
	LandPose.Reach = FMath::Lerp(LandPose.Reach, Sim.J.bBell ? 325.f : 0.f, BoaLook::Near(1.4f, Dt)); LandPose.Time = Clock; RingFor += Dt; LandPose.Ring = 0.5f * FMath::Sin(Clock * 0.9f) + 24.f * FMath::Exp(-1.3f * RingFor) * FMath::Sin(RingFor * 6.f);
	{
		EvoScene::FPart Outer, Core;
		for (size_t I = 0; I < Torches.size(); ++I) { if ((FVector(Torches[I].X, Torches[I].Y, 0) - HeroAt).Size() < 3000.0) { EvoScene::AddFlame(Outer, Core, Torches[I], 38.f, Clock, static_cast<float>(I) * 3.f); } }
		for (size_t I = 0; I < M.Embers.size(); ++I)
		{
			if (!Sim.Kept(M.Embers[I])) { continue; }
			const FVector At = BoaLook::At(M.Embers[I].X, M.Embers[I].Y); if ((At - HeroAt).Size() > 3400.0) { continue; }
			EvoScene::FV3 Base = BoaLook::Scene(At); Base.Z = 7.f; const bool bLast = Sim.J.Zone == M.Zone && Sim.J.Ember == static_cast<int32>(I); for (int32 N = 0; N < 3; ++N) { EvoScene::FV3 Low = Base; Low.X += 13.f * FMath::Cos(N * 2.1f); Low.Y += 13.f * FMath::Sin(N * 2.1f); EvoScene::AddFlame(Outer, Core, Low, bLast ? 34.f : 20.f, Clock, 9.f + I + N * 3.f); } if (FMath::FRandRange(0.f, 1.f) < 0.12f) { Linger(At + FVector(0, 0, 60), 40.f, 1, BoaLook::Ember, 8.f); }
		}
		Fx->Batch(BoaLook::Ember, 8.f) = Outer; Fx->Batch(FLinearColor(1.f, 0.65f, 0.25f), 14.f) = Core;
	}
	if (Sim.Dropped > 0)
	{
		// What you were carrying when you fell, still burning
		const FVector At = BoaLook::At(Sim.DropX, Sim.DropY); const float Beat = 0.5f + 0.5f * FMath::Sin(Clock * 3.4f); EvoScene::FV3 Core = BoaLook::Scene(At), Size; Core.Z = 46.f + 6.f * Beat; Size.X = Size.Y = 9.f + 2.f * Beat; Size.Z = 17.f + 3.f * Beat; EvoScene::FTurn Turn; Turn.Yaw = Clock * 60.f;
		Fx->Batch(BoaLook::Gold, 6.f).Gem(Core, Size, Turn); Ring(At, 34.f + 6.f * Beat, 3.f, BoaLook::Gold, 3.f); EvoScene::AddAura(Fx->Batch(BoaLook::Ember, 5.f), 2, BoaLook::Scene(At), 12, Clock); Core.Z = 170.f; Size.X = Size.Y = 1.6f; Size.Z = 130.f; Fx->Batch(BoaLook::Gold, 2.f + Beat).Gem(Core, Size, EvoScene::FTurn());
	}
	if (Sim.BellNear() || (M.Zone == 0 && !Sim.J.bBell && (BoaLook::At(M.Bell.X, M.Bell.Y) - HeroAt).Size() < 900.0)) { Ring(BoaLook::At(M.Bell.X, M.Bell.Y), 150.f + 8.f * FMath::Sin(Clock * 2.f), 4.f, BoaLook::Gold, 2.f); }
	for (const Boa::FDoor& Door : M.Doors)
	{
		// A way out is a pale mist standing between two posts. One that is shut is only an ember on the floor
		const FVector At = BoaLook::At(Door.X, Door.Y); if ((At - HeroAt).Size() > 2600.0 || (Door.Needs == 2 && !Sim.Leads(Door)) || (Door.Needs == 1 && !Sim.Leads(Door))) { continue; }
		const bool bOpen = Sim.Leads(Door); const FVector Side(-FMath::Sin(Door.Face), FMath::Cos(Door.Face), 0), Ahead(FMath::Cos(Door.Face), FMath::Sin(Door.Face), 0); const FLinearColor Tone = bOpen ? FLinearColor(0.62f, 0.7f, 0.95f) : FLinearColor(0.5f, 0.12f, 0.06f);
		EvoScene::FPart& Mist = Fx->Batch(Tone, bOpen ? 0.55f : 0.3f);
		for (int32 I = 0; I < 9; ++I)
		{
			const float A = (I + 0.5f) / 9.f * 2.f - 1.f, High = 300.f * FMath::Sqrt(1.f - A * A * 0.72f) * (0.92f + 0.08f * FMath::Sin(Clock * 1.3f + I * 1.9f)), Wave = 9.f * FMath::Sin(Clock * 0.8f + I * 1.3f); const FVector L = At + Side * ((A - 0.111f) * 118.f) + Ahead * Wave, R = At + Side * ((A + 0.111f) * 118.f) + Ahead * (9.f * FMath::Sin(Clock * 0.8f + (I + 1) * 1.3f));
			Mist.Face({ BoaLook::Scene(L), BoaLook::Scene(R), BoaLook::Scene(R + FVector(0, 0, High)), BoaLook::Scene(L + FVector(0, 0, High)) }, BoaLook::Scene(Ahead));
		}
		Ring(At, 118.f, 3.f, Tone, bOpen ? 2.f : 1.2f);
	}
	for (size_t I = 0; I < M.Lamps.size() && I < 3; ++I)
	{
		const FVector At = BoaLook::At(M.Lamps[I].X, M.Lamps[I].Y); if ((At - HeroAt).Size() > 1800.0) { continue; }
		if (Sim.J.Deeds & (Boa::D_Lamp1 << I)) { EvoScene::FPart Outer, Core; EvoScene::FV3 Base = BoaLook::Scene(At); Base.Z = 118.f; EvoScene::AddFlame(Outer, Core, Base, 30.f, Clock, 3.f + I); Fx->Batch(BoaLook::Ember, 7.5f) = Outer; Fx->Batch(FLinearColor(1.f, 0.65f, 0.25f), 12.f) = Core; }
		else { Ring(At, 42.f + 3.f * FMath::Sin(Clock * 2.f), 2.5f, BoaLook::Ink, 1.4f); }
	}
	for (const Boa::FSpot& Note : M.Notes) { const FVector At = BoaLook::At(Note.X, Note.Y); if ((At - HeroAt).Size() < 1400.0) { Ring(At + FVector(26, 0, 0), 40.f + 3.f * FMath::Sin(Clock * 2.f), 2.5f, BoaLook::Ink, 1.4f); } }
	if (M.Zone == 0 ? Sim.J.bWon : M.Zone > 1 && Sim.Beaten())
	{
		// The silver gate: two pillars of light with a sunburst between them
		GateFor += Dt; const float Open = BoaLook::InOut((GateFor - 1.f) / 2.5f), Beat = 0.85f + 0.15f * FMath::Sin(Clock * 1.7f); const FVector At = BoaLook::At(M.EndX, Boa::Room.Y); const FLinearColor Silver(0.72f, 0.82f, 1.f);
		for (float Side : { -1.f, 1.f })
		{
			EvoScene::FPlace Pillar; Pillar.At = BoaLook::Scene(At + FVector(0, Side * 104.0, 0)); Pillar.Turn.Yaw = Clock * 14.f * Side;
			Fx->Batch(Silver, 1.6f * Beat).Prism(Pillar, 6, 17.f * Open, 17.f * Open, 10.f * Open, 10.f * Open, 420.f * Open + 1.f); Fx->Batch(BoaLook::Pale, 5.f * Beat).Prism(Pillar, 6, 8.f * Open, 8.f * Open, 4.f * Open, 4.f * Open, 450.f * Open + 2.f);
		}
		EvoScene::FV3 In; In.X = -1.f; EvoScene::FPart& Rays = Fx->Batch(FLinearColor(1.f, 0.86f, 0.6f), 3.6f * Beat);
		for (int32 I = 0; I < 24; ++I)
		{
			const float A = I * UE_TWO_PI / 24.f + Clock * 0.08f, Long = (I % 2 ? 92.f : 138.f) * Open; const FVector Mid = At + FVector(0, 0, 236), Way(0, FMath::Cos(A), FMath::Sin(A)), Side(0, -FMath::Sin(A), FMath::Cos(A));
			Rays.Face({ BoaLook::Scene(Mid + Way * (46.0 * Open) + Side * (5.0 * Open)), BoaLook::Scene(Mid + Way * Long), BoaLook::Scene(Mid + Way * (46.0 * Open) - Side * (5.0 * Open)) }, In);
		}
		for (float R : { 40.f, 58.f }) { for (int32 I = 0; I < 28; ++I) { const float A0 = I * UE_TWO_PI / 28.f, A1 = (I + 1) * UE_TWO_PI / 28.f; const FVector Mid = At + FVector(0, 0, 236); const auto P = [&](float A, float Q) { return BoaLook::Scene(Mid + FVector(0, FMath::Cos(A) * Q * Open, FMath::Sin(A) * Q * Open)); }; Rays.Face({ P(A0, R), P(A1, R), P(A1, R + 5.f), P(A0, R + 5.f) }, In); } }
		Ring(At, 130.f * Open, 6.f, Silver, 4.f); if (FMath::FRandRange(0.f, 1.f) < 0.5f) { Linger(At + FVector(0, 0, 150), 110.f, 1, Silver, 7.f); }
	}
	// Where you are, said once as you walk in
	AreaAge += Dt; if (const Boa::FArea* A = Sim.AreaNow()) { const FString Title = Tables->MapTitle(A->Name); if (!(Title == *AreaTitle)) { AreaTitle = Title; AreaAge = 0.f; } }
}
