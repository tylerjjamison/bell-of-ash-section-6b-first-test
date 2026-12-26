#include "BoaTables.h"

bool UBoaTables::LoadFight(FName ClassRow, FName Difficulty, FName BuildRow, FName InBossRow, bool bRoad)
{
	if (!Load(TEXT("Nameless"))) { return false; }
	LoadTable(TEXT("BoaMoves"), FBoaMovesRow::StaticStruct());
	LoadTable(TEXT("BoaStrikes"), FBoaStrikesRow::StaticStruct());
	LoadTable(TEXT("BoaStrings"), FBoaStringsRow::StaticStruct());
	LoadTable(TEXT("BoaBosses"), FBoaBossesRow::StaticStruct());
	LoadTable(TEXT("BoaPlaces"), FBoaPlacesRow::StaticStruct());
	LoadTable(TEXT("BoaDifficulty"), FBoaDifficultyRow::StaticStruct());
	LoadTable(TEXT("BoaClasses"), FBoaClassesRow::StaticStruct());
	LoadTable(TEXT("BoaDodges"), FBoaDodgesRow::StaticStruct());
	LoadTable(TEXT("BoaBuilds"), FBoaBuildsRow::StaticStruct());
	LoadTable(TEXT("BoaPowers"), FBoaPowersRow::StaticStruct());
	LoadTable(TEXT("BoaFusions"), FBoaFusionsRow::StaticStruct());
	LoadTable(TEXT("BoaSpells"), FBoaSpellsRow::StaticStruct());
	LoadTable(TEXT("BoaGaits"), FBoaGaitsRow::StaticStruct());
	LoadTable(TEXT("BoaAuras"), FBoaAurasRow::StaticStruct());
	LoadTable(TEXT("BoaMemories"), FBoaMemoriesRow::StaticStruct());
	LoadTable(TEXT("BoaWeapons"), FBoaWeaponsRow::StaticStruct());
	LoadTable(TEXT("BoaTesters"), FBoaTestersRow::StaticStruct());
	LoadTable(TEXT("BoaTuning"), FBoaTuningRow::StaticStruct());
	LoadTable(TEXT("BoaText"), FBoaTextRow::StaticStruct());
	LoadTable(TEXT("BoaArts"), FBoaSpellsRow::StaticStruct());
	if (bRoad) { LoadTable(TEXT("BoaFoes"), FBoaFoesRow::StaticStruct()); LoadTable(TEXT("BoaMap"), FBoaMapRow::StaticStruct()); }
	if (Problems.Num() > 0) { return false; }

	Fight = Boa::FConfig();
	for (const std::string& Key : Boa::FTuning::Names())
	{
		Fight.T.Set(Key, Row<FBoaTuningRow>(TEXT("BoaTuning"), FName(UTF8_TO_TCHAR(Key.c_str()))).Value);
	}
	BossRow = InBossRow;
	Boss = Row<FBoaBossesRow>(TEXT("BoaBosses"), BossRow);
	Place = Row<FBoaPlacesRow>(TEXT("BoaPlaces"), BossRow);
	BossColor = FLinearColor(FColor::FromHex(Boss.ColorHex));
	const FString BossName = BossRow.ToString();
	const auto Made = [&](const FString& Name, Boa::ESurface& Out)
	{
		if (!Boa::FindSurface(TCHAR_TO_UTF8(*Name), Out)) { Problems.Add(FString::Printf(TEXT("'%s' has an unknown surface '%s'"), *BossName, *Name)); }
	};
	Made(Boss.Body, Fight.Body); Made(Place.Walls, Fight.Walls); Made(Place.Floor, Fight.Floor);
	if (!Boa::FindFoe(TCHAR_TO_UTF8(*BossName), Fight.Foe)) { Problems.Add(FString::Printf(TEXT("DT_BoaBosses row '%s' has no fight in BoaRules"), *BossName)); }
	if (!Boa::FindPower(TCHAR_TO_UTF8(*Boss.Gift), Fight.Gift)) { Problems.Add(FString::Printf(TEXT("DT_BoaBosses row '%s' has an unknown gift '%s'"), *BossName, *Boss.Gift)); }
	if (!Boa::SetAll(Fight.T, TCHAR_TO_UTF8(*Boss.Tuning))) { Problems.Add(FString::Printf(TEXT("DT_BoaBosses row '%s' names a number that is not in DT_BoaTuning"), *BossName)); }
	HeroRow = ClassRow;
	Hero = Row<FBoaClassesRow>(TEXT("BoaClasses"), ClassRow);
	Build = Row<FBoaBuildsRow>(TEXT("BoaBuilds"), BuildRow);
	Fight.Vigor = Hero.Vigor + Build.Vigor; Fight.Endurance = Hero.Endurance + Build.Endurance;
	Fight.Strength = Hero.Strength + Build.Strength; Fight.Intelligence = Hero.Intelligence + Build.Intelligence;
	Fight.Luck += Build.Luck; Fight.Faith += Build.Faith; Fight.Still += Build.Stillness;
	if (!Boa::FindPower(TCHAR_TO_UTF8(*Hero.Principle), Fight.Principle)) { Problems.Add(FString::Printf(TEXT("DT_BoaClasses row '%s' has an unknown principle '%s'"), *ClassRow.ToString(), *Hero.Principle)); }
	if (!Boa::FindTrait(TCHAR_TO_UTF8(*Hero.Trait), Fight.Trait)) { Problems.Add(FString::Printf(TEXT("DT_BoaClasses row '%s' has an unknown trait '%s'"), *ClassRow.ToString(), *Hero.Trait)); }
	Signs.Reset();
	const auto Learn = [this](const FString& Name, const TCHAR* Table)
	{
		const FBoaSpellsRow R = Row<FBoaSpellsRow>(Table, FName(*Name));
		Boa::FSign G;
		G.Name = TCHAR_TO_UTF8(*Name);
		if (!Boa::FindKind(TCHAR_TO_UTF8(*R.Kind), G.Kind) || !Boa::FindPower(TCHAR_TO_UTF8(*R.Power), G.Power)) { Problems.Add(FString::Printf(TEXT("DT_BoaSpells row '%s' has an unknown kind or power"), *Name)); }
		G.Cost = R.Cost; G.Blood = R.Blood; G.CastAt = R.CastAt; G.CastTime = R.CastTime; G.Reach = R.Reach; G.Width = R.Width; G.Speed = R.Speed; G.Time = R.Time;
		G.Count = FMath::Max(R.Count, 1.0); G.Damage = R.Damage; G.Posture = R.Posture; G.Heal = R.Heal; G.Chill = R.Chill; G.Burn = R.Burn; G.Turn = R.Turn;
		Fight.Signs.push_back(G); Signs.Add(R);
	};
	TArray<FString> Known;
	Hero.Signs.ParseIntoArray(Known, TEXT(" "), true);
	for (const FString& Name : Known) { Learn(Name, TEXT("BoaSpells")); }
	// The weapon's own art comes last. It is cast with a key of its own and is not in the book
	Weapon = Row<FBoaWeaponsRow>(TEXT("BoaWeapons"), FName(*Hero.Weapon));
	if (!Weapon.Art.IsEmpty()) { Fight.WeaponArt = Signs.Num(); Learn(Weapon.Art, TEXT("BoaArts")); }
	WeaponSound = TCHAR_TO_UTF8(*Weapon.Sound); BossSound = TCHAR_TO_UTF8(*Boss.Sound);
	Aura = Row<FBoaAurasRow>(TEXT("BoaAuras"), ClassRow); AuraColor = FLinearColor(FColor::FromHex(Aura.ColorHex));
	const FBoaGaitsRow Run = Row<FBoaGaitsRow>(TEXT("BoaGaits"), ClassRow);
	Gait = EvoScene::FGait();
	Gait.Stride = Run.Stride; Gait.Knee = Run.Knee; Gait.Bob = Run.Bob; Gait.Sway = Run.Sway; Gait.Twist = Run.Twist; Gait.Lean = Run.Lean;
	Gait.Arm = Run.Arm; Gait.Elbow = Run.Elbow; Gait.Cadence = Run.Cadence; Gait.Phase = Run.Phase; Gait.Head = Run.Head; Gait.Breath = Run.Breath; Gait.Pace = Run.Pace; Gait.Twitch = Run.Twitch; Gait.Stoop = Run.Stoop; Gait.Hover = Run.Hover;
	for (int32 I = 0; I < Boa::Powers; ++I)
	{
		Powers[I] = Row<FBoaPowersRow>(TEXT("BoaPowers"), FName(UTF8_TO_TCHAR(Boa::PowerName(static_cast<Boa::EPrinciple>(I)))));
		PowerColors[I] = FLinearColor(FColor::FromHex(Powers[I].ColorHex));
	}
	Fight.Weapon.Damage = Weapon.Damage; Fight.Weapon.Posture = Weapon.Posture;
	Fight.Weapon.Riposte = Weapon.Riposte; Fight.Weapon.Behind = Weapon.Behind; Fight.Weapon.Metal = Weapon.Metal; Fight.Weapon.Tone = Weapon.Tone;
	const auto Grade = [](const FString& Letter) { return Letter.IsEmpty() ? 0.0 : Boa::Grade(static_cast<char>(Letter[0])); };
	Fight.Weapon.Strength = Grade(Weapon.Strength); Fight.Weapon.Intelligence = Grade(Weapon.Intelligence); Fight.Weapon.Faith = Grade(Weapon.Faith); Fight.Weapon.Luck = Grade(Weapon.Luck);
	const TCHAR* MoveNames[] = { TEXT("Light1"), TEXT("Light2"), TEXT("Light3"), TEXT("Heavy") };
	for (int32 I = 0; I < 4; ++I)
	{
		const FBoaMovesRow R = Row<FBoaMovesRow>(TEXT("BoaMoves"), FName(*(Hero.Weapon + MoveNames[I])));
		Moves[I] = R;
		Boa::FMove& M = I < 3 ? Fight.Light[I] : Fight.Heavy;
		M.WindUp = FMath::Max(R.WindUp, 0.01); M.Active = FMath::Max(R.Active, 0.01); M.Recover = R.Recover; M.Stamina = R.Stamina;
		M.Reach = R.Reach; M.Arc = R.Arc; M.Lunge = R.Lunge; M.Damage = R.Damage; M.bBig = R.bBig; M.bHop = R.bHop;
	}
	const TCHAR* Ways[] = { TEXT("Ahead"), TEXT("Left"), TEXT("Right"), TEXT("Back") };
	for (int32 I = 0; I < 4; ++I)
	{
		const FBoaDodgesRow R = Row<FBoaDodgesRow>(TEXT("BoaDodges"), FName(*(ClassRow.ToString() + Ways[I])));
		Boa::FDodge& G = Fight.Dodges[I];
		G.Time = FMath::Max(R.Time, 0.05); G.Fast = R.Fast; G.Slow = R.Slow; G.FastTime = R.FastTime; G.SafeTo = R.SafeTo; G.Cost = R.Cost;
	}
	Tables[TEXT("BoaStrikes")]->ForeachRow<FBoaStrikesRow>(TEXT("Bell of Ash"), [this](const FName& Key, const FBoaStrikesRow& R)
	{
		Boa::FStrike S;
		S.Name = TCHAR_TO_UTF8(*Key.ToString()); S.Pose = TCHAR_TO_UTF8(*R.Pose);
		S.Shape = R.Shape == TEXT("Circle") ? Boa::EShape::Circle : R.Shape == TEXT("Leap") ? Boa::EShape::Leap : R.Shape == TEXT("Dash") ? Boa::EShape::Dash : R.Shape == TEXT("Cast") ? Boa::EShape::Cast : Boa::EShape::Arc;
		S.WindUp = FMath::Max(R.WindUp, 0.01); S.Active = FMath::Max(R.Active, 0.01); S.Reach = R.Reach; S.Arc = R.Arc; S.Damage = R.Damage; S.Lunge = R.Lunge;
		S.bParryable = R.bParryable; S.Side = R.Side; S.Delay = R.Delay; S.Recover = R.Recover; S.Gap = R.Gap; S.Offset = R.Offset; S.Radius = R.Radius;
		S.Length = R.Length; S.Width = R.Width; S.TurnRate = R.TurnRate; S.AimLock = R.AimLock; S.BellPhase = R.BellPhase;
		S.Chase = R.Chase; S.FirePhase = R.FirePhase; S.bBlinks = R.bBlinks; S.bDrains = R.bDrains;
		if (!Boa::FindSpell(TCHAR_TO_UTF8(*R.Casts), S.Casts)) { Problems.Add(FString::Printf(TEXT("DT_BoaStrikes row '%s' casts '%s', which is not something a boss can cast"), *Key.ToString(), *R.Casts)); }
		Fight.Strikes.push_back(S);
	});
	Teach(BossRow.ToString(), Fight.Strings);
	if (bRoad && !LoadRoad()) { return false; }
	const FBoaDifficultyRow Level = Row<FBoaDifficultyRow>(TEXT("BoaDifficulty"), Difficulty);
	Fight.Level.DamageTaken = Level.DamageTaken; Fight.Level.EnemyHealth = Level.EnemyHealth; Fight.Level.ParryWindow = Level.ParryWindow;
	Fight.Level.BossRest = Level.BossRest; Fight.Level.Flasks = Level.Flasks; Fight.Level.Mercy = Level.Mercy;
	Fight.Level.Tricks = Level.Tricks; Fight.Level.Warn = Level.Warn;
	Fight.bBook = true;
	Fight.Spells = Boa::FindPowers(TCHAR_TO_UTF8(*Hero.Spells));	// no two fighters share one
	return Problems.Num() == 0;
}

