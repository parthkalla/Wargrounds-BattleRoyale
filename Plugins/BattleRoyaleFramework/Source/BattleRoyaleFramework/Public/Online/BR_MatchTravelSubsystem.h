#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Shared/BR_Enums.h"
#include "BR_MatchTravelSubsystem.generated.h"

UCLASS()
class BATTLEROYALEFRAMEWORK_API UBR_MatchTravelSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Online")
	void TravelToBattleRoyaleMap(const FString& MapPath = TEXT("/Game/BattleRoyale/Maps/BattleRoyaleMap"));

	UFUNCTION(BlueprintCallable, Category = "BattleRoyale|Online")
	void SetPendingMode(EBR_GameModeType Mode, EBR_TeamSize TeamSize);

	UPROPERTY(BlueprintReadOnly, Category = "BattleRoyale|Online")
	EBR_GameModeType PendingMode = EBR_GameModeType::Classic;

	UPROPERTY(BlueprintReadOnly, Category = "BattleRoyale|Online")
	EBR_TeamSize PendingTeamSize = EBR_TeamSize::Solo;
};
