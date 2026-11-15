#include "Blueprint/MTPSCombatBlueprintLibrary.h"

#include "Components/MTPSCombatScoringComponent.h"
#include "Framework/MTPSCombatGameStateBase.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"

UMTPSCombatScoringComponent* UMTPSCombatBlueprintLibrary::GetScoringComponent(const UObject* WorldContextObject)
{
	if (!WorldContextObject)
	{
		return nullptr;
	}

	const UWorld* World = WorldContextObject->GetWorld();
	if (!World)
	{
		return nullptr;
	}

	AGameStateBase* GS = World->GetGameState();
	if (!GS)
	{
		return nullptr;
	}

	if (AMTPSCombatGameStateBase* MGS = Cast<AMTPSCombatGameStateBase>(GS))
	{
		if (MGS->ScoringComponent)
		{
			return MGS->ScoringComponent;
		}
	}

	return GS->FindComponentByClass<UMTPSCombatScoringComponent>();
}

bool UMTPSCombatBlueprintLibrary::RegisterKill(const UObject* WorldContextObject, const FMTPSCombatKillEvent& KillEvent)
{
	if (UMTPSCombatScoringComponent* Scoring = GetScoringComponent(WorldContextObject))
	{
		return Scoring->RegisterKill(KillEvent);
	}

	return false;
}

