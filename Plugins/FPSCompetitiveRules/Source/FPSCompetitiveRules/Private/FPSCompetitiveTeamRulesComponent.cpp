#include "FPSCompetitiveTeamRulesComponent.h"

#include "FPSCompetitivePlayerStateRulesComponent.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerState.h"

UFPSCompetitiveTeamRulesComponent::UFPSCompetitiveTeamRulesComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

TSubclassOf<APawn> UFPSCompetitiveTeamRulesComponent::GetPawnClassForTeam(EFPSCompetitiveTeam Team) const
{
	switch (Team)
	{
	case EFPSCompetitiveTeam::Terrorists:
		return TerroristPawnClass;
	case EFPSCompetitiveTeam::CounterTerrorists:
		return CounterTerroristPawnClass;
	default:
		return nullptr;
	}
}

void UFPSCompetitiveTeamRulesComponent::ServerAssignPlayerToTeam(APlayerState* PlayerState, EFPSCompetitiveTeam Team)
{
	if (!HasAuthorityOwner() || !PlayerState)
	{
		return;
	}

	if (UFPSCompetitivePlayerStateRulesComponent* Rules = PlayerState->FindComponentByClass<UFPSCompetitivePlayerStateRulesComponent>())
	{
		Rules->ServerSetTeam(Team);
	}
}

void UFPSCompetitiveTeamRulesComponent::ServerSwapAllPlayerTeams()
{
	if (!HasAuthorityOwner())
	{
		return;
	}

	AGameStateBase* GS = Cast<AGameStateBase>(GetOwner());
	if (!GS)
	{
		return;
	}

	for (APlayerState* PS : GS->PlayerArray)
	{
		if (!PS)
		{
			continue;
		}

		UFPSCompetitivePlayerStateRulesComponent* Rules = PS->FindComponentByClass<UFPSCompetitivePlayerStateRulesComponent>();
		if (!Rules)
		{
			continue;
		}

		const EFPSCompetitiveTeam T = Rules->GetTeam();
		if (T == EFPSCompetitiveTeam::Terrorists)
		{
			Rules->ServerSetTeam(EFPSCompetitiveTeam::CounterTerrorists);
		}
		else if (T == EFPSCompetitiveTeam::CounterTerrorists)
		{
			Rules->ServerSetTeam(EFPSCompetitiveTeam::Terrorists);
		}
	}
}

bool UFPSCompetitiveTeamRulesComponent::HasAuthorityOwner() const
{
	const AActor* OwnerActor = GetOwner();
	return OwnerActor && OwnerActor->HasAuthority();
}
