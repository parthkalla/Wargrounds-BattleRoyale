#include "Components/MTPSFAssetLoaderComponent.h"

#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"

UMTPSFAssetLoaderComponent::UMTPSFAssetLoaderComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

bool UMTPSFAssetLoaderComponent::RequestAsyncLoadAsset(TSoftObjectPtr<UObject> AssetRef, const bool bKeepInMemory)
{
	const FSoftObjectPath AssetPath = AssetRef.ToSoftObjectPath();
	if (!AssetPath.IsValid())
	{
		return false;
	}

	FStreamableManager& StreamableManager = UAssetManager::GetStreamableManager();
	TSharedPtr<FStreamableHandle> Handle = StreamableManager.RequestAsyncLoad(
		AssetPath,
		FStreamableDelegate::CreateUObject(this, &UMTPSFAssetLoaderComponent::HandleAsyncLoadComplete, AssetPath, bKeepInMemory));

	if (!Handle.IsValid())
	{
		OnAsyncAssetLoadFailed.Broadcast(AssetPath);
		return false;
	}

	ActiveHandles.Add(AssetPath, Handle);
	return true;
}

UObject* UMTPSFAssetLoaderComponent::LoadAssetSynchronously(TSoftObjectPtr<UObject> AssetRef)
{
	const FSoftObjectPath AssetPath = AssetRef.ToSoftObjectPath();
	if (!AssetPath.IsValid())
	{
		return nullptr;
	}

	return UAssetManager::GetStreamableManager().LoadSynchronous(AssetPath, false);
}

bool UMTPSFAssetLoaderComponent::UnloadAsset(TSoftObjectPtr<UObject> AssetRef)
{
	const FSoftObjectPath AssetPath = AssetRef.ToSoftObjectPath();
	if (!AssetPath.IsValid())
	{
		return false;
	}

	if (TSharedPtr<FStreamableHandle>* HandlePtr = ActiveHandles.Find(AssetPath))
	{
		if (HandlePtr->IsValid())
		{
			(*HandlePtr)->ReleaseHandle();
		}

		ActiveHandles.Remove(AssetPath);
		return true;
	}

	return false;
}

void UMTPSFAssetLoaderComponent::UnloadAllTrackedAssets()
{
	for (TPair<FSoftObjectPath, TSharedPtr<FStreamableHandle>>& Pair : ActiveHandles)
	{
		if (Pair.Value.IsValid())
		{
			Pair.Value->ReleaseHandle();
		}
	}

	ActiveHandles.Empty();
}

void UMTPSFAssetLoaderComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UnloadAllTrackedAssets();
	Super::EndPlay(EndPlayReason);
}

void UMTPSFAssetLoaderComponent::HandleAsyncLoadComplete(const FSoftObjectPath AssetPath, const bool bKeepInMemory)
{
	UObject* LoadedAsset = AssetPath.ResolveObject();
	if (!LoadedAsset)
	{
		LoadedAsset = AssetPath.TryLoad();
	}

	if (LoadedAsset)
	{
		OnAsyncAssetLoaded.Broadcast(AssetPath, LoadedAsset);

		if (!bKeepInMemory)
		{
			if (TSharedPtr<FStreamableHandle>* HandlePtr = ActiveHandles.Find(AssetPath))
			{
				if (HandlePtr->IsValid())
				{
					(*HandlePtr)->ReleaseHandle();
				}
			}

			ActiveHandles.Remove(AssetPath);
		}
		return;
	}

	OnAsyncAssetLoadFailed.Broadcast(AssetPath);
	ActiveHandles.Remove(AssetPath);
}
