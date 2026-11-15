#include "Actors/MTPSFWeaponBase.h"

#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Data/DA_WeaponAttachmentDefinition.h"
#include "Data/DA_WeaponAttachmentSet.h"
#include "Data/MTPSFWeaponConfigRow.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "Net/UnrealNetwork.h"

AMTPSFWeaponBase::AMTPSFWeaponBase()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	bNetUseOwnerRelevancy = true;

	USceneComponent* RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(RootScene);
}

void AMTPSFWeaponBase::InitializeFromConfigRow(const FMTPSFWeaponConfigRow& ConfigRow)
{
	WeaponId = ConfigRow.WeaponId;
	CurrentSlot = ConfigRow.DefaultSlot;
	BehaviorConfig = ConfigRow.BehaviorConfig;
	AnimationSet = ConfigRow.AnimationSet;
	EffectsConfig = ConfigRow.EffectsConfig;
	AttachmentSet = ConfigRow.AttachmentSet;
	InitializeAttachmentsFromData(true);
}

bool AMTPSFWeaponBase::AttachToOwnerSocket(AActor* NewOwnerActor, const FName AttachSocketName)
{
	if (!NewOwnerActor)
	{
		return false;
	}

	USceneComponent* AttachParent = NewOwnerActor->GetRootComponent();
	if (const ACharacter* AsCharacter = Cast<ACharacter>(NewOwnerActor))
	{
		AttachParent = AsCharacter->GetMesh() ? AsCharacter->GetMesh() : AttachParent;
	}

	if (!AttachParent || !GetRootComponent())
	{
		return false;
	}

	SetOwner(NewOwnerActor);
	const FAttachmentTransformRules AttachRules(EAttachmentRule::SnapToTarget, true);
	GetRootComponent()->AttachToComponent(AttachParent, AttachRules, AttachSocketName);
	return true;
}

bool AMTPSFWeaponBase::EquipToActor(AActor* NewOwnerActor, const EMTPSFWeaponSlot SlotType, const FName AttachSocketName)
{
	if (!AttachToOwnerSocket(NewOwnerActor, AttachSocketName))
	{
		return false;
	}

	CurrentSlot = SlotType;

	OnWeaponEquipped.Broadcast(CurrentSlot);
	BP_OnWeaponEquipped(NewOwnerActor, CurrentSlot);
	return true;
}

void AMTPSFWeaponBase::UnequipFromOwner()
{
	AActor* OldOwnerActor = GetOwner();
	const EMTPSFWeaponSlot OldSlot = CurrentSlot;

	DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	SetOwner(nullptr);

	OnWeaponUnequipped.Broadcast(OldSlot);
	BP_OnWeaponUnequipped(OldOwnerActor, OldSlot);
}

void AMTPSFWeaponBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	ClearAllAttachments();
	Super::EndPlay(EndPlayReason);
}

bool AMTPSFWeaponBase::InitializeAttachmentsFromData(const bool bForceRebuild)
{
	if (bForceRebuild)
	{
		ClearAllAttachments();
	}

	if (AttachmentSet.IsNull())
	{
		return true;
	}

	UDA_WeaponAttachmentSet* AttachmentSetAsset = AttachmentSet.LoadSynchronous();
	if (!AttachmentSetAsset)
	{
		UE_LOG(LogTemp, Warning, TEXT("MTPSF Weapon (%s): AttachmentSet failed to load."), *GetNameSafe(this));
		return false;
	}

	bool bAllSucceeded = true;
	for (const TSoftObjectPtr<UDA_WeaponAttachmentDefinition>& AttachmentRef : AttachmentSetAsset->Attachments)
	{
		if (AttachmentRef.IsNull())
		{
			continue;
		}

		UDA_WeaponAttachmentDefinition* AttachmentDefinition = AttachmentRef.LoadSynchronous();
		if (!AttachmentDefinition)
		{
			bAllSucceeded = false;
			continue;
		}

		bAllSucceeded &= SpawnAndAttachDefinition(AttachmentDefinition, true);
	}

	RefreshReplicatedAttachmentIds();
	return bAllSucceeded;
}

