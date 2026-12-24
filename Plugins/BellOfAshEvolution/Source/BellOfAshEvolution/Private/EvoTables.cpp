#include "EvoTables.h"
#include "Interfaces/IPluginManager.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"

UDataTable* UEvoTables::LoadTable(const TCHAR* Name, UScriptStruct* RowStruct)
{
	UDataTable* Table = nullptr;
	const FString Package = FString::Printf(TEXT("/BellOfAshEvolution/DT_%s"), Name);
	if (FPackageName::DoesPackageExist(Package))
	{
		Table = LoadObject<UDataTable>(nullptr, *FString::Printf(TEXT("%s.DT_%s"), *Package, Name));
		if (Table && Table->GetRowStruct() != RowStruct)
		{
			Problems.Add(FString::Printf(TEXT("DT_%s uses the wrong row type"), Name));
			Table = nullptr;
		}
	}
	if (!Table)
	{
		const TSharedPtr<IPlugin> Plugin = IPluginManager::Get().FindPlugin(TEXT("BellOfAshEvolution"));
		const FString File = Plugin.IsValid() ? FPaths::Combine(Plugin->GetBaseDir(), TEXT("Data"), FString::Printf(TEXT("DT_%s.csv"), Name)) : FString();
		FString Csv;
		if (!FFileHelper::LoadFileToString(Csv, *File))
		{
			Problems.Add(FString::Printf(TEXT("Cannot read %s"), *File));
			return nullptr;
		}
		Table = NewObject<UDataTable>(this);
		Table->RowStruct = RowStruct;
		for (const FString& Problem : Table->CreateTableFromCSVString(Csv))
		{
			Problems.Add(FString::Printf(TEXT("DT_%s: %s"), Name, *Problem));
		}
	}
	Tables.Add(Name, Table);
	return Table;
}

static Evo::FAttackNums ToAttack(const FEvoAttacksRow& R)
{
	Evo::FAttackNums A;
	A.WindUp = R.WindUp; A.Active = R.Active; A.Recovery = R.Recovery; A.Hits = FMath::Max(1, R.Hits); A.HitGap = R.HitGap;
	A.DamageMult = R.DamageMult; A.Reach = R.Reach; A.HalfAngle = R.HalfAngle; A.StaminaCost = R.StaminaCost; A.Lunge = R.Lunge;
	A.Knockback = R.Knockback; A.FreezeFrames = R.FreezeFrames; A.StaggerTime = R.StaggerTime; A.bParryable = R.bParryable;
	// Zero-length phases would divide by zero in the lunge
	A.WindUp = FMath::Max(A.WindUp, 0.01f); A.Active = FMath::Max(A.Active, 0.01f);
	return A;
}

static Evo::FTechNums ToTechnique(const FEvoTechniquesRow& R)
{
	Evo::FTechNums T;
	T.StaminaCost = R.StaminaCost; T.MagicCost = R.MagicCost; T.Cooldown = R.Cooldown; T.CastTime = FMath::Max(R.CastTime, 0.01f);
	T.Duration = R.Duration; T.Distance = R.Distance; T.ChargeTime = R.ChargeTime; T.KeepTime = R.KeepTime;
	T.DamageMult = R.DamageMult; T.BurnMult = R.BurnMult;
	return T;
}

