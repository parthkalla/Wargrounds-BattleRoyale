#include "Core/BR_ComponentBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"

UBR_ComponentBase::UBR_ComponentBase(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetIsReplicatedByDefault(true);
	PrimaryComponentTick.bCanEverTick = false;
}

void UBR_ComponentBase::BeginPlay()
{
	Super::BeginPlay();
	OnComponentReady();
}

bool UBR_ComponentBase::IsServer() const
{
	const AActor* Owner = GetOwner();
	return Owner && Owner->HasAuthority();
}

bool UBR_ComponentBase::IsLocallyControlled() const
{
	if (const APawn* Pawn = GetOwningPawn())
	{
		return Pawn->IsLocallyControlled();
	}
	if (const APlayerController* PC = GetOwningPlayerController())
	{
		return PC->IsLocalController();
	}
	return false;
}

AActor* UBR_ComponentBase::GetOwningActor() const
{
	return GetOwner();
}

APawn* UBR_ComponentBase::GetOwningPawn() const
{
	return Cast<APawn>(GetOwner());
}

APlayerController* UBR_ComponentBase::GetOwningPlayerController() const
{
	if (const APawn* Pawn = GetOwningPawn())
	{
		return Cast<APlayerController>(Pawn->GetController());
	}
	return Cast<APlayerController>(GetOwner());
}

APlayerState* UBR_ComponentBase::GetOwningPlayerState() const
{
	if (const APawn* Pawn = GetOwningPawn())
	{
		return Pawn->GetPlayerState();
	}
	if (const APlayerController* PC = GetOwningPlayerController())
	{
		return PC->PlayerState;
	}
	return nullptr;
}
