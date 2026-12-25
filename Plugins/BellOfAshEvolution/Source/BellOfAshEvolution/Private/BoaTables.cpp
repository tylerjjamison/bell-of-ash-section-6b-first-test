#include "BoaTables.h"

bool UBoaTables::LoadFight(FName ClassRow, FName Difficulty, FName BuildRow, FName InBossRow)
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
	LoadTable(TEXT("BoaWeapons"), FBoaWeaponsRow::StaticStruct());
	LoadTable(TEXT("BoaTesters"), FBoaTestersRow::StaticStruct());
	LoadTable(TEXT("BoaTuning"), FBoaTuningRow::StaticStruct());
	LoadTable(TEXT("BoaText"), FBoaTextRow::StaticStruct());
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
	if (!Boa::FindPower(TCHAR_TO_UTF8(*Hero.Principle), Fight.Principle)) { Problems.Add(FString::Printf(TEXT("DT_BoaClasses row '%s' has an unknown principle '%s'"), *ClassRow.ToString(), *Hero.Principle)); }
	for (int32 I = 0; I < Boa::Powers; ++I)
	{
		Powers[I] = Row<FBoaPowersRow>(TEXT("BoaPowers"), FName(UTF8_TO_TCHAR(Boa::PowerName(static_cast<Boa::EPrinciple>(I)))));
		PowerColors[I] = FLinearColor(FColor::FromHex(Powers[I].ColorHex));
	}
	Weapon = Row<FBoaWeaponsRow>(TEXT("BoaWeapons"), FName(*Hero.Weapon));
	Fight.Weapon.Damage = Weapon.Damage; Fight.Weapon.StrengthShare = Weapon.StrengthShare; Fight.Weapon.Posture = Weapon.Posture;
	Fight.Weapon.Riposte = Weapon.Riposte; Fight.Weapon.Behind = Weapon.Behind; Fight.Weapon.Metal = Weapon.Metal; Fight.Weapon.Tone = Weapon.Tone;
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
	Tables[TEXT("BoaStrings")]->ForeachRow<FBoaStringsRow>(TEXT("Bell of Ash"), [this](const FName& Key, const FBoaStringsRow& R)
	{
		if (R.Boss != BossRow.ToString()) { return; }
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
		Fight.Strings.push_back(S);
	});
	const FBoaDifficultyRow Level = Row<FBoaDifficultyRow>(TEXT("BoaDifficulty"), Difficulty);
	Fight.Level.DamageTaken = Level.DamageTaken; Fight.Level.EnemyHealth = Level.EnemyHealth; Fight.Level.ParryWindow = Level.ParryWindow;
	Fight.Level.BossRest = Level.BossRest; Fight.Level.Flasks = Level.Flasks; Fight.Level.Mercy = Level.Mercy;
	Fight.Level.Tricks = Level.Tricks; Fight.Level.Warn = Level.Warn;
	Fight.bBook = true;
	Fight.Spells = Boa::FindPowers(TCHAR_TO_UTF8(*Hero.Spells));	// no two fighters share one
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
	return Art == Boa::EArt::Fused ? FusionName(Sim.C.Principle, Sim.Second()) : PowerInfo(Sim.Lead({ Art, Sim.Held().Which })).Art;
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
