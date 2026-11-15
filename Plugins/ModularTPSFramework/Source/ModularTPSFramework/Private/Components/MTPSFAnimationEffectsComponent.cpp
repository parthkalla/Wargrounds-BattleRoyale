#include "Components/MTPSFAnimationEffectsComponent.h"

#include "Actors/MTPSFWeaponBase.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequenceBase.h"
#include "Animation/Skeleton.h"
#include "Camera/CameraShakeBase.h"
#include "Components/MTPSFAssetLoaderComponent.h"
#include "Components/MTPSFCombatComponent.h"
#include "Components/MTPSFMantleComponent.h"
#include "Components/MTPSFWeaponComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Data/DA_WeaponAnimationSet.h"
#include "Data/DA_WeaponEffectsConfig.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/Character.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#if __has_include("NiagaraFunctionLibrary.h")
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#define MTPSF_HAS_NIAGARA 1
#else
#define MTPSF_HAS_NIAGARA 0
#endif
#include "Particles/ParticleSystem.h"
#include "Sound/SoundBase.h"

UMTPSFAnimationEffectsComponent::UMTPSFAnimationEffectsComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UMTPSFAnimationEffectsComponent::InitializeCoreComponent()
{
	Super::InitializeCoreComponent();
	TryResolveDependencies();
	BindDelegates();
	PreloadActivePresentationAssets();
}

void UMTPSFAnimationEffectsComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UnbindDelegates();
	Super::EndPlay(EndPlayReason);
}

void UMTPSFAnimationEffectsComponent::TryResolveDependencies()
{
	if (!bAutoBindDependencies || !GetOwner())
	{
		return;
	}

	if (!WeaponComponent)
	{
		WeaponComponent = GetOwner()->FindComponentByClass<UMTPSFWeaponComponent>();
	}

	if (!CombatComponent)
	{
		CombatComponent = GetOwner()->FindComponentByClass<UMTPSFCombatComponent>();
	}

	if (!MantleComponent)
	{
		MantleComponent = GetOwner()->FindComponentByClass<UMTPSFMantleComponent>();
	}

	if (!AssetLoaderComponent)
	{
		AssetLoaderComponent = GetOwner()->FindComponentByClass<UMTPSFAssetLoaderComponent>();
	}
}

void UMTPSFAnimationEffectsComponent::SetPresentationDependencies(UMTPSFWeaponComponent* InWeaponComponent, UMTPSFCombatComponent* InCombatComponent, UMTPSFMantleComponent* InMantleComponent, UMTPSFAssetLoaderComponent* InAssetLoader)
{
	UnbindDelegates();

	WeaponComponent = InWeaponComponent;
	CombatComponent = InCombatComponent;
	MantleComponent = InMantleComponent;
	AssetLoaderComponent = InAssetLoader;

	BindDelegates();
}

void UMTPSFAnimationEffectsComponent::BindDelegates()
{
	if (bDelegatesBound)
	{
		return;
	}

	if (WeaponComponent)
	{
		WeaponComponent->OnWeaponEquippedToSlot.AddDynamic(this, &UMTPSFAnimationEffectsComponent::HandleWeaponEquipped);
		WeaponComponent->OnWeaponUnequippedFromSlot.AddDynamic(this, &UMTPSFAnimationEffectsComponent::HandleWeaponUnequipped);
		WeaponComponent->OnActiveWeaponChanged.AddDynamic(this, &UMTPSFAnimationEffectsComponent::HandleActiveWeaponChanged);
	}

	if (CombatComponent)
	{
		CombatComponent->OnShotResolved.AddDynamic(this, &UMTPSFAnimationEffectsComponent::HandleShotResolved);
		CombatComponent->OnDryFire.AddDynamic(this, &UMTPSFAnimationEffectsComponent::HandleDryFire);
		CombatComponent->OnReloaded.AddDynamic(this, &UMTPSFAnimationEffectsComponent::HandleReloaded);
		CombatComponent->OnAimingStateChanged.AddDynamic(this, &UMTPSFAnimationEffectsComponent::HandleAimingChanged);
	}

	if (MantleComponent)
	{
		MantleComponent->OnMantleStarted.AddDynamic(this, &UMTPSFAnimationEffectsComponent::HandleMantleStarted);
		MantleComponent->OnMantleEnded.AddDynamic(this, &UMTPSFAnimationEffectsComponent::HandleMantleEnded);
	}

	bDelegatesBound = true;
}