// The blows one boss or enemy knows
void UBoaTables::Teach(const FString& Who, std::vector<Boa::FCombo>& To)
{
	Tables[TEXT("BoaStrings")]->ForeachRow<FBoaStringsRow>(TEXT("Bell of Ash"), [this, &Who, &To](const FName& Key, const FBoaStringsRow& R)
	{
		if (R.Boss != Who) { return; }
		Boa::FCombo S;
		S.Memory = TCHAR_TO_UTF8(*R.Memory);
		TArray<FString> Names;
		R.Strikes.ParseIntoArray(Names, TEXT(" "), true);
		for (const FString& Name : Names)
		{
			const int Found = Fight.FindStrike(TCHAR_TO_UTF8(*Name));
			if (Found < 0) { Problems.Add(FString::Printf(TEXT("DT_BoaStrings row '%s' names an unknown strike '%s'"), *Key.ToString(), *Name)); }
			else { S.Strikes.push_back(Found); }
		}
		if (Names.Num() == 0 && !Boa::FindDeed(S.Memory, S.Does)) { Problems.Add(FString::Printf(TEXT("DT_BoaStrings row '%s' has no strikes, and '%s' is not something a boss can do"), *Key.ToString(), *R.Memory)); }
		S.Blocks = R.Blocks;
		S.Near = R.Near; S.Far = R.Far; S.Behind = R.Behind; S.MinPhase = R.MinPhase; S.MaxPhase = R.MaxPhase; S.bPunishHeal = R.bPunishHeal;
		S.Rush = R.Rush; S.Drinks = R.Drinks; S.Close = R.Close; S.MidRange = R.Mid; S.Distant = R.Distant;
		To.push_back(S);
	});
}