void AMTPSFWeaponBase::ClearAllAttachments()
{
	for (TPair<FName, TObjectPtr<AActor>>& Pair : AttachmentActorsById)
	{
		if (AActor* AttachmentActor = Pair.Value.Get())
		{
			AttachmentActor->Destroy();
		}
	}

	AttachmentActorsById.Reset();
	AttachmentActorsByType.Reset();
	AttachmentTypeById.Reset();
	RefreshReplicatedAttachmentIds();
}

AActor* AMTPSFWeaponBase::GetAttachmentActorById(const FName AttachmentId) const
{
	if (const TObjectPtr<AActor>* FoundActor = AttachmentActorsById.Find(AttachmentId))
	{
		return FoundActor->Get();
	}

	return nullptr;
}

AActor* AMTPSFWeaponBase::GetAttachmentActorByType(const EMTPSFWeaponAttachmentType AttachmentType) const
{
	if (const TObjectPtr<AActor>* FoundActor = AttachmentActorsByType.Find(AttachmentType))
	{
		return FoundActor->Get();
	}

	return nullptr;
}

bool AMTPSFWeaponBase::HasAttachmentType(const EMTPSFWeaponAttachmentType AttachmentType) const
{
	return GetAttachmentActorByType(AttachmentType) != nullptr;
}

TArray<FName> AMTPSFWeaponBase::GetActiveAttachmentIds() const
{
	TArray<FName> AttachmentIds;
	AttachmentActorsById.GetKeys(AttachmentIds);
	return AttachmentIds;
}

bool AMTPSFWeaponBase::AddOrReplaceAttachmentById(const FName AttachmentId)
{
	UDA_WeaponAttachmentDefinition* DefinitionAsset = nullptr;
	if (!ResolveAttachmentDefinitionById(AttachmentId, DefinitionAsset) || !DefinitionAsset)
	{
		UE_LOG(LogTemp, Warning, TEXT("MTPSF Weapon (%s): AddOrReplaceAttachmentById failed for '%s' (definition missing)."), *GetNameSafe(this), *AttachmentId.ToString());
		return false;
	}

	const bool bResult = SpawnAndAttachDefinition(DefinitionAsset, true);
	RefreshReplicatedAttachmentIds();
	return bResult;
}

bool AMTPSFWeaponBase::RemoveAttachmentById(const FName AttachmentId, const bool bDestroyActor)
{
	TObjectPtr<AActor>* FoundActorPtr = AttachmentActorsById.Find(AttachmentId);
	if (!FoundActorPtr)
	{
		return false;
	}

	if (AActor* FoundActor = FoundActorPtr->Get())
	{
		if (bDestroyActor)
		{
			FoundActor->Destroy();
		}
		else
		{
			FoundActor->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
			FoundActor->SetOwner(nullptr);
			FoundActor->SetActorHiddenInGame(true);
			FoundActor->SetActorEnableCollision(false);
		}
	}

	const EMTPSFWeaponAttachmentType* AttachmentTypePtr = AttachmentTypeById.Find(AttachmentId);
	if (AttachmentTypePtr)
	{
		if (TObjectPtr<AActor>* TypeActorPtr = AttachmentActorsByType.Find(*AttachmentTypePtr))
		{
			if (*TypeActorPtr == *FoundActorPtr)
			{
				AttachmentActorsByType.Remove(*AttachmentTypePtr);
			}
		}

		AttachmentTypeById.Remove(AttachmentId);
	}

	AttachmentActorsById.Remove(AttachmentId);
	RefreshReplicatedAttachmentIds();
	return true;
}

void AMTPSFWeaponBase::RemoveAttachmentByTypeInternal(const EMTPSFWeaponAttachmentType AttachmentType, const bool bDestroyActor)
{
	AActor* ExistingActor = GetAttachmentActorByType(AttachmentType);
	if (!ExistingActor)
	{
		return;
	}

	FName FoundAttachmentId = NAME_None;
	for (const TPair<FName, TObjectPtr<AActor>>& Pair : AttachmentActorsById)
	{
		if (Pair.Value.Get() == ExistingActor)
		{
			FoundAttachmentId = Pair.Key;
			break;
		}
	}

	if (!FoundAttachmentId.IsNone())
	{
		RemoveAttachmentById(FoundAttachmentId, bDestroyActor);
	}
}