void UMTPSFAnimationEffectsComponent::UnbindDelegates()
{
	if (!bDelegatesBound)
	{
		return;
	}

	if (WeaponComponent)
	{
		WeaponComponent->OnWeaponEquippedToSlot.RemoveDynamic(this, &UMTPSFAnimationEffectsComponent::HandleWeaponEquipped);
		WeaponComponent->OnWeaponUnequippedFromSlot.RemoveDynamic(this, &UMTPSFAnimationEffectsComponent::HandleWeaponUnequipped);
		WeaponComponent->OnActiveWeaponChanged.RemoveDynamic(this, &UMTPSFAnimationEffectsComponent::HandleActiveWeaponChanged);
	}

	if (CombatComponent)
	{
		CombatComponent->OnShotResolved.RemoveDynamic(this, &UMTPSFAnimationEffectsComponent::HandleShotResolved);
		CombatComponent->OnDryFire.RemoveDynamic(this, &UMTPSFAnimationEffectsComponent::HandleDryFire);
		CombatComponent->OnReloaded.RemoveDynamic(this, &UMTPSFAnimationEffectsComponent::HandleReloaded);
		CombatComponent->OnAimingStateChanged.RemoveDynamic(this, &UMTPSFAnimationEffectsComponent::HandleAimingChanged);
	}

	if (MantleComponent)
	{
		MantleComponent->OnMantleStarted.RemoveDynamic(this, &UMTPSFAnimationEffectsComponent::HandleMantleStarted);
		MantleComponent->OnMantleEnded.RemoveDynamic(this, &UMTPSFAnimationEffectsComponent::HandleMantleEnded);
	}

	bDelegatesBound = false;
}

ACharacter* UMTPSFAnimationEffectsComponent::GetCharacterOwner() const
{
	return Cast<ACharacter>(GetOwner());
}

bool UMTPSFAnimationEffectsComponent::ResolveActiveAnimationSet(UDA_WeaponAnimationSet*& OutAnimationSet) const
{
	OutAnimationSet = nullptr;
	return WeaponComponent && WeaponComponent->GetActiveWeaponAnimationSet(OutAnimationSet) && OutAnimationSet;
}

FName UMTPSFAnimationEffectsComponent::ResolveCharacterMontagePlaySlot() const
{
	UDA_WeaponAnimationSet* AnimSet = nullptr;
	if (ResolveActiveAnimationSet(AnimSet) && AnimSet && !AnimSet->CharacterMontagePlaySlotName.IsNone())
	{
		return AnimSet->CharacterMontagePlaySlotName;
	}
	return DefaultCharacterMontagePlaySlotName;
}

bool UMTPSFAnimationEffectsComponent::ResolveActiveEffectsConfig(UDA_WeaponEffectsConfig*& OutEffectsConfig) const
{
	OutEffectsConfig = nullptr;
	return WeaponComponent && WeaponComponent->GetActiveWeaponEffectsConfig(OutEffectsConfig) && OutEffectsConfig;
}

