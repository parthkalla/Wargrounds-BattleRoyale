#include "Blueprint/BR_GameplayLibrary.h"
#include "Components/Player/BR_DamageReceiverComponent.h"
#include "Game/BR_GameState.h"
#include "Game/BR_PlayerState.h"
#include "Components/Match/BR_MatchFlowComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"

ABR_GameState* UBR_GameplayLibrary::GetBRGameState(const UObject* WorldContextObject)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? World->GetGameState<ABR_GameState>() : nullptr;
}

EBR_MatchPhase UBR_GameplayLibrary::GetMatchPhase(const UObject* WorldContextObject)
{
	if (const ABR_GameState* GS = GetBRGameState(WorldContextObject))
	{
		if (GS->MatchFlowComponent)
		{
			return GS->MatchFlowComponent->GetMatchPhase();
		}
	}
	return EBR_MatchPhase::None;
}

int32 UBR_GameplayLibrary::GetAlivePlayerCount(const UObject* WorldContextObject)
{
	if (const ABR_GameState* GS = GetBRGameState(WorldContextObject))
	{
		return GS->AlivePlayerCount;
	}
	return 0;
}

bool UBR_GameplayLibrary::IsFriendlyFireDisabled(const ABR_PlayerState* A, const ABR_PlayerState* B)
{
	return A && B && A->TeamId != INDEX_NONE && A->TeamId == B->TeamId;
}

void UBR_GameplayLibrary::ApplyDamageToActor(AActor* Target, float Damage, FVector Direction, bool bCanRevive)
{
	if (!Target || !Target->HasAuthority())
	{
		return;
	}
	if (UBR_DamageReceiverComponent* Comp = Target->FindComponentByClass<UBR_DamageReceiverComponent>())
	{
		Comp->ReceiveDamage(Damage, Direction, bCanRevive);
	}
}