// The way from the first ember to the warden, and everyone on it
bool UBoaTables::LoadRoad()
{
	Fight.bTide = HeroRow == TEXT("Shrimp"); FoeSounds.clear(); Places.Reset();
	TArray<FString> Kinds;
	Tables[TEXT("BoaFoes")]->ForeachRow<FBoaFoesRow>(TEXT("Bell of Ash"), [this, &Kinds](const FName& Key, const FBoaFoesRow& R)
	{
		Boa::FFoeKind F; const FString Name = Key.ToString(); F.Name = TCHAR_TO_UTF8(*Name);
		F.Health = R.Health; F.Radius = R.Radius; F.Speed = R.Speed; F.TurnRate = R.TurnRate; F.Sees = R.Sees; F.Near = R.Near; F.Poise = R.Poise; F.Wait = R.Wait; F.Essence = R.Essence; F.Rises = R.Rises;
		if (!Boa::FindManner(TCHAR_TO_UTF8(*R.Manner), F.Manner) || !Boa::FindSurface(TCHAR_TO_UTF8(*R.Body), F.Body)) { Problems.Add(FString::Printf(TEXT("DT_BoaFoes row '%s' has an unknown manner or body"), *Name)); }
		Teach(Name, F.Strings); Fight.Foes.push_back(F); FoeSounds.push_back(TCHAR_TO_UTF8(*R.Sound)); Kinds.Add(Name);
	});
	Fight.Map.bOn = true;
	Tables[TEXT("BoaMap")]->ForeachRow<FBoaMapRow>(TEXT("Bell of Ash"), [this, &Kinds](const FName& Key, const FBoaMapRow& R)
	{
		const auto N = [](const FString& Cell) { return Cell.IsEmpty() ? 0.0 : FCString::Atod(*Cell); };
		const FString Name = Key.ToString(); Places.Add(Name, R);
		Boa::FMap& M = Fight.Map; Boa::FSpot At; At.Name = TCHAR_TO_UTF8(*Name); At.X = N(R.X); At.Y = N(R.Y); At.R = N(R.X1);
		if (R.Kind == TEXT("Area")) { Boa::FArea A; A.Name = At.Name; A.X0 = At.X; A.Y0 = At.Y; A.X1 = N(R.X1); A.Y1 = N(R.Y1); M.Areas.push_back(A); }
		else if (R.Kind == TEXT("Gate")) { M.GateX = At.X; }
		else if (R.Kind == TEXT("Bell")) { M.Bell = At; }
		else if (R.Kind == TEXT("Foe"))
		{
			Boa::FSpawn W; W.Kind = Kinds.IndexOfByKey(R.Title); W.X = At.X; W.Y = At.Y; W.Face = N(R.Face) / 57.29578; W.bBell = R.Text == TEXT("Bell");
			if (W.Kind < 0) { Problems.Add(FString::Printf(TEXT("DT_BoaMap row '%s' names an unknown enemy '%s'"), *Name, *R.Title)); } else { M.Spawns.push_back(W); }
		}
		else if (R.Kind == TEXT("Block")) { M.Blocks.push_back(At); }
		else if (R.Kind == TEXT("Ember")) { M.Embers.push_back(At); }
		else if (R.Kind == TEXT("Note")) { M.Notes.push_back(At); }
		else if (R.Kind == TEXT("Soul")) { M.Souls.push_back(At); }
		else if (R.Kind == TEXT("Tale")) { M.Tales.push_back(At); }
		else if (R.Kind == TEXT("Flask")) { M.Flasks.push_back(At); }
		else { Problems.Add(FString::Printf(TEXT("DT_BoaMap row '%s' has an unknown kind '%s'"), *Name, *R.Kind)); }
	});
	return Problems.Num() == 0;
}