bool UMTPSFAnimationEffectsComponent::PlayMontage(UAnimMontage* Montage, const bool bRestartIfPlaying) const
{
	if (!bPlayWeaponMontages || !Montage)
	{
		return false;
	}

	ACharacter* CharacterOwner = GetCharacterOwner();
	if (!CharacterOwner || !CharacterOwner->GetMesh())
	{
		return false;
	}

	const USkeleton* MontageSkeleton = Montage->GetSkeleton();
	const USkeleton* MeshSkeleton = nullptr;
	if (const USkeletalMesh* MeshAsset = CharacterOwner->GetMesh()->GetSkeletalMeshAsset())
	{
		MeshSkeleton = MeshAsset->GetSkeleton();
	}
	if (MontageSkeleton && MeshSkeleton && MontageSkeleton != MeshSkeleton)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("MTPSF AnimFx (%s): Skipping montage '%s' due to skeleton mismatch. MontageSkeleton='%s', MeshSkeleton='%s'."),
			*GetNameSafe(this),
			*GetNameSafe(Montage),
			*GetNameSafe(MontageSkeleton),
			*GetNameSafe(MeshSkeleton));
		return false;
	}

	UAnimInstance* AnimInstance = CharacterOwner->GetMesh()->GetAnimInstance();
	if (!AnimInstance)
	{
		return false;
	}

	if (!bRestartIfPlaying && AnimInstance->Montage_IsPlaying(Montage))
	{
		return true;
	}

	const float PlayRate = FMath::Max(0.01f, MontagePlayRate);
	const FName SlotName = ResolveCharacterMontagePlaySlot();
	if (!SlotName.IsNone())
	{
		if (UAnimSequenceBase* FirstAnim = Montage->GetFirstAnimReference())
		{
			const float BlendIn = FMath::Max(0.0f, CharacterMontageSlotBlendInTime);
			const float BlendOut = FMath::Max(0.0f, CharacterMontageSlotBlendOutTime);
			// UAnimInstance::PlaySlotAnimationAsDynamicMontage calls Montage_Play with default bStopAllMontages=true, which kills other montages (e.g. stride layers).
			if (UAnimMontage* DynamicMontage = UAnimMontage::CreateSlotAnimationAsDynamicMontage(
					FirstAnim,
					SlotName,
					BlendIn,
					BlendOut,
					PlayRate,
					1,
					-1.f,
					0.f))
			{
				return AnimInstance->Montage_Play(DynamicMontage, PlayRate, EMontagePlayReturnType::MontageLength, 0.f, false) > 0.0f;
			}
		}
	}

	// bStopAllMontages=false keeps locomotion / other montages alive; full-body fire assets can still override legs unless using slot path above.
	return AnimInstance->Montage_Play(Montage, PlayRate, EMontagePlayReturnType::MontageLength, 0.f, false) > 0.0f;
}

bool UMTPSFAnimationEffectsComponent::PlayMontageFromSoft(const TSoftObjectPtr<UAnimMontage>& MontageRef, const bool bRestartIfPlaying) const
{
	if (MontageRef.IsNull())
	{
		return false;
	}

	UAnimMontage* Montage = MontageRef.LoadSynchronous();
	return PlayMontage(Montage, bRestartIfPlaying);
}

bool UMTPSFAnimationEffectsComponent::PlayWeaponActorMontage(UAnimMontage* Montage, const bool bRestartIfPlaying) const
{
	if (!bPlayWeaponActorMontages || !Montage || !WeaponComponent)
	{
		return false;
	}

	AMTPSFWeaponBase* WeaponActor = WeaponComponent->GetActiveWeaponActor();
	if (!WeaponActor)
	{
		return false;
	}

	USkeletalMeshComponent* WeaponMesh = WeaponActor->FindComponentByClass<USkeletalMeshComponent>();
	if (!WeaponMesh)
	{
		return false;
	}

	const USkeleton* MontageSkeleton = Montage->GetSkeleton();
	const USkeleton* MeshSkeleton = nullptr;
	if (const USkeletalMesh* MeshAsset = WeaponMesh->GetSkeletalMeshAsset())
	{
		MeshSkeleton = MeshAsset->GetSkeleton();
	}
	if (MontageSkeleton && MeshSkeleton && MontageSkeleton != MeshSkeleton)
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("MTPSF AnimFx (%s): Skipping weapon montage '%s' due to skeleton mismatch. MontageSkeleton='%s', WeaponMeshSkeleton='%s'."),
			*GetNameSafe(this),
			*GetNameSafe(Montage),
			*GetNameSafe(MontageSkeleton),
			*GetNameSafe(MeshSkeleton));
		return false;
	}

	// Other players' weapons may use visibility-based anim ticking; montages still need pose updates when observed.
	WeaponMesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPose;

	UAnimInstance* AnimInstance = WeaponMesh->GetAnimInstance();
	if (!AnimInstance)
	{
		return false;
	}

	if (!bRestartIfPlaying && AnimInstance->Montage_IsPlaying(Montage))
	{
		return true;
	}

	const float PlayRate = FMath::Max(0.01f, MontagePlayRate);
	return AnimInstance->Montage_Play(Montage, PlayRate, EMontagePlayReturnType::MontageLength, 0.f, false) > 0.0f;
}

bool UMTPSFAnimationEffectsComponent::PlayWeaponActorMontageFromSoft(const TSoftObjectPtr<UAnimMontage>& MontageRef, const bool bRestartIfPlaying) const
{
	if (MontageRef.IsNull())
	{
		return false;
	}

	UAnimMontage* Montage = MontageRef.LoadSynchronous();
	return PlayWeaponActorMontage(Montage, bRestartIfPlaying);
}

