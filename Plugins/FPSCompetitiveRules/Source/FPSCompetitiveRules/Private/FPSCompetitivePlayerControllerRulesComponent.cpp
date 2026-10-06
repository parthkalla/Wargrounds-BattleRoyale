#include "FPSCompetitivePlayerControllerRulesComponent.h"

#include "FPSCompetitiveBuyMenuTypes.h"
#include "FPSCompetitiveModeRulesComponent.h"
#include "FPSCompetitivePlayerStateRulesComponent.h"

#include "Engine/DataTable.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
UFPSCompetitivePlayerControllerRulesComponent::UFPSCompetitivePlayerControllerRulesComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UFPSCompetitivePlayerControllerRulesComponent::BeginPlay()
{
	Super::BeginPlay();
}

void UFPSCompetitivePlayerControllerRulesComponent::RequestPurchase(FName BuyRowName)
{
	if (!BuyRowName.IsValid() || BuyRowName.IsNone())
	{
		OnPurchaseResult.Broadcast(false, BuyRowName, NSLOCTEXT("FPSCompetitive", "InvalidRow", "Invalid buy row."));
		return;
	}

	if (HasAuthorityOwner())
	{
		Server_RequestPurchase_Implementation(BuyRowName);
	}
	else
	{
		Server_RequestPurchase(BuyRowName);
	}
}

UDataTable* UFPSCompetitivePlayerControllerRulesComponent::ResolveBuyMenuTable() const
{
	if (BuyMenuTableOverride)
	{
		return BuyMenuTableOverride;
	}

	const APlayerController* PC = Cast<APlayerController>(GetOwner());
	if (!PC)
	{
		return nullptr;
	}

	const UWorld* World = PC->GetWorld();
	if (!World)
	{
		return nullptr;
	}

	const AGameStateBase* GS = World->GetGameState();
	if (!GS)
	{
		return nullptr;
	}

	if (const UFPSCompetitiveModeRulesComponent* Mode = GS->FindComponentByClass<UFPSCompetitiveModeRulesComponent>())
	{
		return Mode->GetBuyMenuTable();
	}

	return nullptr;
}

bool UFPSCompetitivePlayerControllerRulesComponent::Server_RequestPurchase_Validate(FName BuyRowName)
{
	return BuyRowName.IsValid() && !BuyRowName.IsNone();
}

void UFPSCompetitivePlayerControllerRulesComponent::Server_RequestPurchase_Implementation(FName BuyRowName)
{
	APlayerController* PC = Cast<APlayerController>(GetOwner());
	if (!PC)
	{
		return;
	}

	APlayerState* PS = PC->PlayerState;
	if (!PS)
	{
		Client_NotifyPurchaseResult(false, BuyRowName, NSLOCTEXT("FPSCompetitive", "NoPS", "No player state."));
		return;
	}

	UFPSCompetitivePlayerStateRulesComponent* PRules = PS->FindComponentByClass<UFPSCompetitivePlayerStateRulesComponent>();
	if (!PRules)
	{
		Client_NotifyPurchaseResult(false, BuyRowName, NSLOCTEXT("FPSCompetitive", "NoRulesComp", "Add UFPSCompetitivePlayerStateRulesComponent to PlayerState."));
		return;
	}

	UWorld* World = PC->GetWorld();
	if (!World)
	{
		Client_NotifyPurchaseResult(false, BuyRowName, NSLOCTEXT("FPSCompetitive", "NoWorld", "No world."));
		return;
	}

	AGameStateBase* GS = World->GetGameState();
	if (!GS)
	{
		Client_NotifyPurchaseResult(false, BuyRowName, NSLOCTEXT("FPSCompetitive", "NoGS", "No game state."));
		return;
	}

	UFPSCompetitiveModeRulesComponent* Mode = GS->FindComponentByClass<UFPSCompetitiveModeRulesComponent>();
	const EFPSCompetitiveMatchPhase Phase = Mode ? Mode->GetMatchPhase() : EFPSCompetitiveMatchPhase::WaitingToStart;

	const bool bPhaseAllowsBuy = bRestrictPurchasesToFreezeTimeOnly
		? (Phase == EFPSCompetitiveMatchPhase::FreezeTime)
		: ((Phase == EFPSCompetitiveMatchPhase::FreezeTime) || (bAllowPurchasesDuringRoundLive && Phase == EFPSCompetitiveMatchPhase::RoundLive));

	if (!bPhaseAllowsBuy)
	{
		Client_NotifyPurchaseResult(false, BuyRowName, NSLOCTEXT("FPSCompetitive", "WrongPhase", "Purchases are not allowed in this match phase."));
		return;
	}

	UDataTable* Table = ResolveBuyMenuTable();
	if (!Table)
	{
		Client_NotifyPurchaseResult(false, BuyRowName, NSLOCTEXT("FPSCompetitive", "NoTable", "No buy menu DataTable assigned."));
		return;
	}

	static const FString Ctx(TEXT("FPSCompetitivePurchaseContext"));
	FFPSCompetitiveBuyMenuItemRow* Row = Table->FindRow<FFPSCompetitiveBuyMenuItemRow>(BuyRowName, Ctx, false);
	if (!Row)
	{
		Client_NotifyPurchaseResult(false, BuyRowName, NSLOCTEXT("FPSCompetitive", "MissingRow", "Unknown buy row."));
		return;
	}

	const EFPSCompetitiveTeam Team = PRules->GetTeam();
	if (Row->AllowedTeam != EFPSCompetitiveTeam::None && Row->AllowedTeam != Team)
	{
		Client_NotifyPurchaseResult(false, BuyRowName, NSLOCTEXT("FPSCompetitive", "TeamDenied", "Your team cannot purchase this item."));
		return;
	}

	if (Row->Cost < 0 || !PRules->ServerTrySpendMoney(Row->Cost))
	{
		Client_NotifyPurchaseResult(false, BuyRowName, NSLOCTEXT("FPSCompetitive", "NoMoney", "Not enough money."));
		return;
	}

	Client_NotifyPurchaseResult(true, BuyRowName, Row->DisplayName);
}

void UFPSCompetitivePlayerControllerRulesComponent::Client_NotifyPurchaseResult_Implementation(bool bSuccess, FName BuyRowName, const FText& Message)
{
	OnPurchaseResult.Broadcast(bSuccess, BuyRowName, Message);
}

bool UFPSCompetitivePlayerControllerRulesComponent::HasAuthorityOwner() const
{
	const AActor* OwnerActor = GetOwner();
	return OwnerActor && OwnerActor->HasAuthority();
}
