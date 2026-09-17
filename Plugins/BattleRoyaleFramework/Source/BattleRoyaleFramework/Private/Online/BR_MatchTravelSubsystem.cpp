#include "Online/BR_MatchTravelSubsystem.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

void UBR_MatchTravelSubsystem::TravelToBattleRoyaleMap(const FString& MapPath)
{
	UGameInstance* GI = GetGameInstance();
	if (!GI)
	{
		return;
	}

	if (UWorld* World = GI->GetWorld())
	{
		if (APlayerController* PC = World->GetFirstPlayerController())
		{
			PC->ClientTravel(MapPath + TEXT("?listen"), TRAVEL_Absolute);
		}
	}
}

void UBR_MatchTravelSubsystem::SetPendingMode(EBR_GameModeType Mode, EBR_TeamSize TeamSize)
{
	PendingMode = Mode;
	PendingTeamSize = TeamSize;
}