bool UMTPSFAnimationEffectsComponent::SpawnFxAssetAtTransform(UFXSystemAsset* FxAsset, const FTransform& SpawnTransform, const FHitResult* HitContext)
{
	if (!FxAsset || !GetWorld())
	{
		return false;
	}

	if (UParticleSystem* ParticleSystem = Cast<UParticleSystem>(FxAsset))
	{
		UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), ParticleSystem, SpawnTransform);
		return true;
	}

#if MTPSF_HAS_NIAGARA
	if (UNiagaraSystem* NiagaraSystem = Cast<UNiagaraSystem>(FxAsset))
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(
			GetWorld(),
			NiagaraSystem,
			SpawnTransform.GetLocation(),
			SpawnTransform.Rotator(),
			SpawnTransform.GetScale3D(),
			true,
			true,
			ENCPoolMethod::AutoRelease,
			true);
		return true;
	}
#endif

	if (HitContext)
	{
		BP_OnImpactEffectRequested(FxAsset, *HitContext);
	}
	else
	{
		BP_OnMuzzleEffectRequested(FxAsset, SpawnTransform);
	}
	return false;
}

void UMTPSFAnimationEffectsComponent::ResolveImpactAssetsForHit(const UDA_WeaponEffectsConfig* EffectsConfig, const FHitResult& HitResult, TSoftObjectPtr<UFXSystemAsset>& OutImpactFx, TSoftObjectPtr<USoundBase>& OutImpactSound) const
{
	OutImpactFx = EffectsConfig ? EffectsConfig->ImpactFx : TSoftObjectPtr<UFXSystemAsset>();
	OutImpactSound = EffectsConfig ? EffectsConfig->ImpactSound : TSoftObjectPtr<USoundBase>();

	if (!EffectsConfig)
	{
		return;
	}

	EPhysicalSurface SurfaceType = SurfaceType_Default;
	if (HitResult.PhysMaterial.IsValid())
	{
		SurfaceType = UPhysicalMaterial::DetermineSurfaceType(HitResult.PhysMaterial.Get());
	}

	AActor* HitActor = HitResult.GetActor();
	const FMTPSFImpactEffectRule* BestRule = nullptr;
	int32 BestScore = -1;

	for (const FMTPSFImpactEffectRule& Rule : EffectsConfig->ImpactRules)
	{
		const bool bHasTagRule = !Rule.ActorTag.IsNone();
		const bool bHasSurfaceRule = Rule.SurfaceType != SurfaceType_Default;

		if (bHasTagRule)
		{
			if (!HitActor || !HitActor->ActorHasTag(Rule.ActorTag))
			{
				continue;
			}
		}

		if (bHasSurfaceRule && Rule.SurfaceType != SurfaceType)
		{
			continue;
		}

		const int32 Score = (bHasTagRule ? 2 : 0) + (bHasSurfaceRule ? 1 : 0);
		if (Score > BestScore)
		{
			BestScore = Score;
			BestRule = &Rule;
		}
	}

	if (!BestRule)
	{
		return;
	}

	if (!BestRule->ImpactFx.IsNull())
	{
		OutImpactFx = BestRule->ImpactFx;
	}

	if (!BestRule->ImpactSound.IsNull())
	{
		OutImpactSound = BestRule->ImpactSound;
	}
}

void UMTPSFAnimationEffectsComponent::PlayMuzzleEffects(UDA_WeaponEffectsConfig* EffectsConfig)
{
	if (!bPlayWeaponEffects || !EffectsConfig || !WeaponComponent)
	{
		return;
	}

	AMTPSFWeaponBase* WeaponActor = WeaponComponent->GetActiveWeaponActor();
	if (!WeaponActor)
	{
		return;
	}

	FTransform SpawnTransform = WeaponActor->GetActorTransform();
	bool bResolvedSocket = false;

	if (!EffectsConfig->MuzzleSocketName.IsNone())
	{
		bResolvedSocket = WeaponActor->GetSocketTransformByName(EffectsConfig->MuzzleSocketName, SpawnTransform);
	}

	if (!bResolvedSocket && !FallbackMuzzleSocketName.IsNone())
	{
		bResolvedSocket = WeaponActor->GetSocketTransformByName(FallbackMuzzleSocketName, SpawnTransform);
	}

	if (!bResolvedSocket)
	{
		WeaponActor->GetMuzzleTransform(SpawnTransform);
	}

	if (!EffectsConfig->MuzzleFx.IsNull())
	{
		UFXSystemAsset* MuzzleAsset = EffectsConfig->MuzzleFx.LoadSynchronous();
		SpawnFxAssetAtTransform(MuzzleAsset, SpawnTransform, nullptr);
	}

	if (!EffectsConfig->FireSound.IsNull())
	{
		if (USoundBase* FireSound = EffectsConfig->FireSound.LoadSynchronous())
		{
			UGameplayStatics::PlaySoundAtLocation(this, FireSound, SpawnTransform.GetLocation());
		}
	}
}