bool AMTPSFWeaponBase::ReplaceAttachmentType(const EMTPSFWeaponAttachmentType AttachmentType, const FName NewAttachmentId)
{
	RemoveAttachmentByTypeInternal(AttachmentType, true);
	return AddOrReplaceAttachmentById(NewAttachmentId);
}

bool AMTPSFWeaponBase::GetMuzzleTransform(FTransform& OutMuzzleTransform) const
{
	OutMuzzleTransform = GetActorTransform();

	const FName SocketName = MuzzleSocketName.IsNone() ? TEXT("Muzzle") : MuzzleSocketName;
	return GetSocketTransformByName(SocketName, OutMuzzleTransform);
}

bool AMTPSFWeaponBase::GetSocketTransformByName(const FName SocketName, FTransform& OutSocketTransform) const
{
	OutSocketTransform = GetActorTransform();

	if (SocketName.IsNone())
	{
		return false;
	}

	if (const USkeletalMeshComponent* SkeletalMeshComp = FindComponentByClass<USkeletalMeshComponent>())
	{
		if (SkeletalMeshComp->DoesSocketExist(SocketName))
		{
			OutSocketTransform = SkeletalMeshComp->GetSocketTransform(SocketName, RTS_World);
			return true;
		}
	}

	if (const UStaticMeshComponent* StaticMeshComp = FindComponentByClass<UStaticMeshComponent>())
	{
		if (StaticMeshComp->DoesSocketExist(SocketName))
		{
			OutSocketTransform = StaticMeshComp->GetSocketTransform(SocketName, RTS_World);
			return true;
		}
	}

	if (const USceneComponent* RootComp = GetRootComponent())
	{
		if (RootComp->DoesSocketExist(SocketName))
		{
			OutSocketTransform = RootComp->GetSocketTransform(SocketName, RTS_World);
			return true;
		}
	}

	return false;
}

USceneComponent* AMTPSFWeaponBase::GetAttachmentParentComponent() const
{
	if (USkeletalMeshComponent* SkeletalMeshComp = FindComponentByClass<USkeletalMeshComponent>())
	{
		return SkeletalMeshComp;
	}

	if (UStaticMeshComponent* StaticMeshComp = FindComponentByClass<UStaticMeshComponent>())
	{
		return StaticMeshComp;
	}

	return GetRootComponent();
}

bool AMTPSFWeaponBase::SpawnAndAttachDefinition(UDA_WeaponAttachmentDefinition* DefinitionAsset, const bool bReplaceSameType)
{
	if (!DefinitionAsset)
	{
		return false;
	}

	FName ResolvedAttachmentId = DefinitionAsset->AttachmentId;
	if (ResolvedAttachmentId.IsNone())
	{
		ResolvedAttachmentId = FName(*DefinitionAsset->GetName());
	}

	if (AActor* ExistingActor = GetAttachmentActorById(ResolvedAttachmentId))
	{
		return ExistingActor != nullptr;
	}

	if (bReplaceSameType)
	{
		RemoveAttachmentByTypeInternal(DefinitionAsset->AttachmentType, true);
	}

	if (DefinitionAsset->AttachmentActorClass.IsNull())
	{
		UE_LOG(LogTemp, Warning, TEXT("MTPSF Weapon (%s): Attachment '%s' has empty actor class."), *GetNameSafe(this), *ResolvedAttachmentId.ToString());
		return false;
	}

	UClass* AttachmentClass = DefinitionAsset->AttachmentActorClass.LoadSynchronous();
	if (!AttachmentClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("MTPSF Weapon (%s): Attachment '%s' class failed to load."), *GetNameSafe(this), *ResolvedAttachmentId.ToString());
		return false;
	}

	UWorld* World = GetWorld();
	USceneComponent* AttachmentParent = GetAttachmentParentComponent();
	if (!World || !AttachmentParent)
	{
		return false;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = this;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AActor* AttachmentActor = World->SpawnActor<AActor>(AttachmentClass, FTransform::Identity, SpawnParams);
	if (!AttachmentActor)
	{
		return false;
	}

	AttachmentActor->AttachToComponent(
		AttachmentParent,
		FAttachmentTransformRules(EAttachmentRule::SnapToTarget, true),
		DefinitionAsset->TargetSocketName);
	AttachmentActor->SetActorRelativeTransform(DefinitionAsset->RelativeTransformOffset);
	AttachmentActor->SetActorEnableCollision(DefinitionAsset->bEnableCollision);

	AttachmentActorsById.Add(ResolvedAttachmentId, AttachmentActor);
	AttachmentActorsByType.FindOrAdd(DefinitionAsset->AttachmentType, AttachmentActor);
	AttachmentTypeById.Add(ResolvedAttachmentId, DefinitionAsset->AttachmentType);
	BP_OnAttachmentSpawned(ResolvedAttachmentId, DefinitionAsset->AttachmentType, AttachmentActor);
	return true;
}

