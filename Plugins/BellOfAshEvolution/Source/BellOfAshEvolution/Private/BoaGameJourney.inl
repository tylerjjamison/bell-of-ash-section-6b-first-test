// The journey in Unreal: starting it, the people and lights along the road, resting, talking and saving. Part of BoaGame.cpp.
// The browser version has its own pages for this, in Tools/Web/page.js. Both ask the same rules, in BoaRoute.inl.

// ---------- The road itself ----------
void ABoaPawn::SpawnRoad()
{
	for (const TObjectPtr<AEvoFighterVisual>& One : Crowd) { if (One) { One->Destroy(); } }
	Crowd.Reset(); Bodies.Reset(); Torches.clear();
	if (Land) { Land->Destroy(); Land = nullptr; }
	for (const TObjectPtr<UPointLightComponent>& Light : RoadLights) { Light->SetIntensity(0.f); }
	if (!Sim.C.Map.bOn) { return; }

	const Boa::FMap& M = Sim.C.Map;
	std::vector<EvoScene::FYard> Yards;
	std::vector<EvoScene::FMark> Marks;
	for (const Boa::FArea& A : M.Areas)
	{
		const EvoScene::FV3 Low = BoaLook::Scene(BoaLook::At(A.X0, A.Y0)), High = BoaLook::Scene(BoaLook::At(A.X1, A.Y1));
		EvoScene::FYard Yard; Yard.Name = A.Name; Yard.X0 = Low.X; Yard.Y0 = Low.Y; Yard.X1 = High.X; Yard.Y1 = High.Y; Yards.push_back(Yard);
	}
	const auto Mark = [&Marks](const Boa::FSpot& Spot)
	{
		const EvoScene::FV3 At = BoaLook::Scene(BoaLook::At(Spot.X, Spot.Y));
		EvoScene::FMark One; One.Kind = Spot.Name; One.X = At.X; One.Y = At.Y; One.R = static_cast<float>(Spot.R * BoaLook::Scale); Marks.push_back(One);
	};
	for (const std::vector<Boa::FSpot>* List : { &M.Blocks, &M.Embers, &M.Notes, &M.Tales }) { for (const Boa::FSpot& Spot : *List) { Mark(Spot); } }
	Boa::FSpot Iron; Iron.Name = "Gate"; Iron.X = M.GateX; Iron.Y = Boa::Room.Y + 10.0; Mark(Iron);
	const EvoScene::FWorld Made = EvoScene::BuildWorld(Yards, Marks);
	Torches = Made.Torches;
	LandPose = EvoScene::FPose(); LandPose.Reach = Sim.J.bBell ? 325.f : 0.f;
	Land = GetWorld()->SpawnActor<AEvoModelActor>();
	Land->Show(Made.Model, *Tables, 150.f);

	for (int32 Kind = 0; Kind < static_cast<int32>(UE_ARRAY_COUNT(CrowdOf)); ++Kind)
	{
		for (int32 I = 0; I < CrowdOf[Kind]; ++I)
		{
			AEvoFighterVisual* One = GetWorld()->SpawnActor<AEvoFighterVisual>();
			One->Show(EvoScene::BuildFoe(FoeModel(Kind)), *Tables, 6.f); One->SetActorHiddenInGame(true);
			Crowd.Add(One);
		}
	}
	while (RoadLights.Num() < 5)
	{
		UPointLightComponent* Light = NewObject<UPointLightComponent>(this);
		Light->SetMobility(EComponentMobility::Movable); Light->SetupAttachment(RootComponent); Light->SetUsingAbsoluteLocation(true);
		Light->IntensityUnits = ELightUnits::Candelas; Light->Intensity = 0.f; Light->AttenuationRadius = 950.f; Light->CastShadows = false;
		Light->RegisterComponent(); RoadLights.Add(Light);
	}
}

