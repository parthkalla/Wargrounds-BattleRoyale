#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "AnimNodes/AnimNode_RetargetPoseFromMesh.h"
#include "BR_RetargetAnimInstance.generated.h"

class UIKRetargeter;

/** Runs a single retarget node that copies the parent mesh's pose; no anim graph asset needed. */
USTRUCT()
struct FBR_RetargetProxy : public FAnimInstanceProxy
{
	GENERATED_BODY()

	FBR_RetargetProxy() = default;
	explicit FBR_RetargetProxy(UAnimInstance* InAnimInstance) : FAnimInstanceProxy(InAnimInstance) {}

protected:
	virtual void Initialize(UAnimInstance* InAnimInstance) override;
	virtual FAnimNode_Base* GetCustomRootNode() override { return &Retarget; }
	virtual void GetCustomNodes(TArray<FAnimNode_Base*>& OutNodes) override { OutNodes.Add(&Retarget); }

private:
	FAnimNode_RetargetPoseFromMesh Retarget;
};

/** Anim instance for a skin mesh attached to the gameplay mesh: plays whatever the gameplay mesh plays, retargeted. */
UCLASS(Transient, NotBlueprintable)
class BATTLEROYALEFRAMEWORK_API UBR_RetargetAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	/** Retargeter from the gameplay skeleton to this mesh; must be set before the instance initializes. */
	static TSoftObjectPtr<UIKRetargeter> PendingRetargeter;

	UPROPERTY(Transient)
	TObjectPtr<UIKRetargeter> Retargeter;

protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override { return new FBR_RetargetProxy(this); }
	virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy) override { delete static_cast<FBR_RetargetProxy*>(InProxy); }
};
