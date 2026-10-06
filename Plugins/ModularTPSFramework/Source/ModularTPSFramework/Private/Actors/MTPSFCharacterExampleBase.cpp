#include "Actors/MTPSFCharacterExampleBase.h"

#include "Components/MTPSFCameraRigComponent.h"
#include "Components/MTPSFAnimationEffectsComponent.h"
#include "Components/MTPSFAssetLoaderComponent.h"
#include "Components/MTPSFCharacterFrameworkComponent.h"
#include "Components/MTPSFCombatComponent.h"
#include "Components/MTPSFInventoryComponent.h"
#include "Components/MTPSFMantleComponent.h"
#include "Components/MTPSFWeaponComponent.h"
#include "Net/UnrealNetwork.h"

void AMTPSFCharacterExampleBase::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AMTPSFCharacterExampleBase, CurrentHealth);
}

void AMTPSFCharacterExampleBase::OnRep_CurrentHealth()
{
	if (LastReplicatedHealthForNet < 0.0f)
	{
		LastReplicatedHealthForNet = CurrentHealth;
		return;
	}

	const float Previous = LastReplicatedHealthForNet;
	LastReplicatedHealthForNet = CurrentHealth;

	const float Delta = CurrentHealth - Previous;
	if (!FMath::IsNearlyZero(Delta))
	{
		OnHealthChanged.Broadcast(CurrentHealth, Delta);
	}

	if (CurrentHealth <= 0.0f && Previous > 0.0f)
	{
		BP_OnDeath();
	}
}

AMTPSFCharacterExampleBase::AMTPSFCharacterExampleBase()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	SetReplicateMovement(true);

	FrameworkComponent = CreateDefaultSubobject<UMTPSFCharacterFrameworkComponent>(TEXT("MTPSF_Framework"));
	WeaponComponent = CreateDefaultSubobject<UMTPSFWeaponComponent>(TEXT("MTPSF_Weapon"));
	InventoryComponent = CreateDefaultSubobject<UMTPSFInventoryComponent>(TEXT("MTPSF_Inventory"));
	CombatComponent = CreateDefaultSubobject<UMTPSFCombatComponent>(TEXT("MTPSF_Combat"));
	MantleComponent = CreateDefaultSubobject<UMTPSFMantleComponent>(TEXT("MTPSF_Mantle"));
	AssetLoaderComponent = CreateDefaultSubobject<UMTPSFAssetLoaderComponent>(TEXT("MTPSF_AssetLoader"));
	AnimationEffectsComponent = CreateDefaultSubobject<UMTPSFAnimationEffectsComponent>(TEXT("MTPSF_AnimFx"));

	FrameworkComponent->bAutoInitializeOnBeginPlay = true;
	FrameworkComponent->bAutoCreateMissingComponents = true;
	FrameworkComponent->bTreatPresentationComponentsAsOptional = true;
}

void AMTPSFCharacterExampleBase::BeginPlay()
{
	Super::BeginPlay();

	CurrentHealth = FMath::Clamp(CurrentHealth, 0.0f, MaxHealth);
	if (!InitializeTPSFramework())
	{
		UE_LOG(LogTemp, Warning, TEXT("MTPSF: Framework initialization failed on %s. Input wrappers may not work until resolved."), *GetName());
	}

	if (UMTPSFInventoryComponent* InventoryComp = GetInventoryComponent())
	{
		InventoryComp->RegisterBridgeTarget(this);
	}

	BP_OnFrameworkReady();
}

void AMTPSFCharacterExampleBase::PawnClientRestart()
{
	Super::PawnClientRestart();

	if (UMTPSFCameraRigComponent* CameraRig = FindComponentByClass<UMTPSFCameraRigComponent>())
	{
		CameraRig->RequestAlignLocalControlYawToPawn();
	}
}

bool AMTPSFCharacterExampleBase::InitializeTPSFramework()
{
	return FrameworkComponent && FrameworkComponent->InitializeFramework();
}

UMTPSFWeaponComponent* AMTPSFCharacterExampleBase::GetWeaponComponent() const
{
	if (FrameworkComponent && FrameworkComponent->GetWeaponComponent())
	{
		return FrameworkComponent->GetWeaponComponent();
	}

	return WeaponComponent.Get();
}

UMTPSFCombatComponent* AMTPSFCharacterExampleBase::GetCombatComponent() const
{
	if (FrameworkComponent && FrameworkComponent->GetCombatComponent())
	{
		return FrameworkComponent->GetCombatComponent();
	}

	return CombatComponent.Get();
}

UMTPSFInventoryComponent* AMTPSFCharacterExampleBase::GetInventoryComponent() const
{
	if (FrameworkComponent && FrameworkComponent->GetInventoryComponent())
	{
		return FrameworkComponent->GetInventoryComponent();
	}

	return InventoryComponent.Get();
}

UMTPSFMantleComponent* AMTPSFCharacterExampleBase::GetMantleComponent() const
{
	if (FrameworkComponent && FrameworkComponent->GetMantleComponent())
	{
		return FrameworkComponent->GetMantleComponent();
	}

	return MantleComponent.Get();
}

