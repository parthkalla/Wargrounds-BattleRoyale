#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"

/** Server world time on clients (via GameState), local world time on server/standalone. */
inline float FPSCompetitive_GetSyncedWorldTimeSeconds(const UWorld* World)
{
	if (!World)
	{
		return 0.0f;
	}

	if (World->GetNetMode() != NM_Client)
	{
		return World->GetTimeSeconds();
	}

	if (const AGameStateBase* GS = World->GetGameState())
	{
		return static_cast<float>(GS->GetServerWorldTimeSeconds());
	}

	return World->GetTimeSeconds();
}
