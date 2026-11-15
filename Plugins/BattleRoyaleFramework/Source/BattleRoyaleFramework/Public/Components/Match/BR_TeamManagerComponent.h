#pragma once

#include "CoreMinimal.h"
#include "Core/BR_ComponentBase.h"
#include "Shared/BR_Enums.h"
#include "BR_TeamManagerComponent.generated.h"

class ABR_PlayerState;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FBRTeamsAssignedSignature);

UCLASS(Blueprintable, BlueprintType, ClassGroup = (BattleRoyale), meta = (BlueprintSpawnableComponent))
class BATTLEROYALEFRAMEWORK_API UBR_TeamManagerComponent : public UBR_ComponentBase
{
	GENERATED_BODY()

public:
	UBR_TeamManagerComponent(const FObjectInitializer& ObjectInitializer);

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Teams")
	void AssignTeams(EBR_TeamSize TeamSize);

	UFUNCTION(BlueprintPure, Category = "BattleRoyale|Teams")
	int32 GetAliveTeamCount() const;

	UFUNCTION(BlueprintPure, Category = "BattleRoyale|Teams")
	TArray<APlayerState*> GetTeammates(APlayerState* Player) const;

	UFUNCTION(BlueprintPure, Category = "BattleRoyale|Teams")
	APlayerState* GetFirstAliveMemberOfLastTeam() const;

	UPROPERTY(BlueprintAssignable, Category = "BattleRoyale|Teams")
	FBRTeamsAssignedSignature OnTeamsAssigned;

	/** Team mode picked in the lobby (BR.TeamMode), or RulesSize when none was picked. */
	static EBR_TeamSize ResolveTeamSize(EBR_TeamSize RulesSize);
	static void SetTeamModeOverride(EBR_TeamSize TeamSize);
};