bool AMTPSFWeaponBase::ResolveAttachmentDefinitionById(const FName AttachmentId, UDA_WeaponAttachmentDefinition*& OutDefinitionAsset)
{
	OutDefinitionAsset = nullptr;

	if (AttachmentId.IsNone() || AttachmentSet.IsNull())
	{
		return false;
	}

	UDA_WeaponAttachmentSet* AttachmentSetAsset = AttachmentSet.LoadSynchronous();
	if (!AttachmentSetAsset)
	{
		return false;
	}

	for (const TSoftObjectPtr<UDA_WeaponAttachmentDefinition>& AttachmentRef : AttachmentSetAsset->Attachments)
	{
		if (AttachmentRef.IsNull())
		{
			continue;
		}

		UDA_WeaponAttachmentDefinition* DefinitionAsset = AttachmentRef.LoadSynchronous();
		if (!DefinitionAsset)
		{
			continue;
		}

		FName ResolvedAttachmentId = DefinitionAsset->AttachmentId;
		if (ResolvedAttachmentId.IsNone())
		{
			ResolvedAttachmentId = FName(*DefinitionAsset->GetName());
		}

		if (ResolvedAttachmentId == AttachmentId)
		{
			OutDefinitionAsset = DefinitionAsset;
			return true;
		}
	}

	return false;
}

void AMTPSFWeaponBase::RefreshReplicatedAttachmentIds()
{
	if (!HasAuthority() || !bReplicateAttachmentState)
	{
		return;
	}

	ReplicatedActiveAttachmentIds.Reset();
	for (const TPair<FName, TObjectPtr<AActor>>& Pair : AttachmentActorsById)
	{
		if (Pair.Value.Get() != nullptr)
		{
			ReplicatedActiveAttachmentIds.Add(Pair.Key);
		}
	}

	ReplicatedActiveAttachmentIds.Sort([](const FName& A, const FName& B)
	{
		return A.LexicalLess(B);
	});

	ForceNetUpdate();
}

void AMTPSFWeaponBase::OnRep_ReplicatedActiveAttachmentIds()
{
	if (HasAuthority() || !bReplicateAttachmentState)
	{
		return;
	}

	TSet<FName> DesiredIds(ReplicatedActiveAttachmentIds);
	TArray<FName> ExistingIds = GetActiveAttachmentIds();

	for (const FName& ExistingId : ExistingIds)
	{
		if (!DesiredIds.Contains(ExistingId))
		{
			RemoveAttachmentById(ExistingId, true);
		}
	}

	for (const FName& DesiredId : ReplicatedActiveAttachmentIds)
	{
		if (!AttachmentActorsById.Contains(DesiredId))
		{
			AddOrReplaceAttachmentById(DesiredId);
		}
	}
}

void AMTPSFWeaponBase::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AMTPSFWeaponBase, ReplicatedActiveAttachmentIds);
}