void UMTPSFAnimationEffectsComponent::PlayImpactEffects(UDA_WeaponEffectsConfig* EffectsConfig, const FHitResult& HitResult)
{
	if (!bPlayWeaponEffects || !EffectsConfig)
	{
		return;
	}

	TSoftObjectPtr<UFXSystemAsset> ResolvedImpactFx;
	TSoftObjectPtr<USoundBase> ResolvedImpactSound;
	ResolveImpactAssetsForHit(EffectsConfig, HitResult, ResolvedImpactFx, ResolvedImpactSound);

	if (!ResolvedImpactFx.IsNull())
	{
		UFXSystemAsset* ImpactAsset = ResolvedImpactFx.LoadSynchronous();
		const FTransform ImpactTransform(HitResult.ImpactNormal.Rotation(), HitResult.ImpactPoint);
		SpawnFxAssetAtTransform(ImpactAsset, ImpactTransform, &HitResult);
	}

	if (!ResolvedImpactSound.IsNull())
	{
		if (USoundBase* ImpactSound = ResolvedImpactSound.LoadSynchronous())
		{
			UGameplayStatics::PlaySoundAtLocation(this, ImpactSound, HitResult.ImpactPoint);
		}
	}
}

void UMTPSFAnimationEffectsComponent::PlayCameraShake(UDA_WeaponEffectsConfig* EffectsConfig)
{
	if (!bPlayWeaponEffects || !EffectsConfig || EffectsConfig->FireCameraShake.IsNull())
	{
		return;
	}

	TSubclassOf<UCameraShakeBase> ShakeClass = EffectsConfig->FireCameraShake.LoadSynchronous();
	if (!ShakeClass)
	{
		return;
	}

	if (const APawn* PawnOwner = Cast<APawn>(GetOwner()))
	{
		if (APlayerController* PlayerController = Cast<APlayerController>(PawnOwner->GetController()))
		{
			PlayerController->ClientStartCameraShake(ShakeClass);
		}
	}
}

