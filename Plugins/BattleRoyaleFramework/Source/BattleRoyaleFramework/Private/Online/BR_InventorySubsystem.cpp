#include "Online/BR_InventorySubsystem.h"

#include "Kismet/GameplayStatics.h"
#include "Interfaces/OnlineIdentityInterface.h"
#include "Interfaces/OnlineUserCloudInterface.h"
#include "Online/BR_OnlineProvider.h"
#include "OnlineSubsystem.h"

DEFINE_LOG_CATEGORY_STATIC(LogBRInventory, Log, All);

namespace BRInventory
{
	static const TCHAR* SaveSlot = TEXT("WargroundsInventory_Local");
	static const FString CloudFile = TEXT("wargrounds_inventory_v1.sav");
}

UBR_PlayerInventorySubsystem* UBR_PlayerInventorySubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<UBR_PlayerInventorySubsystem>() : nullptr;
}

TArray<FBR_LocalItemDefinition> UBR_PlayerInventorySubsystem::BuildCatalog()
{
	return {
		{ TEXT("recon_helmet"), TEXT("RECON HELMET"), TEXT("HEADGEAR"), 0, false },
		{ TEXT("iron_harbor_vest"), TEXT("IRON HARBOR VEST"), TEXT("ARMOR"), 800, false },
		{ TEXT("wargrounds_pack"), TEXT("WARGROUNDS PACK"), TEXT("BACKPACK"), 0, false },
		{ TEXT("tactical_gloves"), TEXT("TACTICAL GLOVES"), TEXT("GLOVES"), 0, false },
		{ TEXT("starter_crate"), TEXT("STARTER CRATE"), TEXT("CRATE"), 300, true },
		{ TEXT("iron_harbor_crate"), TEXT("IRON HARBOR CRATE"), TEXT("CRATE"), 600, true },
		{ TEXT("season_one_crate"), TEXT("SEASON 1 CRATE"), TEXT("CRATE"), 900, true }
	};
}

void UBR_PlayerInventorySubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Catalog = BuildCatalog();
	SaveGame = Cast<UBR_InventorySaveGame>(UGameplayStatics::LoadGameFromSlot(BRInventory::SaveSlot, 0));
	if (!SaveGame)
	{
		SaveGame = Cast<UBR_InventorySaveGame>(UGameplayStatics::CreateSaveGameObject(UBR_InventorySaveGame::StaticClass()));
		SaveGame->OwnedItemIds = { TEXT("recon_helmet"), TEXT("wargrounds_pack"), TEXT("tactical_gloves") };
		SaveGame->EquippedItemId = TEXT("recon_helmet");
	}
	LoadFromEOS();
}

void UBR_PlayerInventorySubsystem::Deinitialize()
{
	SaveInventory();
	if (TSharedPtr<IOnlineUserCloud, ESPMode::ThreadSafe> Cloud = GetUserCloud())
	{
		if (ReadHandle.IsValid()) Cloud->ClearOnReadUserFileCompleteDelegate_Handle(ReadHandle);
		if (WriteHandle.IsValid()) Cloud->ClearOnWriteUserFileCompleteDelegate_Handle(WriteHandle);
	}
	Super::Deinitialize();
}

TSharedPtr<IOnlineUserCloud, ESPMode::ThreadSafe> UBR_PlayerInventorySubsystem::GetUserCloud() const
{
	IOnlineSubsystem* OSS = FBROnlineProvider::GetActive();
	return OSS ? OSS->GetUserCloudInterface() : nullptr;
}

void UBR_PlayerInventorySubsystem::LoadFromEOS()
{
	IOnlineSubsystem* OSS = FBROnlineProvider::GetActive();
	const FString Provider = OSS ? OSS->GetSubsystemName().ToString() : FString();
	bEOSStorageAvailable = Provider.Equals(TEXT("EOK"), ESearchCase::IgnoreCase) || Provider.Equals(TEXT("EOS"), ESearchCase::IgnoreCase) || Provider.Equals(TEXT("EOSPlus"), ESearchCase::IgnoreCase);
	TSharedPtr<IOnlineUserCloud, ESPMode::ThreadSafe> Cloud = GetUserCloud();
	IOnlineIdentityPtr Identity = OSS ? OSS->GetIdentityInterface() : nullptr;
	if (!bEOSStorageAvailable || !Cloud.IsValid() || !Identity.IsValid() || Identity->GetLoginStatus(0) != ELoginStatus::LoggedIn)
	{
		UE_LOG(LogBRInventory, Display, TEXT("Inventory: using local fallback until EOS login and Player Data Storage are available"));
		return;
	}
	ReadHandle = Cloud->AddOnReadUserFileCompleteDelegate_Handle(FOnReadUserFileCompleteDelegate::CreateUObject(this, &UBR_PlayerInventorySubsystem::OnReadUserFileComplete));
	Cloud->ReadUserFile(*Identity->GetUniquePlayerId(0), BRInventory::CloudFile);
}

void UBR_PlayerInventorySubsystem::ReloadInventoryFromEOS()
{
	LoadFromEOS();
}

