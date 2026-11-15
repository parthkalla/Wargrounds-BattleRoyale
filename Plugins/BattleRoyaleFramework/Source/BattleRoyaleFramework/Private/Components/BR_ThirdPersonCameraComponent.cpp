#include "Components/BR_ThirdPersonCameraComponent.h"

#include "Camera/CameraComponent.h"
#include "Animations/BR_LocomotionAnimInstance.h"
#include "Game/BR_Character.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/Character.h"
#include "GameFramework/SpringArmComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "UObject/ConstructorHelpers.h"

UBR_ThirdPersonCameraComponent::UBR_ThirdPersonCameraComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UBR_ThirdPersonCameraComponent::BeginPlay()
{
	Super::BeginPlay();

	ACharacter* Character = Cast<ACharacter>(GetOwner());
	if (!Character || !GetWorld() || !GetWorld()->IsGameWorld())
	{
		return;
	}
	// The native BR pawn already owns the production camera, body, weapon,
	// backpack and skydive components.  Only bridge the legacy FPS pawn; never
	// layer a second body/camera over ABR_Character.
	if (Cast<ABR_Character>(Character))
	{
		return;
	}

	// Keep the existing FPS gameplay pawn/input, but hide its arms mesh and use
	// a real third-person body/camera for Level_Battle.
	USkeletalMeshComponent* ExistingMesh = Character->GetMesh();
	if (ExistingMesh)
	{
		ExistingMesh->SetVisibility(false, true);
		ExistingMesh->SetOwnerNoSee(true);
	}

	USkeletalMeshComponent* Body = NewObject<USkeletalMeshComponent>(Character, TEXT("ThirdPersonBody"));
	if (!Body)
	{
		return;
	}
	Body->SetupAttachment(Character->GetRootComponent());
	Body->SetRelativeLocation(FVector(0.f, 0.f, -96.f));
	Body->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Body->SetVisibility(true, true);
	// Use the project's full-body character from Assets.  The native BR
	// locomotion database and the retargeted weapon clips are authored for this
	// skeleton; using the Manny preview mesh here makes the body appear but
	// silently drops the custom movement/weapon pose on incompatible bones.
	USkeletalMesh* ThirdPersonMesh = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Assets/Humans/Female/Meshs/Female/SKM_Female.SKM_Female"));
	if (!ThirdPersonMesh)
	{
		ThirdPersonMesh = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny.SKM_Manny"));
	}
	Body->SetSkeletalMesh(ThirdPersonMesh);
	UE_LOG(LogTemp, Log, TEXT("BR ThirdPerson: body mesh=%s"), ThirdPersonMesh ? *ThirdPersonMesh->GetPathName() : TEXT("<missing>"));
	// The framework locomotion instance drives the Manny body and exposes the
	// upper-body slot used by the weapon/reload/recoil code.
	Body->SetAnimInstanceClass(UBR_LocomotionAnimInstance::StaticClass());
	Body->RegisterComponent();

	// Weapon meshes were originally attached to the FPS arms component. Move
	// those already-spawned children to the third-person right hand.
	if (ExistingMesh)
	{
		const TArray<USceneComponent*> AttachedChildren = ExistingMesh->GetAttachChildren();
		for (USceneComponent* Child : AttachedChildren)
		{
			if (Child && Child != Body)
			{
				Child->AttachToComponent(Body, FAttachmentTransformRules::SnapToTargetNotIncludingScale, TEXT("hand_r"));
			}
		}
	}

	for (UActorComponent* Component : Character->GetComponents())
	{
		if (UCameraComponent* Camera = Cast<UCameraComponent>(Component))
		{
			Camera->Deactivate();
		}
	}

	USpringArmComponent* Boom = NewObject<USpringArmComponent>(Character, TEXT("ThirdPersonCameraBoom"));
	Boom->SetupAttachment(Character->GetRootComponent());
	Boom->TargetArmLength = 350.f;
	Boom->SocketOffset = FVector(0.f, 55.f, 65.f);
	Boom->bUsePawnControlRotation = true;
	Boom->RegisterComponent();

	UCameraComponent* Camera = NewObject<UCameraComponent>(Character, TEXT("ThirdPersonCamera"));
	Camera->SetupAttachment(Boom, USpringArmComponent::SocketName);
	Camera->bUsePawnControlRotation = false;
	Camera->SetActive(true);
	Camera->RegisterComponent();
}