// The nearest torches and embers are lit for real. The rest only look lit
void ABoaPawn::ShowRoadLights(float Dt)
{
	if (!Sim.C.Map.bOn || RoadLights.Num() == 0) { return; }
	std::vector<std::pair<double, FVector>> Near;
	for (const EvoScene::FV3& T : Torches) { const FVector At(T.X, T.Y, T.Z + 30.f); const double D = (At - HeroAt).Size(); if (D < 2600.0) { Near.push_back({ D, At }); } }
	for (const Boa::FSpot& Ember : Sim.C.Map.Embers) { const FVector At = BoaLook::At(Ember.X, Ember.Y, 90.0); const double D = (At - HeroAt).Size() - 300.0; if (D < 2600.0) { Near.push_back({ D, At }); } }
	std::sort(Near.begin(), Near.end(), [](const std::pair<double, FVector>& A, const std::pair<double, FVector>& B) { return A.first < B.first; });
	for (int32 I = 0; I < RoadLights.Num(); ++I)
	{
		UPointLightComponent& Light = *RoadLights[I];
		if (static_cast<size_t>(I) >= Near.size()) { Light.SetIntensity(0.f); continue; }
		// The last one fades with distance, so that nothing pops when you walk from torch to torch
		const float Far = FMath::Clamp(static_cast<float>(2600.0 - Near[static_cast<size_t>(I)].first) / 900.f, 0.f, 1.f);
		Light.SetWorldLocation(Near[static_cast<size_t>(I)].second); Light.SetLightColor(BoaLook::Ember); Light.SetIntensity(Tables->Look.TorchLight * 1.4f * Far * (0.92f + 0.08f * FMath::Sin(Clock * 9.f + I * 2.f)));
	}
}

// Between the road to the Jailer and single fights, at any resting place
void ABoaPawn::SwapRoad()
{
	SaveJourney();
	bRoad = !bRoad; bResting = false; StoryPages.Reset(); bRebuild = true;
	Restart(Tables->HeroRow, bRoad ? FName(TEXT("Fresh")) : Build, bRoad ? FName(TEXT("Jailer")) : StartingBoss);
	Banner(bRoad ? Tables->Hero.Title : Tables->Boss.Title, bRoad ? Tables->Hero.Stake : Tables->Boss.Line, bRoad ? Magic : Tables->BossColor);
	if (bRoad && !Sim.J.bBell) { Say(TEXT("Objective")); }
}

// ---------- Saving ----------
// One line of numbers for each fighter, in Saved/BellOfAsh
static FString JourneyFile(FName Who) { return FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("BellOfAsh"), FString::Printf(TEXT("Journey-%s.txt"), *Who.ToString())); }
void ABoaPawn::SaveJourney()
{
	bSaveSoon = false;
	if (!Sim.C.Map.bOn || bAutoplay || !TesterTitle.IsEmpty()) { return; }
	const Boa::FJourney& J = Sim.J;
	FString Out = FString::Printf(TEXT("1 %d %d"), J.Ember, J.Essence);
	for (const int Up : J.Up) { Out += FString::Printf(TEXT(" %d"), Up); }
	Out += FString::Printf(TEXT(" %d %d %d %d %d %d %d %d %d %d %d"), J.bBell ? 1 : 0, J.bWon ? 1 : 0, J.bEnd ? 1 : 0, J.Deeds, Sim.Points, Sim.FlasksFound, Sim.Brew, Sim.Dropped, static_cast<int32>(Sim.DropX), static_cast<int32>(Sim.DropY), static_cast<int32>(Sim.C.Path.size()));
	for (const Boa::FEvolution& Step : Sim.C.Path) { Out += FString::Printf(TEXT(" %d %d %d"), static_cast<int32>(Step.Power), Step.bVow ? 1 : 0, Step.bGift ? 1 : 0); }
	if (!FFileHelper::SaveStringToFile(Out, *JourneyFile(Tables->HeroRow))) { UE_LOG(LogTemp, Warning, TEXT("Bell of Ash: the journey could not be saved")); }
}
// Before Reset. False when this fighter has not set out yet
bool ABoaPawn::LoadJourney()
{
	FString In;
	if (bAutoplay || !FPaths::FileExists(JourneyFile(Tables->HeroRow)) || !FFileHelper::LoadFileToString(In, *JourneyFile(Tables->HeroRow))) { return false; }
	TArray<FString> Parts;
	In.ParseIntoArray(Parts, TEXT(" "), true);
	std::vector<int32> N;
	for (const FString& Part : Parts) { N.push_back(FCString::Atoi(*Part)); }
	if (N.size() < 21 || N[0] != 1 || N[20] < 0 || N[20] > 3 || N.size() < 21 + 3 * static_cast<size_t>(N[20])) { UE_LOG(LogTemp, Warning, TEXT("Bell of Ash: the saved journey could not be read, so a new one starts")); return false; }
	Boa::FJourney J;
	J.Ember = N[1]; J.Essence = FMath::Max(0, N[2]);
	for (size_t I = 0; I < 7; ++I) { J.Up[I] = FMath::Clamp(N[3 + I], 0, 99); }
	J.bBell = N[10] != 0; J.bWon = N[11] != 0; J.bEnd = N[12] != 0; J.Deeds = N[13];
	Sim.C.Path.clear();
	for (size_t I = 0; I < static_cast<size_t>(N[20]); ++I)
	{
		const int32 Power = N[21 + 3 * I];
		if (Power >= 0 && Power < Boa::Powers) { Boa::FEvolution Step; Step.Power = static_cast<Boa::EPrinciple>(Power); Step.bVow = N[22 + 3 * I] != 0; Step.bGift = N[23 + 3 * I] != 0; Sim.C.Path.push_back(Step); }
	}
	Sim.Resume(J);
	Sim.Points = FMath::Clamp(N[14], 0, 3); Sim.FlasksFound = N[15]; Sim.Brew = N[16]; Sim.Dropped = N[17]; Sim.DropX = N[18]; Sim.DropY = N[19];
	return true;
}

