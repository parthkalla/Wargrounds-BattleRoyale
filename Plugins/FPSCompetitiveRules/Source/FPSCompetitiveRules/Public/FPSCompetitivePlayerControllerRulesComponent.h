#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "FPSCompetitiveRulesTypes.h"

class UDataTable;

#include "FPSCompetitivePlayerControllerRulesComponent.generated.h"

/**
 * Lives on PlayerController. Client -> server purchase requests validated against the GameState UFPSCompetitiveModeRulesComponent buy table.
 */
UCLASS(ClassGroup = (FPSCompetitive), BlueprintType, meta = (BlueprintSpawnableComponent))
class FPSCOMPETITIVERULES_API UFPSCompetitivePlayerControllerRulesComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UFPSCompetitivePlayerControllerRulesComponent();

	UPROPERTY(BlueprintAssignable, Category = "Competitive|Buy")
	FFPSCompetitiveOnPurchaseResult OnPurchaseResult;

	/** If set, overrides the table on UFPSCompetitiveModeRulesComponent for this controller only. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Competitive|Buy")
	UDataTable* BuyMenuTableOverride = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Competitive|Buy")
	bool bRestrictPurchasesToFreezeTimeOnly = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Competitive|Buy")
	bool bAllowPurchasesDuringRoundLive = false;

	/** Client or server: routes to server RPC when needed. */
	UFUNCTION(BlueprintCallable, Category = "Competitive|Buy")
	void RequestPurchase(FName BuyRowName);

	UFUNCTION(BlueprintPure, Category = "Competitive|Buy")
	UDataTable* ResolveBuyMenuTable() const;

protected:
	virtual void BeginPlay() override;

	UFUNCTION(Server, Reliable, WithValidation)
	void Server_RequestPurchase(FName BuyRowName);

	bool Server_RequestPurchase_Validate(FName BuyRowName);

	void Server_RequestPurchase_Implementation(FName BuyRowName);

	UFUNCTION(Client, Reliable)
	void Client_NotifyPurchaseResult(bool bSuccess, FName BuyRowName, const FText& Message);

	bool HasAuthorityOwner() const;
};
