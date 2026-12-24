#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "EvoHUD.generated.h"

class AEvoPawn;

/** Bars, the three principles, messages and the playtest key list. */
UCLASS()
class BELLOFASHEVOLUTION_API AEvoHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

protected:
	float U = 1.f;	// one pixel at 1080p

	void Bar(float X, float Y, float W, float H, float Share, const FLinearColor& Color);
	void Text(const FString& Words, float X, float Y, float Size, const FLinearColor& Color, bool bCentered = false);

private:
	void DrawPrinciples(const AEvoPawn& Pawn);
	void DrawFoeBars(const AEvoPawn& Pawn);
	void DrawHelp();
};
