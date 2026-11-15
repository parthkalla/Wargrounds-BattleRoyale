#include "Animations/BR_RetargetAnimInstance.h"
#include "Retargeter/IKRetargeter.h"

TSoftObjectPtr<UIKRetargeter> UBR_RetargetAnimInstance::PendingRetargeter;

void FBR_RetargetProxy::Initialize(UAnimInstance* InAnimInstance)
{
	FAnimInstanceProxy::Initialize(InAnimInstance);
	UBR_RetargetAnimInstance* Instance = Cast<UBR_RetargetAnimInstance>(InAnimInstance);
	if (Instance && !Instance->Retargeter)
	{
		Instance->Retargeter = UBR_RetargetAnimInstance::PendingRetargeter.LoadSynchronous();
	}
	Retarget.RetargetFrom = ERetargetSourceMode::ParentSkeletalMeshComponent;
	Retarget.IKRetargeterAsset = Instance ? Instance->Retargeter.Get() : nullptr;
	Retarget.bSuppressWarnings = true;
}
