#include "AI/BR_BotController.h"
#include "AI/BR_BotBrainComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"

ABR_BotController::ABR_BotController()
{
	bWantsPlayerState = true;
	bSetControlRotationFromPawnOrientation = false;
	bStartAILogicOnPossess = false;
}

void ABR_BotController::UpdateControlRotation(float DeltaTime, bool bUpdatePawn)
{
	// The brain writes ControlRotation directly; only push it to the pawn.
	if (bUpdatePawn)
	{
		if (APawn* const MyPawn = GetPawn())
		{
			MyPawn->FaceRotation(GetControlRotation(), DeltaTime);
		}
	}
}

void ABR_BotController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	if (!InPawn)
	{
		return;
	}

	UBR_BotBrainComponent* Brain = InPawn->FindComponentByClass<UBR_BotBrainComponent>();
	if (!Brain)
	{
		Brain = NewObject<UBR_BotBrainComponent>(InPawn, TEXT("BotBrain"));
		Brain->RegisterComponent();
	}
	Brain->Skill = Skill;

	if (const ACharacter* BotCharacter = Cast<ACharacter>(InPawn))
	{
		if (USkeletalMeshComponent* Mesh = BotCharacter->GetMesh())
		{
			Mesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickMontagesAndRefreshBonesWhenPlayingMontages;
			Mesh->bEnableUpdateRateOptimizations = true;
		}
	}
}

void ABR_BotController::OnUnPossess()
{
	if (APawn* PossessedPawn = GetPawn())
	{
		if (UBR_BotBrainComponent* Brain = PossessedPawn->FindComponentByClass<UBR_BotBrainComponent>())
		{
			Brain->DestroyComponent();
		}
	}
	Super::OnUnPossess();
}