bool UMTPSFAnimationEffectsComponent::PreloadActivePresentationAssets()
{
	if (!AssetLoaderComponent)
	{
		return false;
	}

	bool bAnyRequested = false;

	UDA_WeaponAnimationSet* AnimationSet = nullptr;
	if (ResolveActiveAnimationSet(AnimationSet) && AnimationSet)
	{
		const TArray<TSoftObjectPtr<UAnimMontage>> Montages = {
			AnimationSet->EquipMontage,
			AnimationSet->UnequipMontage,
			AnimationSet->FireMontage,
			AnimationSet->ReloadMontage,
			AnimationSet->EnterAimMontage,
			AnimationSet->ExitAimMontage,
			AnimationSet->WeaponEquipMontage,
			AnimationSet->WeaponUnequipMontage,
			AnimationSet->WeaponFireMontage,
			AnimationSet->WeaponReloadMontage,
			AnimationSet->WeaponEnterAimMontage,
			AnimationSet->WeaponExitAimMontage};

		for (const TSoftObjectPtr<UAnimMontage>& MontageRef : Montages)
		{
			if (!MontageRef.IsNull())
			{
				bAnyRequested |= AssetLoaderComponent->RequestAsyncLoadAsset(TSoftObjectPtr<UObject>(MontageRef.ToSoftObjectPath()), true);
			}
		}
	}

	UDA_WeaponEffectsConfig* EffectsConfig = nullptr;
	if (ResolveActiveEffectsConfig(EffectsConfig) && EffectsConfig)
	{
		if (!EffectsConfig->MuzzleFx.IsNull())
		{
			bAnyRequested |= AssetLoaderComponent->RequestAsyncLoadAsset(TSoftObjectPtr<UObject>(EffectsConfig->MuzzleFx.ToSoftObjectPath()), true);
		}

		if (!EffectsConfig->ImpactFx.IsNull())
		{
			bAnyRequested |= AssetLoaderComponent->RequestAsyncLoadAsset(TSoftObjectPtr<UObject>(EffectsConfig->ImpactFx.ToSoftObjectPath()), true);
		}

		if (!EffectsConfig->FireSound.IsNull())
		{
			bAnyRequested |= AssetLoaderComponent->RequestAsyncLoadAsset(TSoftObjectPtr<UObject>(EffectsConfig->FireSound.ToSoftObjectPath()), true);
		}

		if (!EffectsConfig->DryFireSound.IsNull())
		{
			bAnyRequested |= AssetLoaderComponent->RequestAsyncLoadAsset(TSoftObjectPtr<UObject>(EffectsConfig->DryFireSound.ToSoftObjectPath()), true);
		}

		if (!EffectsConfig->ImpactSound.IsNull())
		{
			bAnyRequested |= AssetLoaderComponent->RequestAsyncLoadAsset(TSoftObjectPtr<UObject>(EffectsConfig->ImpactSound.ToSoftObjectPath()), true);
		}

		for (const FMTPSFImpactEffectRule& Rule : EffectsConfig->ImpactRules)
		{
			if (!Rule.ImpactFx.IsNull())
			{
				bAnyRequested |= AssetLoaderComponent->RequestAsyncLoadAsset(TSoftObjectPtr<UObject>(Rule.ImpactFx.ToSoftObjectPath()), true);
			}

			if (!Rule.ImpactSound.IsNull())
			{
				bAnyRequested |= AssetLoaderComponent->RequestAsyncLoadAsset(TSoftObjectPtr<UObject>(Rule.ImpactSound.ToSoftObjectPath()), true);
			}
		}
	}

	return bAnyRequested;
}

bool UMTPSFAnimationEffectsComponent::PlayCurrentWeaponFirePresentation(const FMTPSFShotResult& ShotResult)
{
	UDA_WeaponAnimationSet* AnimationSet = nullptr;
	ResolveActiveAnimationSet(AnimationSet);

	UDA_WeaponEffectsConfig* EffectsConfig = nullptr;
	ResolveActiveEffectsConfig(EffectsConfig);

	bool bPlayedAny = false;

	if (ShotResult.bFired)
	{
		if (AnimationSet && bPlayFireMontage)
		{
			// Automatic fire ticks rapidly; restarting the same montage each shot stacks blends and can flip the mesh/socket pose.
			bPlayedAny |= PlayMontageFromSoft(AnimationSet->FireMontage, false);
			bPlayedAny |= PlayWeaponActorMontageFromSoft(AnimationSet->WeaponFireMontage, false);
		}

		PlayMuzzleEffects(EffectsConfig);
		PlayCameraShake(EffectsConfig);
		bPlayedAny = true;

		for (const FHitResult& HitResult : ShotResult.HitResults)
		{
			PlayImpactEffects(EffectsConfig, HitResult);
		}
	}
	else if (ShotResult.bOutOfAmmo && EffectsConfig && !EffectsConfig->DryFireSound.IsNull())
	{
		if (USoundBase* DrySound = EffectsConfig->DryFireSound.LoadSynchronous())
		{
			const FVector SoundLocation = GetOwner() ? GetOwner()->GetActorLocation() : FVector::ZeroVector;
			UGameplayStatics::PlaySoundAtLocation(this, DrySound, SoundLocation);
			bPlayedAny = true;
		}
	}

	return bPlayedAny;
}

bool UMTPSFAnimationEffectsComponent::PlayCurrentWeaponReloadPresentation()
{
	UDA_WeaponAnimationSet* AnimationSet = nullptr;
	if (!ResolveActiveAnimationSet(AnimationSet) || !AnimationSet)
	{
		return false;
	}

	const bool bCharacterPlayed = PlayMontageFromSoft(AnimationSet->ReloadMontage);
	const bool bWeaponPlayed = PlayWeaponActorMontageFromSoft(AnimationSet->WeaponReloadMontage);
	return bCharacterPlayed || bWeaponPlayed;
}