// ---------- Talking ----------
// A page is a few lines and up to two answers. What an answer does is kept beside it
void ABoaPawn::AddPage(const FString& Lines, const TCHAR* First, int32 FirstDoes, const TCHAR* Other, int32 OtherDoes)
{
	FStoryPage Page; Lines.ParseIntoArray(Page.Lines, TEXT("|"), true);
	Page.First = First; Page.FirstDoes = FirstDoes; Page.Other = Other; Page.OtherDoes = OtherDoes;
	StoryPages.Add(Page); StoryPick = 0; StoryAge = 0.f; Sim.ReleaseAll(); Sim.MoveX = Sim.MoveY = 0.0;
}
void ABoaPawn::UseHere()
{
	const FString Who = Tables->HeroRow.ToString();
	const Boa::ETale Tale = Sim.TaleNow();
	const Boa::EUse Did = Sim.Use();
	HandleEvents();
	if (Did == Boa::EUse::Ember) { bResting = true; RestPick = 0; bCameraPlaced = false; bSaveSoon = true; }
	else if (Did == Boa::EUse::Bell) { bSaveSoon = true; }
	else if (Did == Boa::EUse::Note)
	{
		const int32 Note = Sim.NoteNear();
		if (Note >= 0) { const std::string& Name = Sim.C.Map.Notes[static_cast<size_t>(Note)].Name; AddPage(Tables->MapTitle(Name) + TEXT("|") + Tables->MapText(Name), TEXT("Leave it"), 0); }
	}
	else if (Did == Boa::EUse::Tale)
	{
		const auto Own = [this, &Who](const TCHAR* Row) { const FString Text = Tables->Say(*(FString(Row) + Who)); return Text == FString(Row) + Who ? FString() : FString(TEXT("|")) + Text; };	// a line only this fighter hears
		switch (Tale)
		{
		case Boa::ETale::Oru:
			if (Sim.J.Deeds & Boa::D_Met) { AddPage(Tables->Say(TEXT("TaleOruAgain")), TEXT("Leave him"), 0); }
			else { AddPage(Tables->Say(TEXT("TaleOru")) + Own(TEXT("TaleOru")), TEXT("Agree"), static_cast<int32>(Boa::EAnswer::Met)); }
			break;
		case Boa::ETale::Paper1: AddPage(Tables->Say(TEXT("TalePaper1")), TEXT("Keep it"), 0); bSaveSoon = true; break;
		case Boa::ETale::Paper2: AddPage(Tables->Say(TEXT("TalePaper2")), TEXT("Keep it"), 0); bSaveSoon = true; break;
		case Boa::ETale::Paper3: AddPage(Tables->Say(TEXT("TalePaper3")), TEXT("Keep it"), 0); bSaveSoon = true; break;
		case Boa::ETale::Box: AddPage(Tables->Say(TEXT("TaleBox")) + (Who == TEXT("Squirrel") ? FString(TEXT("|")) + Tables->Say(TEXT("TaleBoxOwn")) : FString()), TEXT("Open it"), static_cast<int32>(Boa::EAnswer::OpenBox), TEXT("Leave it buried"), 0); break;
		case Boa::ETale::Elder: AddPage(Tables->Say(TEXT("TaleElder")), TEXT("Answer it"), static_cast<int32>(Boa::EAnswer::FightElder), TEXT("Walk away"), static_cast<int32>(Boa::EAnswer::LeaveElder)); break;
		default: break;
		}
	}
}
// True while something is being said, so nothing else reads the keys
bool ABoaPawn::StoryInput()
{
	if (StoryPages.Num() == 0) { return false; }
	const APlayerController* PC = Cast<APlayerController>(GetController());
	const auto Pressed = [PC](const FKey& Key) { return PC->WasInputKeyJustPressed(Key); };
	if (StoryAge < 0.35f) { return true; }	// the press that opened it must not close it
	const FStoryPage Page = StoryPages[0];
	if (!Page.Other.IsEmpty() && (Pressed(EKeys::A) || Pressed(EKeys::D) || Pressed(EKeys::Left) || Pressed(EKeys::Right) || Pressed(EKeys::Gamepad_DPad_Left) || Pressed(EKeys::Gamepad_DPad_Right))) { StoryPick = 1 - StoryPick; }
	if (!(Pressed(EKeys::E) || Pressed(EKeys::SpaceBar) || Pressed(EKeys::Enter) || Pressed(EKeys::Gamepad_FaceButton_Bottom) || Touch.bTapped)) { return true; }
	int32 Pick = StoryPick;
	if (Touch.bTapped && !Page.Other.IsEmpty()) { Pick = Touch.TapX > TouchWide * 0.5f ? 1 : 0; }
	StoryPages.RemoveAt(0); StoryPick = 0; StoryAge = 0.f;
	const int32 Does = Pick == 1 ? Page.OtherDoes : Page.FirstDoes;
	if (Does == EndHim) { AddPage(Tables->Say(TEXT("TaleEnded")), TEXT("Go on"), 0); return true; }
	if (Does <= 0) { return true; }
	const bool bDone = Sim.Answer(static_cast<Boa::EAnswer>(Does));
	HandleEvents(); bSaveSoon = true;
	if (!bDone) { return true; }
	switch (static_cast<Boa::EAnswer>(Does))
	{
	case Boa::EAnswer::OpenBox: AddPage(Tables->Say(Tables->HeroRow == TEXT("Squirrel") ? TEXT("TaleRivalOwn") : TEXT("TaleRival")), TEXT("Fight"), 0); break;
	case Boa::EAnswer::LeaveElder: DeedsSeen |= Boa::D_ElderDone; AddPage(Tables->Say(TEXT("TaleElderLeft")), TEXT("Go"), 0); break;
	case Boa::EAnswer::PayOru: DeedsSeen |= Boa::D_OruDone; AddPage(Tables->Say(TEXT("TalePaid")), TEXT("Go"), 0); break;
	case Boa::EAnswer::SpareOru: AddPage(Tables->Say(TEXT("TaleSpared")), TEXT("Go on"), 0); break;
	default: break;
	}
	return true;
}
// What they say when they fall, and Oru in the doorway
void ABoaPawn::WatchTales(float Dt)
{
	StoryAge += Dt;
	if (!Sim.C.Map.bOn || !TesterTitle.IsEmpty() || bAutoplay || Sim.P.State == Boa::EPlayer::Dead || StoryPages.Num() > 0) { return; }
	const int32 Fresh = Sim.J.Deeds & ~DeedsSeen;
	if (Fresh & (Boa::D_OruDone | Boa::D_RivalDone | Boa::D_ElderDone))
	{
		TaleWait += Dt; if (TaleWait < 1.5f) { return; }
		const bool bOwn = Tables->HeroRow == TEXT("Squirrel");
		if (Fresh & Boa::D_OruDone) { AddPage(Tables->Say(TEXT("TaleOruDown")), TEXT("Let him live"), static_cast<int32>(Boa::EAnswer::SpareOru), TEXT("End him"), EndHim); }
		if (Fresh & Boa::D_RivalDone) { AddPage(Tables->Say(bOwn ? TEXT("TaleRivalDownOwn") : TEXT("TaleRivalDown")), TEXT("Keep it"), 0); }
		if (Fresh & Boa::D_ElderDone) { AddPage(Tables->Say(TEXT("TaleElderDown")), TEXT("Go on"), 0); }
		bSaveSoon = true;
	}
	TaleWait = 0.f; DeedsSeen = Sim.J.Deeds;
	if (Sim.TaleNow() == Boa::ETale::Betrayal) { AddPage(Tables->Say(TEXT("TaleBetrayal")), TEXT("Fight him"), static_cast<int32>(Boa::EAnswer::FightOru), Sim.J.Essence >= static_cast<int32>(Sim.C.T.OruPrice) ? TEXT("Pay him 300 Essence") : TEXT(""), static_cast<int32>(Boa::EAnswer::PayOru)); }
	if (Sim.J.bEnd && !bEndSeen) { bEndSeen = true; bSaveSoon = true; AddPage(Tables->Say(TEXT("EndOne")) + TEXT("|") + Tables->Say(TEXT("EndTwo")) + TEXT("|") + Tables->Say(TEXT("EndThree")), TEXT("Go on"), 0); }
}

