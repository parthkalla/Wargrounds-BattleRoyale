#include "Components/MTPSFCoreComponentBase.h"

#include "GameFramework/Character.h"

UMTPSFCoreComponentBase::UMTPSFCoreComponentBase()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UMTPSFCoreComponentBase::InitializeCoreComponent()
{
	if (bCoreInitialized)
	{
		return;
	}

	bCoreInitialized = true;
	BP_OnCoreInitialized();
}

ACharacter* UMTPSFCoreComponentBase::GetOwningCharacter() const
{
	return Cast<ACharacter>(GetOwner());
}
