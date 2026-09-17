#include "Components/Player/BR_SpectatorComponent.h"
#include "Game/BR_PlayerState.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "Net/UnrealNetwork.h"

UBR_SpectatorComponent::UBR_SpectatorComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

void UBR_SpectatorComponent::EnterSpectatorMode()
{
	if (!IsServer())
	{
		return;
	}
	bIsSpectating = true;
	if (ABR_PlayerState* PS = Cast<ABR_PlayerState>(GetOwningPlayerState()))
	{
		PS->bIsSpectating = true;
	}
	CycleTarget(true);
}

void UBR_SpectatorComponent::CycleTarget(bool bForward)
{
	if (!IsServer())
	{
		return;
	}
	APlayerController* PC = GetOwningPlayerController();
	AGameStateBase* GS = GetWorld() ? GetWorld()->GetGameState() : nullptr;
	if (!PC || !GS)
	{
		return;
	}

	TArray<APawn*> Candidates;
	for (APlayerState* PS : GS->PlayerArray)
	{
		if (ABR_PlayerState* BRPS = Cast<ABR_PlayerState>(PS))
		{
			if (!BRPS->bIsEliminated && BRPS->GetPawn())
			{
				Candidates.Add(BRPS->GetPawn());
			}
		}
	}
	if (Candidates.IsEmpty())
	{
		return;
	}

	int32 Index = Candidates.IndexOfByKey(CurrentTarget.Get());
	if (Index == INDEX_NONE)
	{
		Index = 0;
	}
	else
	{
		Index = bForward ? (Index + 1) % Candidates.Num() : (Index - 1 + Candidates.Num()) % Candidates.Num();
	}
	CurrentTarget = Candidates[Index];
	PC->SetViewTargetWithBlend(CurrentTarget.Get());
}

void UBR_SpectatorComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UBR_SpectatorComponent, bIsSpectating);
}