// ---------- Resting ----------
bool ABoaPawn::RestInput()
{
	if (!bResting) { return false; }
	const APlayerController* PC = Cast<APlayerController>(GetController());
	const auto Pressed = [PC](const FKey& Key) { return PC->WasInputKeyJustPressed(Key); };
	Sim.MoveX = Sim.MoveY = 0.0;
	if (Sim.EmberNear() < 0 || Pressed(EKeys::SpaceBar) || Pressed(EKeys::Q) || Pressed(EKeys::Gamepad_FaceButton_Right) || Touch.Pressed(Boa::ETouch::Close)) { bResting = false; bSaveSoon = true; return true; }
	const int32 Turn = (Pressed(EKeys::S) || Pressed(EKeys::Down) || Pressed(EKeys::Gamepad_DPad_Down) ? 1 : 0) - (Pressed(EKeys::W) || Pressed(EKeys::Up) || Pressed(EKeys::Gamepad_DPad_Up) ? 1 : 0);
	RestPick = (RestPick + Turn + 7) % 7;
	bool bRaise = Pressed(EKeys::E) || Pressed(EKeys::Enter) || Pressed(EKeys::Gamepad_FaceButton_Bottom);
	if (Touch.bTapped && Touch.TapX > TouchWide * 0.5f - 330.f && Touch.TapX < TouchWide * 0.5f + 330.f && Touch.TapY > 330.f && Touch.TapY < 330.f + 7 * 56.f) { RestPick = static_cast<int32>((Touch.TapY - 330.f) / 56.f); bRaise = true; }
	if (bRaise && RestAge > 0.35f) { if (Sim.LevelUp(RestPick)) { HandleEvents(); bSaveSoon = true; } }
	else if (Pressed(EKeys::T) || Pressed(EKeys::Gamepad_FaceButton_Left) || Touch.Pressed(Boa::ETouch::Evolve)) { bResting = false; OpenEvolution(); }
	else if (Pressed(EKeys::C) || Pressed(EKeys::Gamepad_FaceButton_Top) || Touch.Pressed(Boa::ETouch::Class)) { SaveJourney(); bResting = false; SwapClass(); }
	else if (Pressed(EKeys::M) || Pressed(EKeys::Gamepad_Special_Right) || Touch.Pressed(Boa::ETouch::Boss)) { SwapRoad(); }
	return true;
}

