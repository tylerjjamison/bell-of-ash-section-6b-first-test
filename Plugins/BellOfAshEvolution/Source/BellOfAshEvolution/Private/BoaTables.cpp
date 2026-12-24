#include "BoaTables.h"

bool UBoaTables::LoadFight(FName ClassRow, FName Difficulty, FName BuildRow)
{
	if (!Load(TEXT("Nameless"))) { return false; }
	LoadTable(TEXT("BoaMoves"), FBoaMovesRow::StaticStruct());
	LoadTable(TEXT("BoaStrikes"), FBoaStrikesRow::StaticStruct());
	LoadTable(TEXT("BoaStrings"), FBoaStringsRow::StaticStruct());
	LoadTable(TEXT("BoaDifficulty"), FBoaDifficultyRow::StaticStruct());
	LoadTable(TEXT("BoaClasses"), FBoaClassesRow::StaticStruct());
	LoadTable(TEXT("BoaBuilds"), FBoaBuildsRow::StaticStruct());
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
	HeroRow = ClassRow;
	Hero = Row<FBoaClassesRow>(TEXT("BoaClasses"), ClassRow);
	Build = Row<FBoaBuildsRow>(TEXT("BoaBuilds"), BuildRow);
	Fight.Vigor = Hero.Vigor + Build.Vigor; Fight.Endurance = Hero.Endurance + Build.Endurance;
	Fight.Strength = Hero.Strength + Build.Strength; Fight.Intelligence = Hero.Intelligence + Build.Intelligence;
	Fight.Principle = Hero.Principle == TEXT("Wind") ? Boa::EPrinciple::Wind : Boa::EPrinciple::Stillness;
	Weapon = Row<FBoaWeaponsRow>(TEXT("BoaWeapons"), FName(*Hero.Weapon));
	Fight.Weapon.Damage = Weapon.Damage; Fight.Weapon.StrengthShare = Weapon.StrengthShare; Fight.Weapon.Posture = Weapon.Posture;
	Fight.Weapon.Riposte = Weapon.Riposte; Fight.Weapon.Behind = Weapon.Behind;
	const TCHAR* MoveNames[] = { TEXT("Light1"), TEXT("Light2"), TEXT("Light3"), TEXT("Heavy") };
	for (int32 I = 0; I < 4; ++I)
	{
		const FBoaMovesRow R = Row<FBoaMovesRow>(TEXT("BoaMoves"), FName(*(Hero.Weapon + MoveNames[I])));
		Moves[I] = R;
		Boa::FMove& M = I < 3 ? Fight.Light[I] : Fight.Heavy;
		M.WindUp = FMath::Max(R.WindUp, 0.01); M.Active = FMath::Max(R.Active, 0.01); M.Recover = R.Recover; M.Stamina = R.Stamina;
		M.Reach = R.Reach; M.Arc = R.Arc; M.Lunge = R.Lunge; M.Damage = R.Damage; M.bBig = R.bBig; M.bHop = R.bHop;
	}
	Tables[TEXT("BoaStrikes")]->ForeachRow<FBoaStrikesRow>(TEXT("Bell of Ash"), [this](const FName& Key, const FBoaStrikesRow& R)
	{
		Boa::FStrike S;
		S.Name = TCHAR_TO_UTF8(*Key.ToString()); S.Pose = TCHAR_TO_UTF8(*R.Pose);
		S.Shape = R.Shape == TEXT("Circle") ? Boa::EShape::Circle : R.Shape == TEXT("Leap") ? Boa::EShape::Leap : R.Shape == TEXT("Dash") ? Boa::EShape::Dash : Boa::EShape::Arc;
		S.WindUp = FMath::Max(R.WindUp, 0.01); S.Active = FMath::Max(R.Active, 0.01); S.Reach = R.Reach; S.Arc = R.Arc; S.Damage = R.Damage; S.Lunge = R.Lunge;
		S.bParryable = R.bParryable; S.Side = R.Side; S.Delay = R.Delay; S.Recover = R.Recover; S.Gap = R.Gap; S.Offset = R.Offset; S.Radius = R.Radius;
		S.Length = R.Length; S.Width = R.Width; S.TurnRate = R.TurnRate; S.AimLock = R.AimLock; S.BellPhase = R.BellPhase;
		Fight.Strikes.push_back(S);
	});
	Tables[TEXT("BoaStrings")]->ForeachRow<FBoaStringsRow>(TEXT("Bell of Ash"), [this](const FName& Key, const FBoaStringsRow& R)
	{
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
		S.Near = R.Near; S.Far = R.Far; S.Behind = R.Behind; S.MinPhase = R.MinPhase; S.MaxPhase = R.MaxPhase; S.bPunishHeal = R.bPunishHeal;
		Fight.Strings.push_back(S);
	});
	const FBoaDifficultyRow Level = Row<FBoaDifficultyRow>(TEXT("BoaDifficulty"), Difficulty);
	Fight.Level.DamageTaken = Level.DamageTaken; Fight.Level.EnemyHealth = Level.EnemyHealth; Fight.Level.ParryWindow = Level.ParryWindow;
	Fight.Level.BossRest = Level.BossRest; Fight.Level.Flasks = Level.Flasks;
	return Problems.Num() == 0;
}

FString UBoaTables::Say(const TCHAR* TextRow) const
{
	const TObjectPtr<UDataTable>* Found = Tables.Find(TEXT("BoaText"));
	const FBoaTextRow* Data = Found && *Found ? (*Found)->FindRow<FBoaTextRow>(FName(TextRow), TEXT("Bell of Ash"), false) : nullptr;
	return Data ? Data->Text : FString(TextRow);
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