void UBR_PlayerInventorySubsystem::OnReadUserFileComplete(bool bSuccess, const FUniqueNetId& UserId, const FString& FileName)
{
	TSharedPtr<IOnlineUserCloud, ESPMode::ThreadSafe> Cloud = GetUserCloud();
	if (!bSuccess || !Cloud.IsValid() || !SaveGame)
	{
		UE_LOG(LogBRInventory, Warning, TEXT("Inventory EOS load failed; local data remains active"));
		return;
	}
	TArray<uint8> Bytes;
	if (!Cloud->GetFileContents(UserId, FileName, Bytes) || Bytes.Num() == 0)
	{
		SaveToEOS();
		return;
	}
	USaveGame* Loaded = UGameplayStatics::LoadGameFromMemory(Bytes);
	if (UBR_InventorySaveGame* Inventory = Cast<UBR_InventorySaveGame>(Loaded))
	{
		SaveGame = Inventory;
		bLoadedFromEOS = true;
		UE_LOG(LogBRInventory, Display, TEXT("Inventory loaded from EOS Player Data Storage"));
	}
}

void UBR_PlayerInventorySubsystem::SaveLocal()
{
	if (SaveGame)
	{
		UGameplayStatics::SaveGameToSlot(SaveGame, BRInventory::SaveSlot, 0);
	}
}

void UBR_PlayerInventorySubsystem::SaveToEOS()
{
	TSharedPtr<IOnlineUserCloud, ESPMode::ThreadSafe> Cloud = GetUserCloud();
	IOnlineSubsystem* OSS = FBROnlineProvider::GetActive();
	IOnlineIdentityPtr Identity = OSS ? OSS->GetIdentityInterface() : nullptr;
	if (!bEOSStorageAvailable || !Cloud.IsValid() || !Identity.IsValid() || !SaveGame || Identity->GetLoginStatus(0) != ELoginStatus::LoggedIn)
	{
		return;
	}
	TArray<uint8> Bytes;
	if (!UGameplayStatics::SaveGameToMemory(SaveGame, Bytes))
	{
		return;
	}
	WriteHandle = Cloud->AddOnWriteUserFileCompleteDelegate_Handle(FOnWriteUserFileCompleteDelegate::CreateUObject(this, &UBR_PlayerInventorySubsystem::OnWriteUserFileComplete));
	Cloud->WriteUserFile(*Identity->GetUniquePlayerId(0), BRInventory::CloudFile, Bytes);
}

void UBR_PlayerInventorySubsystem::OnWriteUserFileComplete(bool bSuccess, const FUniqueNetId& UserId, const FString& FileName)
{
	UE_LOG(LogBRInventory, Display, TEXT("Inventory EOS save %s"), bSuccess ? TEXT("succeeded") : TEXT("failed"));
}

void UBR_PlayerInventorySubsystem::SaveInventory()
{
	SaveLocal();
	SaveToEOS();
}

const FBR_LocalItemDefinition* UBR_PlayerInventorySubsystem::FindItem(const FString& ItemId) const
{
	return Catalog.FindByPredicate([&ItemId](const FBR_LocalItemDefinition& Item) { return Item.ItemId.Equals(ItemId, ESearchCase::IgnoreCase); });
}

TArray<FBR_LocalItemDefinition> UBR_PlayerInventorySubsystem::GetLocalCatalog() const { return Catalog; }
bool UBR_PlayerInventorySubsystem::IsItemOwned(const FString& ItemId) const { return SaveGame && SaveGame->OwnedItemIds.Contains(ItemId); }
TArray<FString> UBR_PlayerInventorySubsystem::GetOwnedItemIds() const { return SaveGame ? SaveGame->OwnedItemIds : TArray<FString>(); }
FString UBR_PlayerInventorySubsystem::GetEquippedItemId() const { return SaveGame ? SaveGame->EquippedItemId : FString(); }
int32 UBR_PlayerInventorySubsystem::GetGold() const { return SaveGame ? SaveGame->Gold : 0; }
int32 UBR_PlayerInventorySubsystem::GetBattlePoints() const { return SaveGame ? SaveGame->BattlePoints : 0; }
int32 UBR_PlayerInventorySubsystem::GetCrates() const { return SaveGame ? SaveGame->Crates : 0; }
bool UBR_PlayerInventorySubsystem::IsUsingEOSStorage() const { return bEOSStorageAvailable && bLoadedFromEOS; }

bool UBR_PlayerInventorySubsystem::EquipItem(const FString& ItemId)
{
	if (!SaveGame || !IsItemOwned(ItemId) || !FindItem(ItemId)) return false;
	SaveGame->EquippedItemId = ItemId;
	SaveInventory();
	return true;
}

bool UBR_PlayerInventorySubsystem::PurchaseLocalItem(const FString& ItemId)
{
	const FBR_LocalItemDefinition* Item = FindItem(ItemId);
	if (!SaveGame || !Item || Item->bCrate == false || SaveGame->Gold < Item->Price || IsItemOwned(ItemId)) return false;
	SaveGame->Gold -= Item->Price;
	SaveGame->OwnedItemIds.AddUnique(ItemId);
	++SaveGame->Crates;
	SaveInventory();
	return true;
}

FString UBR_PlayerInventorySubsystem::OpenLocalCrate(const FString& CrateId)
{
	if (!SaveGame || SaveGame->Crates <= 0 || !FindItem(CrateId)) return FString();
	--SaveGame->Crates;
	const FString Reward = SaveGame->OwnedItemIds.Contains(TEXT("iron_harbor_vest")) ? TEXT("tactical_gloves") : TEXT("iron_harbor_vest");
	SaveGame->OwnedItemIds.AddUnique(Reward);
	SaveInventory();
	return Reward;
}