// ---------- What the HUD adds on the road ----------
void ABoaHUD::DrawRoad(const ABoaPawn& Pawn, float Wide)
{
	const Boa::FSim& Sim = Pawn.Sim; const UBoaTables& Tables = *Pawn.Tables;
	const FLinearColor Gold(0.87f, 0.392f, 0.03f), Dim(0.42f, 0.4f, 0.4f), Blood(0.42f, 0.02f, 0.02f), Pale(0.55f, 0.4f, 0.25f);
	Text(FString::Printf(TEXT("Essence  %d"), Sim.J.Essence), Wide - 250.f, 1010, 28, BoaLook::Ink);
	for (const Boa::FBoss& F : Sim.Foes)
	{
		if (F.Kind < 0 || !F.bAlive || !F.bActive || F.MaxHP <= 0.0) { continue; }
		const FVector Screen = Project(BoaLook::At(F.X, F.Y, F.Radius > 14.0 ? 250.0 : 205.0)); if (Screen.Z <= 0.0) { continue; }
		const float X = static_cast<float>(Screen.X) / U - 45.f, Y = static_cast<float>(Screen.Y) / U;
		Bar(X, Y, 90.f, 6.f, static_cast<float>(F.HPShown / F.MaxHP), Pale); DrawRect(Blood, X * U, Y * U, 90.f * static_cast<float>(F.HP / F.MaxHP) * U, 6.f * U);
	}
	if (Pawn.AreaAge < 3.6f && Pawn.BannerAge > 3.5f)
	{
		FLinearColor Ink = BoaLook::Ink; Ink.A = FMath::Clamp(FMath::Min(Pawn.AreaAge * 1.6f, (3.6f - Pawn.AreaAge) * 1.4f), 0.f, 1.f);
		Text(Pawn.AreaTitle, Wide * 0.5f, 210, 46, Ink, true);
	}
	if (Pawn.StoryPages.Num() > 0)
	{
		const ABoaPawn::FStoryPage& Page = Pawn.StoryPages[0];
		DrawRect(FLinearColor(0.004f, 0.004f, 0.008f, 0.9f), (Wide * 0.5f - 640.f) * U, 640 * U, 1280 * U, 340 * U);
		float Y = 672.f;
		for (const FString& Line : Page.Lines) { Y += 40.f * static_cast<float>(TextWrapped(Line, Wide * 0.5f, Y, 1160.f, 28, BoaLook::Ink)) + 10.f; }
		if (Page.Other.IsEmpty()) { Text(FString(TEXT("E   ")) + Page.First, Wide * 0.5f, 930, 28, Gold, true); }
		else { Text(Page.First, Wide * 0.5f - 260.f, 930, 28, Pawn.StoryPick == 0 ? Gold : Dim, true); Text(Page.Other, Wide * 0.5f + 260.f, 930, 28, Pawn.StoryPick == 1 ? Gold : Dim, true); }
		return;
	}
	if (Pawn.bResting)
	{
		const TCHAR* Names[] = { TEXT("Vigor"), TEXT("Endurance"), TEXT("Strength"), TEXT("Intelligence"), TEXT("Luck"), TEXT("Faith"), TEXT("Stillness") };
		const TCHAR* Does[] = { TEXT("More health"), TEXT("More stamina"), TEXT("Heavier blows"), TEXT("Stronger spells, more focus"), TEXT("Lucky blows, more Essence"), TEXT("Stronger spells and flasks"), TEXT("Easier parries") };
		const double Now[] = { Sim.C.Vigor, Sim.C.Endurance, Sim.C.Strength, Sim.C.Intelligence, Sim.C.Luck, Sim.C.Faith, Sim.C.Still };
		const float Left = Wide * 0.5f - 330.f;
		DrawRect(FLinearColor(0.004f, 0.004f, 0.008f, 0.88f), (Left - 40.f) * U, 210 * U, 740 * U, 640 * U);
		Text(Sim.J.Ember >= 0 && static_cast<size_t>(Sim.J.Ember) < Sim.C.Map.Embers.size() ? Tables.MapTitle(Sim.C.Map.Embers[static_cast<size_t>(Sim.J.Ember)].Name) : FString(), Wide * 0.5f, 226, 40, Gold, true);
		Text(FString::Printf(TEXT("Level %d.  Essence %d.  The next level costs %d"), Sim.J.Level(), Sim.J.Essence, Sim.J.Cost()), Wide * 0.5f, 284, 24, BoaLook::Ink, true);
		const bool bCan = Sim.J.Essence >= Sim.J.Cost();
		for (int32 I = 0; I < 7; ++I)
		{
			const float Y = 330.f + I * 56.f; const bool bHere = I == Pawn.RestPick;
			if (bHere) { DrawRect(FLinearColor(0.12f, 0.06f, 0.02f, 0.9f), Left * U, Y * U, 660 * U, 50 * U); }
			Text(Names[I], Left + 16.f, Y + 8.f, 28, bHere ? Gold : BoaLook::Ink); Text(Does[I], Left + 220.f, Y + 11.f, 22, Dim); Text(FString::Printf(TEXT("%.0f"), Now[I]), Left + 600.f, Y + 8.f, 28, bCan ? BoaLook::Ink : Dim);
		}
		Text(FString::Printf(TEXT("E  Raise     T  Powers (%d waiting)"), Sim.Points), Wide * 0.5f, 740, 24, Gold, true);
		Text(TEXT("C  Another fighter     M  Single boss fights     Space  Leave"), Wide * 0.5f, 780, 24, Gold, true);
		return;
	}
	if (Pawn.bTouch || !Pawn.TesterTitle.IsEmpty()) { return; }
	const Boa::ETale Tale = Sim.TaleNow();
	const TCHAR* Prompt = Sim.EmberNear() >= 0 ? TEXT("E  Rest") : Sim.BellNear() ? TEXT("E  Ring the bell") : Tale == Boa::ETale::Oru || Tale == Boa::ETale::Elder ? TEXT("E  Speak") : Tale == Boa::ETale::Box ? TEXT("E  Look inside") : Tale != Boa::ETale::None && Tale != Boa::ETale::Betrayal ? TEXT("E  Pick it up") : Sim.NoteNear() >= 0 ? TEXT("E  Read") : nullptr;
	if (Prompt) { Text(Prompt, Wide * 0.5f, 800, 28, Gold, true); }
}
// Breaks a long line at spaces. Returns how many lines it took
int32 ABoaHUD::TextWrapped(const FString& Line, float X, float Y, float Most, float Size, const FLinearColor& Color)
{
	TArray<FString> Words;
	Line.ParseIntoArray(Words, TEXT(" "), true);
	const int32 Letters = FMath::Max(10, static_cast<int32>(Most / (Size * 0.47f)));
	FString Row; int32 Rows = 0;
	for (const FString& Word : Words)
	{
		if (!Row.IsEmpty() && Row.Len() + Word.Len() + 1 > Letters) { Text(Row, X, Y + Rows * (Size * 1.4f), Size, Color, true); ++Rows; Row = Word; }
		else { Row = Row.IsEmpty() ? Word : Row + TEXT(" ") + Word; }
	}
	if (!Row.IsEmpty()) { Text(Row, X, Y + Rows * (Size * 1.4f), Size, Color, true); ++Rows; }
	return Rows;
}

// The recordings are not in the project yet, so the bank is off and these are never reached. The sounds made in code play instead
void ABoaPawn::PlayFile(const std::string& File, float Volume, float Tone, float Range, const FVector& At) {}
void ABoaPawn::PlaySong(int32 Layer, const std::string& File, float Volume, const std::string& Next) {}
