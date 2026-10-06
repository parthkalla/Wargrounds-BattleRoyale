#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Data/MTPSFTypes.h"
#include "MTPSFWeaponBase.generated.h"

class UDA_WeaponAnimationSet;
class UDA_WeaponAttachmentSet;
class UDA_WeaponBehaviorConfig;
class UDA_WeaponEffectsConfig;
class UDA_WeaponAttachmentDefinition;
class FLifetimeProperty;
class USceneComponent;
struct FMTPSFWeaponConfigRow;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMTPSFOnWeaponActorEquipped, EMTPSFWeaponSlot, SlotType);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMTPSFOnWeaponActorUnequipped, EMTPSFWeaponSlot, SlotType);

UCLASS(Abstract, BlueprintType, Blueprintable)
class MODULARTPSFRAMEWORK_API AMTPSFWeaponBase : public AActor
{
	GENERATED_BODY()

public:
	AMTPSFWeaponBase();

	UPROPERTY(BlueprintAssignable, Category = "Weapon")
	FMTPSFOnWeaponActorEquipped OnWeaponEquipped;

	UPROPERTY(BlueprintAssignable, Category = "Weapon")
	FMTPSFOnWeaponActorUnequipped OnWeaponUnequipped;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weapon")
	FName WeaponId = NAME_None;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weapon")
	EMTPSFWeaponSlot CurrentSlot = EMTPSFWeaponSlot::PrimaryA;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon|Data")
	TSoftObjectPtr<UDA_WeaponBehaviorConfig> BehaviorConfig;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon|Data")
	TSoftObjectPtr<UDA_WeaponAnimationSet> AnimationSet;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon|Data")
	TSoftObjectPtr<UDA_WeaponEffectsConfig> EffectsConfig;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon|Data")
	TSoftObjectPtr<UDA_WeaponAttachmentSet> AttachmentSet;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon|Sockets")
	FName MuzzleSocketName = TEXT("Muzzle");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon|Attachments|Network")
	bool bReplicateAttachmentState = true;

	UFUNCTION(BlueprintCallable, Category = "Weapon")
	virtual void InitializeFromConfigRow(const FMTPSFWeaponConfigRow& ConfigRow);

	UFUNCTION(BlueprintCallable, Category = "Weapon")
	virtual bool AttachToOwnerSocket(AActor* NewOwnerActor, FName AttachSocketName);

	UFUNCTION(BlueprintCallable, Category = "Weapon")
	virtual bool EquipToActor(AActor* NewOwnerActor, EMTPSFWeaponSlot SlotType, FName AttachSocketName);

	UFUNCTION(BlueprintCallable, Category = "Weapon")
	virtual void UnequipFromOwner();

	UFUNCTION(BlueprintCallable, Category = "Weapon|Attachments")
	virtual bool InitializeAttachmentsFromData(bool bForceRebuild = false);

	UFUNCTION(BlueprintCallable, Category = "Weapon|Attachments")
	virtual void ClearAllAttachments();

	UFUNCTION(BlueprintCallable, Category = "Weapon|Attachments")
	bool AddOrReplaceAttachmentById(FName AttachmentId);

	UFUNCTION(BlueprintCallable, Category = "Weapon|Attachments")
	bool RemoveAttachmentById(FName AttachmentId, bool bDestroyActor = true);

	UFUNCTION(BlueprintCallable, Category = "Weapon|Attachments")
	bool ReplaceAttachmentType(EMTPSFWeaponAttachmentType AttachmentType, FName NewAttachmentId);

	UFUNCTION(BlueprintCallable, Category = "Weapon|Attachments")
	AActor* GetAttachmentActorById(FName AttachmentId) const;

	UFUNCTION(BlueprintCallable, Category = "Weapon|Attachments")
	AActor* GetAttachmentActorByType(EMTPSFWeaponAttachmentType AttachmentType) const;

	UFUNCTION(BlueprintPure, Category = "Weapon|Attachments")
	bool HasAttachmentType(EMTPSFWeaponAttachmentType AttachmentType) const;

	UFUNCTION(BlueprintPure, Category = "Weapon|Attachments")
	TArray<FName> GetActiveAttachmentIds() const;

	UFUNCTION(BlueprintCallable, Category = "Weapon|Sockets")
	virtual bool GetMuzzleTransform(FTransform& OutMuzzleTransform) const;

	UFUNCTION(BlueprintCallable, Category = "Weapon|Sockets")
	virtual bool GetSocketTransformByName(FName SocketName, FTransform& OutSocketTransform) const;

	UFUNCTION(BlueprintImplementableEvent, Category = "Weapon")
	void BP_OnWeaponEquipped(AActor* NewOwnerActor, EMTPSFWeaponSlot SlotType);

	UFUNCTION(BlueprintImplementableEvent, Category = "Weapon")
	void BP_OnWeaponUnequipped(AActor* OldOwnerActor, EMTPSFWeaponSlot SlotType);

	UFUNCTION(BlueprintImplementableEvent, Category = "Weapon|Attachments")
	void BP_OnAttachmentSpawned(FName AttachmentId, EMTPSFWeaponAttachmentType AttachmentType, AActor* AttachmentActor);

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	USceneComponent* GetAttachmentParentComponent() const;
	bool SpawnAndAttachDefinition(UDA_WeaponAttachmentDefinition* DefinitionAsset, bool bReplaceSameType);
	bool ResolveAttachmentDefinitionById(FName AttachmentId, UDA_WeaponAttachmentDefinition*& OutDefinitionAsset);
	void RefreshReplicatedAttachmentIds();
	void RemoveAttachmentByTypeInternal(EMTPSFWeaponAttachmentType AttachmentType, bool bDestroyActor);

	UFUNCTION()
	void OnRep_ReplicatedActiveAttachmentIds();

	UPROPERTY(Transient, VisibleAnywhere, BlueprintReadOnly, Category = "Weapon|Attachments")
	TMap<FName, TObjectPtr<AActor>> AttachmentActorsById;

	UPROPERTY(Transient, VisibleAnywhere, BlueprintReadOnly, Category = "Weapon|Attachments")
	TMap<EMTPSFWeaponAttachmentType, TObjectPtr<AActor>> AttachmentActorsByType;

	UPROPERTY(Transient)
	TMap<FName, EMTPSFWeaponAttachmentType> AttachmentTypeById;

	UPROPERTY(ReplicatedUsing = OnRep_ReplicatedActiveAttachmentIds)
	TArray<FName> ReplicatedActiveAttachmentIds;
};
