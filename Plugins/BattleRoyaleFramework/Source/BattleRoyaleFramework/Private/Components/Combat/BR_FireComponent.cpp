#include "Components/Combat/BR_FireComponent.h"
#include "Components/Combat/BR_AmmoComponent.h"
#include "Components/Player/BR_DamageReceiverComponent.h"
#include "Data/DA_BR_WeaponStats.h"
#include "GameFramework/Pawn.h"

UBR_FireComponent::UBR_FireComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UBR_FireComponent::BeginFire(EBR_WeaponSlot Slot, UDA_BR_WeaponStats* Stats)
{
	if (!IsServer() || !Stats)
	{
		return;
	}
	bIsFiring = true;
	ActiveSlot = Slot;
	ActiveStats = Stats;
	SetComponentTickEnabled(true);
	FireShot();
}

void UBR_FireComponent::EndFire()
{
	bIsFiring = false;
	SetComponentTickEnabled(false);
}

void UBR_FireComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!bIsFiring || !ActiveStats || !IsServer())
	{
		return;
	}
	TimeSinceLastShot += DeltaTime;
	const float Interval = ActiveStats->FireRate > 0.f ? 60.f / ActiveStats->FireRate : 0.1f;
	if (TimeSinceLastShot >= Interval)
	{
		FireShot();
		TimeSinceLastShot = 0.f;
	}
}

void UBR_FireComponent::FireShot()
{
	if (!ActiveStats)
	{
		return;
	}

	UBR_AmmoComponent* Ammo = GetOwner()->FindComponentByClass<UBR_AmmoComponent>();
	if (!Ammo || !Ammo->ConsumeAmmo(ActiveSlot))
	{
		EndFire();
		return;
	}

	MulticastMuzzleFX();

	APawn* Pawn = GetOwningPawn();
	if (!Pawn || !GetWorld())
	{
		return;
	}

	const FVector Start = Pawn->GetPawnViewLocation();
	const FRotator Spread = Pawn->GetViewRotation() + FRotator(
		FMath::FRandRange(-ActiveStats->SpreadDegrees, ActiveStats->SpreadDegrees),
		FMath::FRandRange(-ActiveStats->SpreadDegrees, ActiveStats->SpreadDegrees),
		0.f);
	const FVector End = Start + Spread.Vector() * ActiveStats->MaxRange;

	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BRFire), true, GetOwner());
	if (GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params) && Hit.GetActor())
	{
		if (UBR_DamageReceiverComponent* Damage = Hit.GetActor()->FindComponentByClass<UBR_DamageReceiverComponent>())
		{
			float Dmg = ActiveStats->BaseDamage;
			if (Hit.BoneName.ToString().Contains(TEXT("head"), ESearchCase::IgnoreCase))
			{
				Dmg *= ActiveStats->HeadshotMultiplier;
			}
			const bool bCanRevive = true;
			Damage->ReceiveDamage(Dmg, (Hit.ImpactPoint - Start).GetSafeNormal(), bCanRevive);
		}
	}
}

void UBR_FireComponent::MulticastMuzzleFX_Implementation()
{
}
