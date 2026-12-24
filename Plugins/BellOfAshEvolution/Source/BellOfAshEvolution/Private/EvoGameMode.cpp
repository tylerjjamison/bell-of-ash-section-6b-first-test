#include "EvoGameMode.h"
#include "EvoHUD.h"
#include "EvoPawn.h"
#include "Engine/World.h"
#include "GameFramework/PlayerStart.h"

AEvoGameMode::AEvoGameMode()
{
	DefaultPawnClass = AEvoPawn::StaticClass();
	HUDClass = AEvoHUD::StaticClass();
}

AActor* AEvoGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
	// The arena is at the origin whatever the level holds. The pawn then places itself beside the ember.
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	return GetWorld()->SpawnActor<APlayerStart>(FVector::ZeroVector, FRotator::ZeroRotator, Params);
}
