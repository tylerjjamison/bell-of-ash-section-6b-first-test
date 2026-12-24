#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "EvoGameMode.generated.h"

/** Set this as the GameMode of any empty level to play the evolution test. The arena builds itself at the world origin. */
UCLASS()
class BELLOFASHEVOLUTION_API AEvoGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AEvoGameMode();
	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;
};