FString UBoaTables::Say(const TCHAR* TextRow) const
{
	const TObjectPtr<UDataTable>* Found = Tables.Find(TEXT("BoaText"));
	const FBoaTextRow* Data = Found && *Found ? (*Found)->FindRow<FBoaTextRow>(FName(TextRow), TEXT("Bell of Ash"), false) : nullptr;
	return Data ? Data->Text : FString(TextRow);
}

FString UBoaTables::FusionName(Boa::EPrinciple A, Boa::EPrinciple B) const
{
	const Boa::EPrinciple First = A <= B ? A : B, Last = A <= B ? B : A;
	const FName Key(*(FString(UTF8_TO_TCHAR(Boa::PowerName(First))) + UTF8_TO_TCHAR(Boa::PowerName(Last))));
	const TObjectPtr<UDataTable>* Found = Tables.Find(TEXT("BoaFusions"));
	const FBoaFusionsRow* Data = Found && *Found ? (*Found)->FindRow<FBoaFusionsRow>(Key, TEXT("Bell of Ash"), false) : nullptr;
	return Data ? Data->Title : Key.ToString();
}
FString UBoaTables::FormName(const Boa::FSim& Sim) const
{
	if (Sim.Stage() == 0) { return Hero.Title; }
	return Sim.Second() == Sim.C.Principle ? FString(TEXT("True ")) + *Hero.Short : PowerInfo(Sim.Second()).Adjective + TEXT(" ") + *Hero.Short;
}
FString UBoaTables::ArtName(const Boa::FSim& Sim, Boa::EArt Art) const
{
	if (Art == Boa::EArt::Sign) { return Signs.IsValidIndex(Sim.Held().Sign) ? Signs[Sim.Held().Sign].Title : FString(); }
	return Art == Boa::EArt::Fused ? FusionName(Sim.C.Principle, Sim.Second()) : PowerInfo(Sim.Lead({ Art, Sim.Held().Which })).Art;
}

const FBoaSpellsRow& UBoaTables::SpellRow(const Boa::FSign& Sign) const
{
	static const FBoaSpellsRow None;
	for (int32 I = 0; I < Signs.Num(); ++I) { if (Fight.Signs[static_cast<size_t>(I)].Name == Sign.Name) { return Signs[I]; } }
	return None;
}

TArray<FName> UBoaTables::RowNames(const TCHAR* Table) const
{
	const TObjectPtr<UDataTable>* Found = Tables.Find(Table);
	return Found && *Found ? (*Found)->GetRowNames() : TArray<FName>();
}

Boa::FPersona UBoaTables::Persona(FName TesterRow)
{
	const FBoaTestersRow R = Row<FBoaTestersRow>(TEXT("BoaTesters"), TesterRow);
	Boa::FPersona Out;
#define X(Name) Out.Name = R.Name;
	BOA_TESTER(X)
#undef X
	return Out;
}