bool UEvoTables::Load(FName ClassRow)
{
	Problems.Reset(); Principles.Reset(); Tables.Reset();
	Config = Evo::FConfig(); Resonance = Evo::FResonance(); Tuning = Evo::FTuning();

	LoadTable(TEXT("Class"), FEvoClassRow::StaticStruct());
	LoadTable(TEXT("Principles"), FEvoPrinciplesRow::StaticStruct());
	LoadTable(TEXT("PrincipleRanks"), FEvoPrincipleRanksRow::StaticStruct());
	LoadTable(TEXT("Techniques"), FEvoTechniquesRow::StaticStruct());
	LoadTable(TEXT("Attacks"), FEvoAttacksRow::StaticStruct());
	LoadTable(TEXT("Enemies"), FEvoEnemiesRow::StaticStruct());
	LoadTable(TEXT("Tuning"), FEvoTuningRow::StaticStruct());
	LoadTable(TEXT("Messages"), FEvoMessagesRow::StaticStruct());
	LoadTable(TEXT("Look"), FEvoLookRow::StaticStruct());
	LoadTable(TEXT("Palette"), FEvoPaletteRow::StaticStruct());
	if (Tables.Num() < 10) { return false; }

	for (const std::string& Key : Evo::FTuning::Names())
	{
		Tuning.Set(Key, Row<FEvoTuningRow>(TEXT("Tuning"), FName(UTF8_TO_TCHAR(Key.c_str()))).Value);
	}
	Config.T = Tuning;

	Look = EvoScene::FLook(); Palette = FEvoPalette();
	for (const std::string& Key : EvoScene::FLook::Names())
	{
		Look.Set(Key, Row<FEvoLookRow>(TEXT("Look"), FName(UTF8_TO_TCHAR(Key.c_str()))).Value);
	}
	for (int32 Slot = 0; Slot < EvoScene::NumSlots; ++Slot)
	{
		const FEvoPaletteRow Entry = Row<FEvoPaletteRow>(TEXT("Palette"), FName(UTF8_TO_TCHAR(EvoScene::SlotName(Slot))));
		Palette.Colors.Add(FLinearColor(FColor::FromHex(Entry.ColorHex)));
		Palette.Glow.Add(Entry.Glow);
	}

	ClassInfo = Row<FEvoClassRow>(TEXT("Class"), ClassRow);
	Config.Class.Vitality = ClassInfo.Vitality; Config.Class.Stamina = ClassInfo.Stamina; Config.Class.Power = ClassInfo.Power;
	Config.Class.Magic = ClassInfo.Magic; Config.Class.HealCharges = ClassInfo.HealCharges;

	const FEvoEnemiesRow E = Row<FEvoEnemiesRow>(TEXT("Enemies"), TEXT("Hollow"));
	Config.Enemy.Health = E.Health; Config.Enemy.Damage = E.Damage; Config.Enemy.Speed = E.Speed; Config.Enemy.Radius = E.Radius;
	Config.Enemy.AttackRange = E.AttackRange; Config.Enemy.HoldRange = E.HoldRange; Config.Enemy.IntentTime = E.IntentTime;
	Config.Enemy.CooldownMin = E.CooldownMin; Config.Enemy.CooldownMax = E.CooldownMax; Config.Enemy.OverheadChance = E.OverheadChance;
	Config.Enemy.TurnRate = E.TurnRate; Config.Enemy.WindUpTurnRate = E.WindUpTurnRate;

	Config.Light = ToAttack(Row<FEvoAttacksRow>(TEXT("Attacks"), TEXT("Light")));
	Config.Heavy = ToAttack(Row<FEvoAttacksRow>(TEXT("Attacks"), TEXT("Heavy")));
	Config.Reave = ToAttack(Row<FEvoAttacksRow>(TEXT("Attacks"), TEXT("Reave")));
	Config.FoeSwing = ToAttack(Row<FEvoAttacksRow>(TEXT("Attacks"), TEXT("HollowSwing")));
	Config.FoeOverhead = ToAttack(Row<FEvoAttacksRow>(TEXT("Attacks"), TEXT("HollowOverhead")));
	Config.HeldBreath = ToTechnique(Row<FEvoTechniquesRow>(TEXT("Techniques"), TEXT("HeldBreath")));
	Config.Gone = ToTechnique(Row<FEvoTechniquesRow>(TEXT("Techniques"), TEXT("Gone")));
	Config.Kindle = ToTechnique(Row<FEvoTechniquesRow>(TEXT("Techniques"), TEXT("Kindle")));

	Resonance.Cap[Evo::Stillness] = ClassInfo.CapStillness;
	Resonance.Cap[Evo::Wind] = ClassInfo.CapWind;
	Resonance.Cap[Evo::Fire] = ClassInfo.CapFire;

	Tables[TEXT("Principles")]->ForeachRow<FEvoPrinciplesRow>(TEXT("Bell of Ash"), [this](const FName&, const FEvoPrinciplesRow& R)
	{
		FEvoPrincipleInfo Info;
		Info.Index = static_cast<int32>(R.Principle);
		Info.Row = R;
		Info.Color = FLinearColor(FColor::FromHex(R.ColorHex));
		Resonance.bUsed[Info.Index] = true;
		Resonance.TechRank[Info.Index] = R.TechniqueRank;
		Resonance.XPPerEvent[Info.Index] = R.XPPerEvent;
		Principles.Add(Info);
	});
	Tables[TEXT("PrincipleRanks")]->ForeachRow<FEvoPrincipleRanksRow>(TEXT("Bell of Ash"), [this](const FName& Key, const FEvoPrincipleRanksRow& R)
	{
		const int32 I = static_cast<int32>(R.Principle);
		if (R.Rank < 1 || R.Rank > Evo::MaxRank)
		{
			Problems.Add(FString::Printf(TEXT("DT_PrincipleRanks row '%s' has a rank outside 1 to 5"), *Key.ToString()));
			return;
		}
		Evo::FRankNums& N = Resonance.Nums[I][R.Rank];
		Resonance.bHasRank[I][R.Rank] = true;
		N.TotalXP = R.TotalXP; N.TellLead = R.TellLead; N.ParryWindowBonus = R.ParryWindowBonus; N.CounterBonus = R.CounterBonus;
		N.SpeedBonus = R.SpeedBonus; N.ReachBonus = R.ReachBonus; N.StaminaSave = R.StaminaSave;
		N.BurnPerSecond = R.BurnPerSecond; N.BurnTime = R.BurnTime; N.BurstDamage = R.BurstDamage; N.BurstRadius = R.BurstRadius;
		for (FEvoPrincipleInfo& Info : Principles)
		{
			if (Info.Index == I) { Info.RankNames[R.Rank] = R.RankName; }
		}
	});

	// Dividing by these, so a zero would break the game rather than just feel wrong
	if (Tuning.FramesPerSecond <= 0.f || Tuning.ArenaRadius <= 0.f || Config.Class.Vitality <= 0.f)
	{
		Problems.Add(TEXT("FramesPerSecond, ArenaRadius and Vitality must be above 0"));
		return false;
	}
	return true;
}

void UEvoTables::Apply(Evo::FConfig& OutConfig, Evo::FResonance& OutResonance) const
{
	OutConfig = Config;
	// Keep ranks earned so far when the tables are reloaded mid-play
	const Evo::FResonance Old = OutResonance;
	OutResonance = Resonance;
	for (int32 I = 0; I < Evo::NumPrin; ++I)
	{
		OutResonance.Rank[I] = FMath::Min(Old.Rank[I], OutResonance.TopRank(I));
		OutResonance.XP[I] = Old.XP[I];
	}
	OutResonance.Home = Old.Home; OutResonance.Equip = Old.Equip;
}

FString UEvoTables::Message(const FString& RowName) const
{
	const TObjectPtr<UDataTable>* Found = Tables.Find(TEXT("Messages"));
	const FEvoMessagesRow* Data = Found && *Found ? (*Found)->FindRow<FEvoMessagesRow>(FName(*RowName), TEXT("Bell of Ash"), false) : nullptr;
	return Data ? Data->Text : RowName;
}

const FEvoPrincipleInfo* UEvoTables::FindPrinciple(int32 Index) const
{
	return Principles.FindByPredicate([Index](const FEvoPrincipleInfo& I) { return I.Index == Index; });
}
