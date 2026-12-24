#pragma once

#include "CoreMinimal.h"
#include "EvoRules.h"
#include "EvoRows.h"
#include "EvoScene.h"
#include "EvoTables.generated.h"

struct FEvoPrincipleInfo
{
	int32 Index = 0;
	FEvoPrinciplesRow Row;
	FLinearColor Color = FLinearColor::White;
	FString RankNames[Evo::MaxRank + 1];
};

struct FEvoPalette
{
	TArray<FLinearColor> Colors;
	TArray<float> Glow;
};

/**
 * Loads every number from Data Tables.
 * If a Data Table asset named DT_<Name> exists in the plugin's Content folder, that asset is used.
 * Otherwise the CSV in the plugin's Data folder is loaded into a Data Table when play starts.
 */
UCLASS()
class BELLOFASHEVOLUTION_API UEvoTables : public UObject
{
	GENERATED_BODY()

public:
	bool Load(FName ClassRow);
	void Apply(Evo::FConfig& OutConfig, Evo::FResonance& OutResonance) const;
	FString Message(const FString& Row) const;
	const FEvoPrincipleInfo* FindPrinciple(int32 Index) const;

	TArray<FEvoPrincipleInfo> Principles;
	TArray<FString> Problems;
	Evo::FTuning Tuning;
	EvoScene::FLook Look;
	FEvoPalette Palette;
	FEvoClassRow ClassInfo;

protected:
	UPROPERTY()
	TMap<FName, TObjectPtr<UDataTable>> Tables;

	UDataTable* LoadTable(const TCHAR* Name, UScriptStruct* RowStruct);

	template <typename T>
	T Row(const TCHAR* Table, FName Name)
	{
		const TObjectPtr<UDataTable>* Found = Tables.Find(Table);
		const T* Data = Found && *Found ? (*Found)->FindRow<T>(Name, TEXT("Bell of Ash"), false) : nullptr;
		if (Data) { return *Data; }
		Problems.Add(FString::Printf(TEXT("DT_%s has no row '%s'"), Table, *Name.ToString()));
		return T();
	}

private:
	Evo::FConfig Config;
	Evo::FResonance Resonance;
};
