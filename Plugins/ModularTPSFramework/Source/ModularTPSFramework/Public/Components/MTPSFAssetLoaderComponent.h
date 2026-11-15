#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "UObject/SoftObjectPtr.h"
#include "MTPSFAssetLoaderComponent.generated.h"

struct FStreamableHandle;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FMTPSFOnAsyncAssetLoaded, FSoftObjectPath, AssetPath, UObject*, LoadedAsset);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMTPSFOnAsyncAssetLoadFailed, FSoftObjectPath, AssetPath);

UCLASS(ClassGroup = (ModularTPS), BlueprintType, Blueprintable, meta = (BlueprintSpawnableComponent))
class MODULARTPSFRAMEWORK_API UMTPSFAssetLoaderComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMTPSFAssetLoaderComponent();

	UPROPERTY(BlueprintAssignable, Category = "AssetLoader")
	FMTPSFOnAsyncAssetLoaded OnAsyncAssetLoaded;

	UPROPERTY(BlueprintAssignable, Category = "AssetLoader")
	FMTPSFOnAsyncAssetLoadFailed OnAsyncAssetLoadFailed;

	UFUNCTION(BlueprintCallable, Category = "AssetLoader")
	bool RequestAsyncLoadAsset(TSoftObjectPtr<UObject> AssetRef, bool bKeepInMemory);

	UFUNCTION(BlueprintCallable, Category = "AssetLoader")
	UObject* LoadAssetSynchronously(TSoftObjectPtr<UObject> AssetRef);

	UFUNCTION(BlueprintCallable, Category = "AssetLoader")
	bool UnloadAsset(TSoftObjectPtr<UObject> AssetRef);

	UFUNCTION(BlueprintCallable, Category = "AssetLoader")
	void UnloadAllTrackedAssets();

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void HandleAsyncLoadComplete(FSoftObjectPath AssetPath, bool bKeepInMemory);

	TMap<FSoftObjectPath, TSharedPtr<FStreamableHandle>> ActiveHandles;
};
