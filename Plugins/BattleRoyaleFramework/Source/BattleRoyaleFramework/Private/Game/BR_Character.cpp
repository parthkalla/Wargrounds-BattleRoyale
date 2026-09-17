#include "Game/BR_Character.h"
#include "Components/Combat/BR_AmmoComponent.h"
#include "Components/Combat/BR_FireComponent.h"
#include "Components/Combat/BR_WeaponComponent.h"
#include "Components/Player/BR_DamageReceiverComponent.h"
#include "Components/Player/BR_InventoryComponent.h"
#include "Components/Player/BR_PowerComponent.h"
#include "Components/Player/BR_SkydiveComponent.h"
#include "Components/Player/BR_SpectatorComponent.h"
#include "Game/BR_GameMode.h"

ABR_Character::ABR_Character(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	bReplicates = true;
	SetReplicateMovement(true);

	DamageReceiverComponent = CreateDefaultSubobject<UBR_DamageReceiverComponent>(TEXT("DamageReceiverComponent"));
	WeaponComponent = CreateDefaultSubobject<UBR_WeaponComponent>(TEXT("WeaponComponent"));
	AmmoComponent = CreateDefaultSubobject<UBR_AmmoComponent>(TEXT("AmmoComponent"));
	FireComponent = CreateDefaultSubobject<UBR_FireComponent>(TEXT("FireComponent"));
	InventoryComponent = CreateDefaultSubobject<UBR_InventoryComponent>(TEXT("InventoryComponent"));
	SkydiveComponent = CreateDefaultSubobject<UBR_SkydiveComponent>(TEXT("SkydiveComponent"));
	SpectatorComponent = CreateDefaultSubobject<UBR_SpectatorComponent>(TEXT("SpectatorComponent"));
	PowerComponent = CreateDefaultSubobject<UBR_PowerComponent>(TEXT("PowerComponent"));
}

void ABR_Character::BeginPlay()
{
	Super::BeginPlay();
	if (HasAuthority() && DamageReceiverComponent)
	{
		DamageReceiverComponent->OnEliminated.AddDynamic(this, &ABR_Character::HandleEliminated);
	}
}

void ABR_Character::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	if (HasAuthority() && DamageReceiverComponent)
	{
		DamageReceiverComponent->OnEliminated.AddUniqueDynamic(this, &ABR_Character::HandleEliminated);
	}
}

void ABR_Character::HandleEliminated(APlayerState* EliminatedPlayer)
{
	if (!HasAuthority())
	{
		return;
	}
	if (ABR_GameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<ABR_GameMode>() : nullptr)
	{
		GM->OnPlayerEliminated(EliminatedPlayer, nullptr);
	}
	if (SpectatorComponent)
	{
		SpectatorComponent->EnterSpectatorMode();
	}
}