bool AMTPSFCharacterExampleBase::Input_StartFire()
{
	InitializeTPSFramework();

	if (UMTPSFCombatComponent* CombatComp = GetCombatComponent())
	{
		return CombatComp->StartFire();
	}

	return false;
}

void AMTPSFCharacterExampleBase::Input_StopFire()
{
	InitializeTPSFramework();

	if (UMTPSFCombatComponent* CombatComp = GetCombatComponent())
	{
		CombatComp->StopFire();
	}
}

bool AMTPSFCharacterExampleBase::Input_Reload()
{
	InitializeTPSFramework();

	if (UMTPSFCombatComponent* CombatComp = GetCombatComponent())
	{
		return CombatComp->ReloadActiveWeapon();
	}

	return false;
}

void AMTPSFCharacterExampleBase::Input_SetAiming(const bool bNewAimingState)
{
	InitializeTPSFramework();

	if (UMTPSFCombatComponent* CombatComp = GetCombatComponent())
	{
		CombatComp->SetAiming(bNewAimingState);
	}
}

bool AMTPSFCharacterExampleBase::Input_SwitchNextWeapon()
{
	InitializeTPSFramework();

	if (UMTPSFWeaponComponent* WeaponComp = GetWeaponComponent())
	{
		return WeaponComp->SwitchToNextAvailableWeapon();
	}

	return false;
}

bool AMTPSFCharacterExampleBase::Input_TryMantleOrJump()
{
	InitializeTPSFramework();

	if (UMTPSFMantleComponent* MantleComp = GetMantleComponent())
	{
		return MantleComp->TryMantleOrJump();
	}

	Jump();
	return false;
}

void AMTPSFCharacterExampleBase::RestoreToFullHealth()
{
	if (!HasAuthority())
	{
		return;
	}

	const float OldHealth = CurrentHealth;
	CurrentHealth = MaxHealth;
	LastReplicatedHealthForNet = CurrentHealth;
	OnHealthChanged.Broadcast(CurrentHealth, CurrentHealth - OldHealth);
}

bool AMTPSFCharacterExampleBase::CanEquipWeapon_Implementation(const FName WeaponId, const EMTPSFWeaponSlot DesiredSlot) const
{
	return !WeaponId.IsNone();
}

void AMTPSFCharacterExampleBase::OnWeaponEquipped_Implementation(const FName WeaponId, const EMTPSFWeaponSlot EquippedSlot)
{
	BP_OnExampleWeaponEquipped(WeaponId, EquippedSlot);
}

void AMTPSFCharacterExampleBase::OnWeaponUnequipped_Implementation(const FName WeaponId, const EMTPSFWeaponSlot UnequippedSlot)
{
	BP_OnExampleWeaponUnequipped(WeaponId, UnequippedSlot);
}

FName AMTPSFCharacterExampleBase::GetWeaponAttachSocket_Implementation(const EMTPSFWeaponSlot SlotType) const
{
	return (SlotType == EMTPSFWeaponSlot::Secondary) ? SecondaryAttachSocket : PrimaryAttachSocket;
}

bool AMTPSFCharacterExampleBase::CanReceiveWeaponDamage_Implementation(const FName DamageTypeId) const
{
	return CurrentHealth > 0.0f;
}

float AMTPSFCharacterExampleBase::ReceiveWeaponDamage_Implementation(const float InDamage, const FHitResult& HitInfo, AActor* DamageInstigator, const FName DamageTypeId)
{
	const float OldHealth = CurrentHealth;
	CurrentHealth = FMath::Clamp(CurrentHealth - FMath::Max(0.0f, InDamage), 0.0f, MaxHealth);
	const float AppliedDamage = FMath::Max(0.0f, OldHealth - CurrentHealth);

	if (AppliedDamage > 0.0f)
	{
		OnHealthChanged.Broadcast(CurrentHealth, -AppliedDamage);
		BP_OnExampleDamageReceived(AppliedDamage, CurrentHealth, DamageInstigator, DamageTypeId);
	}

	if (CurrentHealth <= 0.0f && OldHealth > 0.0f)
	{
		BP_OnDeath();
	}

	return AppliedDamage;
}

bool AMTPSFCharacterExampleBase::CanAcceptItem_Implementation(const FMTPSFItemStack& Stack) const
{
	return !Stack.ItemId.IsNone() && Stack.Quantity > 0;
}

void AMTPSFCharacterExampleBase::OnInventorySlotChanged_Implementation(const int32 SlotIndex, const FMTPSFItemStack& NewStack)
{
	BP_OnExampleInventorySlotChanged(SlotIndex, NewStack);
}

bool AMTPSFCharacterExampleBase::RequestConsumeItem_Implementation(const FName ItemId, const int32 Quantity)
{
	InitializeTPSFramework();

	if (UMTPSFInventoryComponent* InventoryComp = GetInventoryComponent())
	{
		return InventoryComp->ConsumeItem(ItemId, Quantity);
	}

	return false;
}
