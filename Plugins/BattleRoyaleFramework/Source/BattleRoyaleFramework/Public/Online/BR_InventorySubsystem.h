#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "BR_InventorySubsystem.generated.h"

class FUniqueNetId;
class IOnlineUserCloud;

USTRUCT(BlueprintType)
struct FBR_LocalItemDefinition
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Battle Royale|Inventory")
	FString ItemId;
	UPROPERTY(BlueprintReadOnly, Category = "Battle Royale|Inventory")
	FString DisplayName;
	UPROPERTY(BlueprintReadOnly, Category = "Battle Royale|Inventory")
	FString Category;
	UPROPERTY(BlueprintReadOnly, Category = "Battle Royale|Inventory")
	int32 Price = 0;
	UPROPERTY(BlueprintReadOnly, Category = "Battle Royale|Inventory")
	bool bCrate = false;
};

UCLASS()
class BATTLEROYALEFRAMEWORK_API UBR_InventorySaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY()
	TArray<FString> OwnedItemIds;
	UPROPERTY()
	FString EquippedItemId;
	UPROPERTY()
	int32 Gold = 1200;
	UPROPERTY()
	int32 BattlePoints = 24580;
	UPROPERTY()
	int32 Crates = 3;
};

/** Local catalog with EOS Player Data Storage persistence for ownership and loadout. */
UCLASS()
class BATTLEROYALEFRAMEWORK_API UBR_PlayerInventorySubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	static UBR_PlayerInventorySubsystem* Get(const UObject* WorldContext);

	UFUNCTION(BlueprintPure, Category = "Battle Royale|Inventory")
	TArray<FBR_LocalItemDefinition> GetLocalCatalog() const;
	UFUNCTION(BlueprintPure, Category = "Battle Royale|Inventory")
	bool IsItemOwned(const FString& ItemId) const;
	UFUNCTION(BlueprintPure, Category = "Battle Royale|Inventory")
	TArray<FString> GetOwnedItemIds() const;
	UFUNCTION(BlueprintPure, Category = "Battle Royale|Inventory")
	FString GetEquippedItemId() const;
	UFUNCTION(BlueprintPure, Category = "Battle Royale|Inventory")
	int32 GetGold() const;
	UFUNCTION(BlueprintPure, Category = "Battle Royale|Inventory")
	int32 GetBattlePoints() const;
	UFUNCTION(BlueprintPure, Category = "Battle Royale|Inventory")
	int32 GetCrates() const;
	UFUNCTION(BlueprintPure, Category = "Battle Royale|Inventory")
	bool IsUsingEOSStorage() const;

	UFUNCTION(BlueprintCallable, Category = "Battle Royale|Inventory")
	bool EquipItem(const FString& ItemId);
	UFUNCTION(BlueprintCallable, Category = "Battle Royale|Inventory")
	bool PurchaseLocalItem(const FString& ItemId);
	UFUNCTION(BlueprintCallable, Category = "Battle Royale|Inventory")
	FString OpenLocalCrate(const FString& CrateId);
	UFUNCTION(BlueprintCallable, Category = "Battle Royale|Inventory")
	void SaveInventory();
	UFUNCTION(BlueprintCallable, Category = "Battle Royale|Inventory")
	void ReloadInventoryFromEOS();

private:
	static TArray<FBR_LocalItemDefinition> BuildCatalog();
	const FBR_LocalItemDefinition* FindItem(const FString& ItemId) const;
	void SaveLocal();
	void SaveToEOS();
	void LoadFromEOS();
	void OnReadUserFileComplete(bool bSuccess, const FUniqueNetId& UserId, const FString& FileName);
	void OnWriteUserFileComplete(bool bSuccess, const FUniqueNetId& UserId, const FString& FileName);
	TSharedPtr<IOnlineUserCloud, ESPMode::ThreadSafe> GetUserCloud() const;

	UPROPERTY()
	TObjectPtr<UBR_InventorySaveGame> SaveGame;
	TArray<FBR_LocalItemDefinition> Catalog;
	FDelegateHandle ReadHandle;
	FDelegateHandle WriteHandle;
	bool bEOSStorageAvailable = false;
	bool bLoadedFromEOS = false;
};
