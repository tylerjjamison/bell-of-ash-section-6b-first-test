#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "EvoRows.h"
#include "EvoRules.h"
#include "ResonanceComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FEvoRankUpSignature, EEvoPrinciple, Principle, int32, NewRank);

/**
 * Resonance for one character: its ranks, its experience and which principles are active.
 * This is the part to reuse in the real game. Call ReportEvent from your own combat code when
 * the character parries, lands a sprint attack or lands a heavy attack.
 */
UCLASS(ClassGroup = (BellOfAsh), meta = (BlueprintSpawnableComponent))
class BELLOFASHEVOLUTION_API UResonanceComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Resonance")
	void ReportEvent(EEvoPrinciple Principle)
	{
		const int32 NewRank = Core.AddEvent(static_cast<int32>(Principle));
		if (NewRank > 0) { OnRankUp.Broadcast(Principle, NewRank); }
	}

	UFUNCTION(BlueprintPure, Category = "Resonance")
	int32 GetRank(EEvoPrinciple Principle) const { return Core.Rank[static_cast<int32>(Principle)]; }

	UFUNCTION(BlueprintPure, Category = "Resonance")
	bool IsActivePrinciple(EEvoPrinciple Principle) const { return Core.IsActive(static_cast<int32>(Principle)); }

	UFUNCTION(BlueprintPure, Category = "Resonance")
	bool HasTechnique(EEvoPrinciple Principle) const { return Core.HasTechnique(static_cast<int32>(Principle)); }

	UPROPERTY(BlueprintAssignable, Category = "Resonance")
	FEvoRankUpSignature OnRankUp;

	Evo::FResonance Core;
};
