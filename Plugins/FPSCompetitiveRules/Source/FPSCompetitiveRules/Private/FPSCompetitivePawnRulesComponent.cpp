#include "FPSCompetitivePawnRulesComponent.h"

#include "FPSCompetitivePlayerStateRulesComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"

UFPSCompetitivePawnRulesComponent::UFPSCompetitivePawnRulesComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(false);
}

void UFPSCompetitivePawnRulesComponent::ServerMarkDeadForCurrentRound()
{
	if (!HasAuthorityOwner())
	{
		return;
	}

	const APawn* Pawn = Cast<APawn>(GetOwner());
	if (!Pawn)
	{
		return;
	}

	APlayerState* PS = Pawn->GetPlayerState();
	if (!PS)
	{
		return;
	}

	if (UFPSCompetitivePlayerStateRulesComponent* Rules = PS->FindComponentByClass<UFPSCompetitivePlayerStateRulesComponent>())
	{
		Rules->ServerSetAliveThisRound(false);
	}
}

void UFPSCompetitivePawnRulesComponent::ServerMarkAliveForCurrentRound()
{
	if (!HasAuthorityOwner())
	{
		return;
	}

	const APawn* Pawn = Cast<APawn>(GetOwner());
	if (!Pawn)
	{
		return;
	}

	APlayerState* PS = Pawn->GetPlayerState();
	if (!PS)
	{
		return;
	}

	if (UFPSCompetitivePlayerStateRulesComponent* Rules = PS->FindComponentByClass<UFPSCompetitivePlayerStateRulesComponent>())
	{
		Rules->ServerSetAliveThisRound(true);
	}
}

bool UFPSCompetitivePawnRulesComponent::HasAuthorityOwner() const
{
	const AActor* OwnerActor = GetOwner();
	return OwnerActor && OwnerActor->HasAuthority();
}
