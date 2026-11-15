#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BR_IntroCinematic.generated.h"

class ABR_Aeroplane;
class APlayerController;
class UCameraComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class USkeletalMeshComponent;
class UStaticMeshComponent;
class UPointLightComponent;
class UTextRenderComponent;

/**
 * Client-only intro played during PreMatch: the transport flies over open sea, hits a glitch-matrix wall in the sky,
 * and bursts out of a rift at the start of this match's route. Ends on the plane's orbit camera pose.
 */
UCLASS(Blueprintable)
class BATTLEROYALEFRAMEWORK_API ABR_IntroCinematic : public AActor
{
	GENERATED_BODY()

public:
	ABR_IntroCinematic();

	void Init(APlayerController* InPC, const FVector& InRouteStart, const FVector& InRouteEnd, float InDuration, TSubclassOf<ABR_Aeroplane> PlaneClass);

	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	float GetTime() const { return Time; }
	float GetDuration() const { return Duration; }
	float GetGlitch() const { return GlitchAlpha; }
	bool IsFinished() const { return bFinished; }

	UPROPERTY(VisibleAnywhere, Category = "BattleRoyale|Intro")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, Category = "BattleRoyale|Intro")
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY(VisibleAnywhere, Category = "BattleRoyale|Intro")
	TObjectPtr<USkeletalMeshComponent> Plane;

	UPROPERTY(VisibleAnywhere, Category = "BattleRoyale|Intro")
	TObjectPtr<UStaticMeshComponent> ProjectPlane;

	UPROPERTY(VisibleAnywhere, Category = "BattleRoyale|Intro")
	TObjectPtr<UStaticMeshComponent> Wall;

	UPROPERTY(VisibleAnywhere, Category = "BattleRoyale|Intro")
	TObjectPtr<UStaticMeshComponent> WallBack;

	UPROPERTY(VisibleAnywhere, Category = "BattleRoyale|Intro")
	TObjectPtr<UStaticMeshComponent> Rift;

	UPROPERTY(VisibleAnywhere, Category = "BattleRoyale|Intro")
	TObjectPtr<UPointLightComponent> MatrixLight;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextRenderComponent>> MatrixCode;

	UPROPERTY(Transient)
	TObjectPtr<UTextRenderComponent> MatrixFill;

	UPROPERTY(EditAnywhere, Category = "BattleRoyale|Intro")
	TSoftObjectPtr<UMaterialInterface> GlitchMaterial;

	UPROPERTY(EditAnywhere, Category = "BattleRoyale|Intro")
	TSoftObjectPtr<UMaterialInterface> MatrixMaterial;

	/** Matrix shader "Fall" param: flip sign if the code rain runs upward. */
	UPROPERTY(EditAnywhere, Category = "BattleRoyale|Intro")
	float MatrixFallDirection = 1.0f;

	/** How far behind the route start the "elsewhere" sky of the first shots is. */
	UPROPERTY(EditAnywhere, Category = "BattleRoyale|Intro")
	float ElsewhereDistance = 600000.0f;

	/** Plane orbit camera the intro hands over to (matches ABR_Aeroplane's boom). */
	UPROPERTY(EditAnywhere, Category = "BattleRoyale|Intro")
	FRotator HandoffRotationOffset = FRotator(-12.f, 25.f, 0.f);

protected:
	void Finish();
	void SkipPressed();
	FVector PlaneAt(float T) const;
	void Evaluate(float T, FVector& OutCamLoc, FRotator& OutCamRot, float& OutFov, bool& bOutCut);
	void UpdateEffects(float T, float DeltaSeconds);

	TWeakObjectPtr<APlayerController> PC;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> GlitchMID;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> WallMID;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> WallBackMID;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> RiftMID;

	UPROPERTY(Transient)
	TObjectPtr<UInputComponent> SkipInput;

	FVector RouteStart = FVector::ZeroVector;
	FVector RouteEnd = FVector::ZeroVector;
	FVector Fwd = FVector::ForwardVector;
	FVector Side = FVector::RightVector;
	FVector WallCenter = FVector::ZeroVector;
	FVector RiftCenter = FVector::ZeroVector;
	FVector ShotCCam = FVector::ZeroVector;
	FRotator HandoffRot = FRotator::ZeroRotator;
	FRotator PlaneMeshRotation = FRotator::ZeroRotator;
	float Speed = 6000.0f;
	float BoomLength = 6000.0f;
	float BoomHeight = 600.0f;
	float Duration = 16.0f;
	float Time = 0.0f;
	float GlitchAlpha = 0.0f;
	float WallScale = 3000.0f;
	float RiftScale = 900.0f;
	FRotator SmoothedRot = FRotator::ZeroRotator;
	int32 LastShot = -1;
	bool bFinished = false;
	bool bInitialised = false;
};
