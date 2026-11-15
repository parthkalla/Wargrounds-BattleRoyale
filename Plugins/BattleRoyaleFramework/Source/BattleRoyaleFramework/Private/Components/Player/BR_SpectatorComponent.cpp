#include "Components/Player/BR_SpectatorComponent.h"
#include "Game/BR_PlayerState.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "Net/UnrealNetwork.h"

namespace BRSpectate
{
	static bool IsAlive(const APawn* Pawn)
	{
		const ABR_PlayerState* PS = Pawn ? Pawn->GetPlayerState<ABR_PlayerState>() : nullptr;
		return IsValid(Pawn) && PS && !PS->bIsEliminated;
	}
}

UBR_SpectatorComponent::UBR_SpectatorComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	PrimaryComponentTick.TickInterval = 0.25f;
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
	SetComponentTickEnabled(true);
	CycleTarget(true);
}

void UBR_SpectatorComponent::ServerCycleTarget_Implementation(bool bForward)
{
	if (bIsSpectating)
	{
		CycleTarget(bForward);
	}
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

	const ABR_PlayerState* Self = Cast<ABR_PlayerState>(GetOwningPlayerState());
	TArray<APawn*> Teammates;
	TArray<APawn*> Everyone;
	for (APlayerState* PS : GS->PlayerArray)
	{
		const ABR_PlayerState* BRPS = Cast<ABR_PlayerState>(PS);
		APawn* Pawn = BRPS ? BRPS->GetPawn() : nullptr;
		if (!BRPS || BRPS == Self || !BRSpectate::IsAlive(Pawn) || Pawn == GetOwner())
		{
			continue;
		}
		Everyone.Add(Pawn);
		if (Self && Self->TeamId != INDEX_NONE && BRPS->TeamId == Self->TeamId)
		{
			Teammates.Add(Pawn);
		}
	}
	const TArray<APawn*>& Candidates = Teammates.Num() > 0 ? Teammates : Everyone;
	if (Candidates.IsEmpty())
	{
		return;
	}

	int32 Index = Candidates.IndexOfByKey(SpectateTarget.Get());
	if (Index == INDEX_NONE)
	{
		Index = 0;
	}
	else
	{
		Index = bForward ? (Index + 1) % Candidates.Num() : (Index - 1 + Candidates.Num()) % Candidates.Num();
	}
	SpectateTarget = Candidates[Index];
	TargetLostTime = -1.f;
	PC->SetViewTargetWithBlend(SpectateTarget.Get(), 0.35f);
}

void UBR_SpectatorComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!IsServer() || !bIsSpectating)
	{
		return;
	}
	const float Now = GetWorld()->GetTimeSeconds();
	if (BRSpectate::IsAlive(SpectateTarget.Get()))
	{
		TargetLostTime = -1.f;
		return;
	}
	if (TargetLostTime < 0.f)
	{
		TargetLostTime = Now;
	}
	if (!SpectateTarget || Now - TargetLostTime >= SwitchOnDeathDelay)
	{
		CycleTarget(true);
	}
}

void UBR_SpectatorComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UBR_SpectatorComponent, bIsSpectating);
	DOREPLIFETIME(UBR_SpectatorComponent, SpectateTarget);
}
