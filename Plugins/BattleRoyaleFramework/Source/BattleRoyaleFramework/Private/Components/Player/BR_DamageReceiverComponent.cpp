#include "Components/Player/BR_DamageReceiverComponent.h"
#include "Engine/World.h"
#include "Game/BR_GameState.h"
#include "Game/BR_PlayerState.h"
#include "TimerManager.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "HAL/IConsoleManager.h"
#include "Net/UnrealNetwork.h"

static TAutoConsoleVariable<int32> CVarBRGodPlayers(TEXT("BR.GodPlayers"), 0, TEXT("Human-controlled pawns take no damage (recordings)"));

static FAutoConsoleCommandWithWorld CmdBRKillSelf(TEXT("BR.KillSelf"), TEXT("Eliminates the local player (testing death / spectating)."),
	FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
	{
		const APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
		const APawn* Pawn = PC ? PC->GetPawn() : nullptr;
		if (UBR_DamageReceiverComponent* Receiver = Pawn ? Pawn->FindComponentByClass<UBR_DamageReceiverComponent>() : nullptr)
		{
			CVarBRGodPlayers->Set(0, ECVF_SetByConsole);
			Receiver->ReceiveDamage(100000.f, FVector::ZeroVector, false);
		}
	}));

void UBR_DamageReceiverComponent::NoteAttacker(APawn* Attacker)
{
	if (Attacker && Attacker != GetOwner())
	{
		LastAttacker = Attacker;
		LastAttackerTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
	}
}

APlayerState* UBR_DamageReceiverComponent::GetKillerState() const
{
	const UWorld* World = GetWorld();
	if (!LastAttacker.IsValid() || !World || World->GetTimeSeconds() - LastAttackerTime > 10.0)
	{
		return nullptr;
	}
	return LastAttacker->GetPlayerState();
}

UBR_DamageReceiverComponent::UBR_DamageReceiverComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

void UBR_DamageReceiverComponent::BeginPlay()
{
	Super::BeginPlay();
	if (IsServer())
	{
		Health = MaxHealth;
	}
}

void UBR_DamageReceiverComponent::ReceiveDamage(float DamageAmount, const FVector& DamageDirection, bool bCanRevive)
{
	if (!IsServer() || bIsDead || DamageAmount <= 0.0f)
	{
		return;
	}
	const APawn* Pawn = Cast<APawn>(GetOwner());
	if (CVarBRGodPlayers.GetValueOnGameThread() != 0 && Pawn && Cast<APlayerController>(Pawn->GetController()))
	{
		return;
	}
	if (const UWorld* World = GetWorld())
	{
		LastDamageTime = World->GetTimeSeconds();
		// Knock-downs only make sense when a teammate can revive.
		const ABR_GameState* GS = World->GetGameState<ABR_GameState>();
		if (!GS || GS->TeamSize == EBR_TeamSize::Solo)
		{
			bCanRevive = false;
		}
	}

	OnDamaged.Broadcast(DamageAmount, LastAttacker.Get());
	ApplyDamageInternal(DamageAmount, bCanRevive);
}

void UBR_DamageReceiverComponent::Heal(float Amount, float Cap)
{
	if (!IsServer() || bIsDead || bIsKnocked || Amount <= 0.0f)
	{
		return;
	}
	const float Limit = FMath::Min(Cap, MaxHealth);
	if (Health < Limit)
	{
		Health = FMath::Min(Limit, Health + Amount);
		OnRep_Health();
	}
}

void UBR_DamageReceiverComponent::ApplyDamageInternal(float DamageAmount, bool bCanRevive)
{
	float Remaining = DamageAmount;
	if (Shield > 0.0f)
	{
		const float Absorbed = FMath::Min(Shield, Remaining);
		Shield -= Absorbed;
		Remaining -= Absorbed;
	}

	if (Remaining > 0.0f)
	{
		Health = FMath::Max(0.0f, Health - Remaining);
	}

	if (Health <= 0.0f)
	{
		if (bCanRevive && !bIsKnocked && HasReviver())
		{
			bIsKnocked = true;
			Health = 0.0f;
			if (UWorld* World = GetWorld())
			{
				World->GetTimerManager().SetTimer(BleedOutTimer, this, &UBR_DamageReceiverComponent::BleedOut, BleedOutTime, false);
			}
		}
		else
		{
			Eliminate();
		}
	}
}

bool UBR_DamageReceiverComponent::HasReviver() const
{
	const ABR_PlayerState* Self = Cast<ABR_PlayerState>(GetOwningPlayerState());
	const AGameStateBase* GS = GetWorld() ? GetWorld()->GetGameState() : nullptr;
	if (!Self || !GS || Self->TeamId == INDEX_NONE)
	{
		return false;
	}
	for (const APlayerState* PS : GS->PlayerArray)
	{
		const ABR_PlayerState* Mate = Cast<ABR_PlayerState>(PS);
		if (!Mate || Mate == Self || Mate->TeamId != Self->TeamId || Mate->bIsEliminated)
		{
			continue;
		}
		const APawn* Pawn = Mate->GetPawn();
		const UBR_DamageReceiverComponent* Other = Pawn ? Pawn->FindComponentByClass<UBR_DamageReceiverComponent>() : nullptr;
		if (Other && !Other->bIsDead && !Other->bIsKnocked)
		{
			return true;
		}
	}
	return false;
}

void UBR_DamageReceiverComponent::Eliminate()
{
	if (bIsDead)
	{
		return;
	}
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(BleedOutTimer);
	}
	Health = 0.0f;
	bIsDead = true;
	bIsKnocked = false;
	bIsBeingRevived = false;
	OnEliminated.Broadcast(GetOwningPlayerState());
}

void UBR_DamageReceiverComponent::BleedOut()
{
	if (!IsServer() || !bIsKnocked || bIsDead)
	{
		return;
	}
	if (bIsBeingRevived)
	{
		GetWorld()->GetTimerManager().SetTimer(BleedOutTimer, this, &UBR_DamageReceiverComponent::BleedOut, 2.0f, false);
		return;
	}
	Eliminate();
}

void UBR_DamageReceiverComponent::StartRevive()
{
	if (IsServer() && bIsKnocked && !bIsDead)
	{
		bIsBeingRevived = true;
	}
}

void UBR_DamageReceiverComponent::CompleteRevive()
{
	if (!IsServer() || !bIsBeingRevived)
	{
		return;
	}
	bIsBeingRevived = false;
	bIsKnocked = false;
	Health = MaxHealth * 0.5f;
	GetWorld()->GetTimerManager().ClearTimer(BleedOutTimer);
}

void UBR_DamageReceiverComponent::CancelRevive()
{
	if (IsServer())
	{
		bIsBeingRevived = false;
	}
}

void UBR_DamageReceiverComponent::OnRep_Health() {}
void UBR_DamageReceiverComponent::OnRep_Shield() {}
void UBR_DamageReceiverComponent::OnRep_IsKnocked() {}
void UBR_DamageReceiverComponent::OnRep_IsDead() {}

void UBR_DamageReceiverComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UBR_DamageReceiverComponent, Health);
	DOREPLIFETIME(UBR_DamageReceiverComponent, Shield);
	DOREPLIFETIME(UBR_DamageReceiverComponent, bIsKnocked);
	DOREPLIFETIME(UBR_DamageReceiverComponent, bIsDead);
	DOREPLIFETIME(UBR_DamageReceiverComponent, bIsBeingRevived);
}