bool UMTPSFAnimationEffectsComponent::PlayCurrentWeaponEquipPresentation()
{
	UDA_WeaponAnimationSet* AnimationSet = nullptr;
	if (!ResolveActiveAnimationSet(AnimationSet) || !AnimationSet)
	{
		return false;
	}

	const bool bCharacterPlayed = PlayMontageFromSoft(AnimationSet->EquipMontage);
	const bool bWeaponPlayed = PlayWeaponActorMontageFromSoft(AnimationSet->WeaponEquipMontage);
	return bCharacterPlayed || bWeaponPlayed;
}

bool UMTPSFAnimationEffectsComponent::PlayCurrentWeaponUnequipPresentation()
{
	UDA_WeaponAnimationSet* AnimationSet = nullptr;
	if (!ResolveActiveAnimationSet(AnimationSet) || !AnimationSet)
	{
		return false;
	}

	const bool bCharacterPlayed = PlayMontageFromSoft(AnimationSet->UnequipMontage);
	const bool bWeaponPlayed = PlayWeaponActorMontageFromSoft(AnimationSet->WeaponUnequipMontage);
	return bCharacterPlayed || bWeaponPlayed;
}

void UMTPSFAnimationEffectsComponent::HandleWeaponEquipped(const EMTPSFWeaponSlot Slot, const FName WeaponId)
{
	PlayCurrentWeaponEquipPresentation();

	if (bPreloadAssetsOnWeaponChange)
	{
		PreloadActivePresentationAssets();
	}
}

void UMTPSFAnimationEffectsComponent::HandleWeaponUnequipped(const EMTPSFWeaponSlot Slot, const FName WeaponId)
{
	PlayCurrentWeaponUnequipPresentation();
}

void UMTPSFAnimationEffectsComponent::HandleActiveWeaponChanged(const EMTPSFWeaponSlot NewActiveSlot)
{
	if (bPreloadAssetsOnWeaponChange)
	{
		PreloadActivePresentationAssets();
	}
}

void UMTPSFAnimationEffectsComponent::HandleShotResolved(const FMTPSFShotResult& ShotResult)
{
	PlayCurrentWeaponFirePresentation(ShotResult);
}

void UMTPSFAnimationEffectsComponent::HandleDryFire(const FName WeaponId)
{
	UDA_WeaponEffectsConfig* EffectsConfig = nullptr;
	if (!ResolveActiveEffectsConfig(EffectsConfig) || !EffectsConfig || EffectsConfig->DryFireSound.IsNull())
	{
		return;
	}

	if (USoundBase* DrySound = EffectsConfig->DryFireSound.LoadSynchronous())
	{
		const FVector SoundLocation = GetOwner() ? GetOwner()->GetActorLocation() : FVector::ZeroVector;
		UGameplayStatics::PlaySoundAtLocation(this, DrySound, SoundLocation);
	}
}

void UMTPSFAnimationEffectsComponent::HandleReloaded(const FName WeaponId, const int32 NewLoadedAmmo, const int32 NewReserveAmmo)
{
	PlayCurrentWeaponReloadPresentation();
}

void UMTPSFAnimationEffectsComponent::HandleAimingChanged(const bool bNewAimingState)
{
	UDA_WeaponAnimationSet* AnimationSet = nullptr;
	if (!ResolveActiveAnimationSet(AnimationSet) || !AnimationSet)
	{
		return;
	}

	const TSoftObjectPtr<UAnimMontage>& MontageRef = bNewAimingState ? AnimationSet->EnterAimMontage : AnimationSet->ExitAimMontage;
	PlayMontageFromSoft(MontageRef);

	const TSoftObjectPtr<UAnimMontage>& WeaponMontageRef = bNewAimingState ? AnimationSet->WeaponEnterAimMontage : AnimationSet->WeaponExitAimMontage;
	PlayWeaponActorMontageFromSoft(WeaponMontageRef);
}

void UMTPSFAnimationEffectsComponent::HandleMantleStarted(const FMTPSFMantleDetection& Detection)
{
	// Mantle montage playback is handled by MantleComponent itself. Hook exists for extensions.
}

void UMTPSFAnimationEffectsComponent::HandleMantleEnded(const bool bSuccess, const bool bLowMantle)
{
	// Extension hook for future posture/land effects.
}
