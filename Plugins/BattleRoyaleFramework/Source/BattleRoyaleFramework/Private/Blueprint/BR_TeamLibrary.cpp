#include "Blueprint/BR_TeamLibrary.h"
#include "Components/Match/BR_TeamManagerComponent.h"
#include "Game/BR_GameState.h"
#include "Engine/Engine.h"

int32 UBR_TeamLibrary::GetRosterSize(EBR_TeamSize TeamSize)
{
	return BR_GetTeamRosterSize(TeamSize);
}

int32 UBR_TeamLibrary::GetAliveTeamCount(const UObject* WorldContextObject)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	const ABR_GameState* GS = World ? World->GetGameState<ABR_GameState>() : nullptr;
	return (GS && GS->TeamManagerComponent) ? GS->TeamManagerComponent->GetAliveTeamCount() : 0;
}

TArray<APlayerState*> UBR_TeamLibrary::GetTeammates(const UObject* WorldContextObject, APlayerState* Player)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	const ABR_GameState* GS = World ? World->GetGameState<ABR_GameState>() : nullptr;
	if (GS && GS->TeamManagerComponent)
	{
		return GS->TeamManagerComponent->GetTeammates(Player);
	}
	return {};
}
