#include "AI/BR_BotBrainComponent.h"
#include "AI/BR_BotController.h"
#include "Actors/BR_Aeroplane.h"
#include "Components/CapsuleComponent.h"
#include "Components/Match/BR_MatchFlowComponent.h"
#include "Components/Player/BR_DamageReceiverComponent.h"
#include "Components/Player/BR_SkydiveComponent.h"
#include "Components/Player/BR_SwimComponent.h"
#include "Components/World/BR_ZoneManagerComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Game/BR_Character.h"
#include "Game/BR_GameState.h"
#include "Game/BR_PlayerState.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Items/BR_BackpackComponent.h"
#include "Items/BR_ItemPickup.h"
#include "Items/BR_ItemTypes.h"
#include "Weapons/BR_ArsenalComponent.h"
#include "Weapons/BR_GunTypes.h"
#include "Weapons/BR_LootDirector.h"
#include "Weapons/BR_ThrowableComponent.h"
#include "Weapons/BR_WeaponPickup.h"

namespace BRBot
{
	constexpr float WaterZ = -5508.87f;
	constexpr float GrenadeSpeed = 1450.f;
	constexpr float GrenadePitchBias = 10.f;

	TMap<TWeakObjectPtr<AActor>, TWeakObjectPtr<const UBR_BotBrainComponent>> Claims;

	bool ClaimedByOther(AActor* Actor, const UBR_BotBrainComponent* Me)
	{
		const TWeakObjectPtr<const UBR_BotBrainComponent>* Owner = Claims.Find(Actor);
		return Owner && Owner->IsValid() && Owner->Get() != Me;
	}

	float EffectiveRange(const FBR_GunSpec* Spec)
	{
		if (!Spec)
		{
			return 3000.f;
		}
		switch (Spec->Class)
		{
		case EBR_GunClass::Shotgun: return 1200.f;
		case EBR_GunClass::SMG:     return 2800.f;
		case EBR_GunClass::Pistol:  return 2000.f;
		case EBR_GunClass::DMR:     return 12000.f;
		case EBR_GunClass::Sniper:  return 20000.f;
		default:                    return 6000.f;
		}
	}

	float SlotScore(const FBR_GunSpec* Spec, float Distance)
	{
		if (!Spec)
		{
			return -1.f;
		}
		if (Spec->IsPistol())
		{
			return 0.1f;
		}
		const float Range = EffectiveRange(Spec);
		// Best when the target sits at 30..100% of the gun's effective range.
		const float Ratio = Distance / Range;
		float Score = Ratio <= 1.f ? 1.f - FMath::Max(0.f, 0.3f - Ratio) : 1.f / Ratio;
		if (Spec->bBoltAction && Distance < 1500.f)
		{
			Score *= 0.3f;
		}
		return Score;
	}

	bool IsDead(const APawn* Pawn)
	{
		const ABR_Character* C = Cast<ABR_Character>(Pawn);
		return !C || !C->DamageReceiverComponent || C->DamageReceiverComponent->bIsDead || C->IsRagdolled();
	}

	UBR_MatchFlowComponent* GetFlow(const UWorld* World)
	{
		const ABR_GameState* GS = World ? World->GetGameState<ABR_GameState>() : nullptr;
		return GS ? GS->MatchFlowComponent : nullptr;
	}

	UBR_ZoneManagerComponent* GetZone(const UWorld* World)
	{
		const ABR_GameState* GS = World ? World->GetGameState<ABR_GameState>() : nullptr;
		return GS ? GS->ZoneManagerComponent : nullptr;
	}

	FVector RandomDir2D()
	{
		const float A = FMath::FRandRange(0.f, 2.f * PI);
		return FVector(FMath::Cos(A), FMath::Sin(A), 0.f);
	}
}

UBR_BotBrainComponent::UBR_BotBrainComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PrePhysics;
	SetIsReplicatedByDefault(false);
}

void UBR_BotBrainComponent::BeginPlay()
{
	Super::BeginPlay();
	NoiseT = FMath::FRandRange(0.f, 100.f);
	GrenadeCooldown = FMath::FRandRange(6.f, 14.f);
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		SetComponentTickEnabled(false);
	}
}

void UBR_BotBrainComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	ReleaseClaim();
	ReleaseInputs(-1);
	Super::EndPlay(EndPlayReason);
}

ABR_Character* UBR_BotBrainComponent::GetCharacter() const
{
	return Cast<ABR_Character>(GetOwner());
}

AController* UBR_BotBrainComponent::GetController() const
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	return Pawn ? Pawn->GetController() : nullptr;
}

void UBR_BotBrainComponent::SetMode(EBR_BotMode NewMode)
{
	if (Mode == NewMode)
	{
		return;
	}
	if (Mode == EBR_BotMode::Combat)
	{
		ReleaseInputs();
	}
	if (NewMode != EBR_BotMode::Loot)
	{
		ReleaseClaim();
	}
	Mode = NewMode;
	ModeTime = 0.f;
	LastGoalDist = TNumericLimits<float>::Max();
	bHasMoveGoal = false;
	StuckCount = 0;
	StuckTimer = 0.f;
	HealItem = INDEX_NONE;
}

void UBR_BotBrainComponent::ReleaseInputs(int32 Value)
{
	ABR_Character* C = GetCharacter();
	if (!C)
	{
		return;
	}
	if (C->ArsenalComponent)
	{
		C->ArsenalComponent->DebugSetTrigger(Value);
		C->ArsenalComponent->DebugSetAim(Value);
	}
	if (C->ThrowableComponent)
	{
		C->ThrowableComponent->DebugSetHold(Value);
	}
	bTriggerDown = false;
	if (C->HasAuthority())
	{
		C->DebugSetSprint(false);
		C->UnCrouch();
	}
}

void UBR_BotBrainComponent::ReleaseClaim()
{
	if (AActor* Old = LootTarget.Get())
	{
		if (!BRBot::ClaimedByOther(Old, this))
		{
			BRBot::Claims.Remove(Old);
		}
	}
	LootTarget = nullptr;
}

FVector UBR_BotBrainComponent::EyeLocation() const
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	return Pawn ? Pawn->GetPawnViewLocation() : FVector::ZeroVector;
}

bool UBR_BotBrainComponent::IsInWater(const FVector& Point) const
{
	return Point.Z < BRBot::WaterZ + 80.f;
}

bool UBR_BotBrainComponent::GroundAt(const FVector2D& XY, FVector& OutGround) const
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}
	FHitResult Hit;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BRBotGround), false, GetOwner());
	const FVector Start(XY.X, XY.Y, 250000.f);
	const FVector End(XY.X, XY.Y, -30000.f);
	if (!World->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params))
	{
		return false;
	}
	OutGround = Hit.ImpactPoint;
	return !IsInWater(OutGround) && Hit.ImpactNormal.Z > 0.7f;
}

bool UBR_BotBrainComponent::DryAround(const FVector2D& XY, float Radius) const
{
	FVector Ground;
	if (!GroundAt(XY, Ground))
	{
		return false;
	}
	for (int32 I = 0; I < 8; ++I)
	{
		const float A = I * PI / 4.f;
		if (!GroundAt(XY + FVector2D(FMath::Cos(A), FMath::Sin(A)) * Radius, Ground))
		{
			return false;
		}
	}
	return true;
}

bool UBR_BotBrainComponent::FindShore(FVector& OutGoal) const
{
	const ABR_Character* C = GetCharacter();
	if (!C)
	{
		return false;
	}
	const FVector2D Loc(C->GetActorLocation());
	FVector Ground;
	for (float Dist = 600.f; Dist <= 12000.f; Dist *= 1.5f)
	{
		const float Offset = FMath::FRandRange(0.f, PI / 8.f);
		for (int32 I = 0; I < 16; ++I)
		{
			const float A = Offset + I * PI / 8.f;
			// Gentle shores only: a cliff straight out of the water can't be climbed.
			if (GroundAt(Loc + FVector2D(FMath::Cos(A), FMath::Sin(A)) * Dist, Ground) && Ground.Z < BRBot::WaterZ + 700.f + Dist * 0.15f)
			{
				OutGoal = Ground;
				return true;
			}
		}
	}
	return false;
}

// ---------------------------------------------------------------------------------------------
// Main loop

void UBR_BotBrainComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	ABR_Character* C = GetCharacter();
	AController* Ctrl = GetController();
	UWorld* World = GetWorld();
	if (!C || !Ctrl || !World || !C->HasAuthority() || DeltaTime <= 0.f)
	{
		return;
	}
	if (BRBot::IsDead(C))
	{
		if (Mode != EBR_BotMode::Dead)
		{
			ReleaseInputs();
			SetMode(EBR_BotMode::Dead);
		}
		SetComponentTickEnabled(false);
		return;
	}

	ModeTime += DeltaTime;
	NoiseT += DeltaTime;

	UBR_MatchFlowComponent* Flow = BRBot::GetFlow(World);
	const EBR_MatchPhase Phase = Flow ? Flow->GetMatchPhase() : EBR_MatchPhase::InMatch;
	const ABR_Aeroplane* Plane = Flow ? Flow->GetActivePlane() : nullptr;
	const EBR_SkydiveState Sky = C->SkydiveComponent ? C->SkydiveComponent->GetSkydiveState() : EBR_SkydiveState::None;

	if (Plane && Plane->IsSeated(C))
	{
		if (Mode != EBR_BotMode::Plane)
		{
			SetMode(EBR_BotMode::Plane);
			PickDropTarget();
		}
		TickPlane(DeltaTime);
		return;
	}
	if (Sky == EBR_SkydiveState::Freefall)
	{
		if (Mode != EBR_BotMode::Freefall)
		{
			if (Mode != EBR_BotMode::Plane)
			{
				PickDropTarget();
			}
			SetMode(EBR_BotMode::Freefall);
			DeployHeight = FMath::FRandRange(22000.f, 42000.f);
		}
		TickFreefall(DeltaTime);
		return;
	}
	if (Sky == EBR_SkydiveState::Parachute)
	{
		SetMode(EBR_BotMode::Parachute);
		TickParachute(DeltaTime);
		return;
	}
	if (Phase <= EBR_MatchPhase::PreMatch)
	{
		SetMode(EBR_BotMode::Lobby);
		TickLobby(DeltaTime);
		return;
	}
	if (Mode == EBR_BotMode::Lobby || Mode == EBR_BotMode::Plane || Mode == EBR_BotMode::Freefall || Mode == EBR_BotMode::Parachute)
	{
		ReleaseInputs();
		SetMode(EBR_BotMode::Loot);
		// A short look around after touching down, like a player getting their bearings.
		IdleTimer = FMath::FRandRange(0.3f, 1.2f);
		LookAroundYaw = FMath::FRandRange(-60.f, 60.f);
	}

	if (C->SwimComponent && C->SwimComponent->IsSwimming())
	{
		// Get out of the water first, nothing else matters.
		ShoreTimer -= DeltaTime;
		if (ShoreTimer <= 0.f)
		{
			ShoreTimer = 4.f;
			if (!FindShore(ShoreGoal))
			{
				ShoreGoal = C->GetActorLocation() + BRBot::RandomDir2D() * 3000.f;
			}
			StuckCount = 0;
		}
		if (C->ArsenalComponent)
		{
			C->ArsenalComponent->DebugSetTrigger(0);
			C->ArsenalComponent->DebugSetAim(0);
		}
		MoveTowards(ShoreGoal, 50.f, true, DeltaTime);
		if (StuckCount >= 3)
		{
			ShoreTimer = 0.f;
		}
		return;
	}

	PerceiveTimer -= DeltaTime;
	if (PerceiveTimer <= 0.f)
	{
		Perceive();
		PerceiveTimer = FMath::FRandRange(0.18f, 0.3f);
	}

	if (GrenadeStage > 0)
	{
		TickGrenade(DeltaTime);
		return;
	}

	if (Target.IsValid() && Mode != EBR_BotMode::Combat)
	{
		SetMode(EBR_BotMode::Combat);
	}

	switch (Mode)
	{
	case EBR_BotMode::Loot:   TickLoot(DeltaTime); break;
	case EBR_BotMode::Roam:   TickRoam(DeltaTime); break;
	case EBR_BotMode::Combat: TickCombat(DeltaTime); break;
	case EBR_BotMode::Heal:   TickHeal(DeltaTime); break;
	default:                  SetMode(EBR_BotMode::Loot); break;
	}
}

// ---------------------------------------------------------------------------------------------
// Lobby / plane / sky

void UBR_BotBrainComponent::TickLobby(float DeltaTime)
{
	ABR_Character* C = GetCharacter();
	if (!bHasHome)
	{
		Home = C->GetActorLocation();
		bHasHome = true;
		IdleTimer = FMath::FRandRange(0.5f, 4.f);
	}
	if (IdleTimer > 0.f)
	{
		IdleTimer -= DeltaTime;
		LookAroundTimer -= DeltaTime;
		if (LookAroundTimer <= 0.f)
		{
			LookAroundTimer = FMath::FRandRange(1.f, 3.f);
			LookAroundYaw = FMath::FRandRange(-180.f, 180.f);
		}
		SetPitchYaw(FMath::Sin(NoiseT * 0.4f) * 6.f - 4.f, LookAroundYaw, DeltaTime, 1.5f);
		return;
	}
	if (!bHasMoveGoal)
	{
		MoveGoal = Home + BRBot::RandomDir2D() * FMath::FRandRange(200.f, 1400.f);
		bHasMoveGoal = true;
	}
	if (MoveTowards(MoveGoal, 120.f, FMath::Frac(NoiseT * 0.05f) < 0.2f, DeltaTime) || StuckCount >= 2 || ModeTime > 15.f)
	{
		bHasMoveGoal = false;
		StuckCount = 0;
		ModeTime = 0.f;
		IdleTimer = FMath::FRandRange(1.f, 6.f);
		LookAroundYaw = C->GetControlRotation().Yaw + FMath::FRandRange(-90.f, 90.f);
		if (FMath::FRand() < 0.15f)
		{
			C->Jump();
		}
	}
}

void UBR_BotBrainComponent::PickDropTarget()
{
	TArray<FVector4> Areas;
	UBR_LootDirector::GetAreas(Areas);
	const ABR_Character* C = GetCharacter();
	FVector Ground;

	// Mostly named areas (weighted by loot), sometimes a quiet random spot.
	if (Areas.Num() > 0 && FMath::FRand() < 0.85f)
	{
		float Total = 0.f;
		for (const FVector4& A : Areas)
		{
			Total += FMath::Pow(FMath::Max(1.f, (float)A.W), 0.7f);
		}
		float Pick = FMath::FRandRange(0.f, Total);
		const FVector4* Chosen = &Areas[0];
		for (const FVector4& A : Areas)
		{
			Pick -= FMath::Pow(FMath::Max(1.f, (float)A.W), 0.7f);
			if (Pick <= 0.f)
			{
				Chosen = &A;
				break;
			}
		}
		for (int32 Try = 0; Try < 12; ++Try)
		{
			const FVector2D XY = FVector2D(Chosen->X, Chosen->Y) + FVector2D(BRBot::RandomDir2D()) * FMath::FRandRange(0.f, (float)Chosen->Z * 0.6f);
			if (GroundAt(XY, Ground) && DryAround(XY, 2500.f))
			{
				DropTarget = Ground;
				break;
			}
			DropTarget = FVector(Chosen->X, Chosen->Y, 0.f);
		}
	}
	else
	{
		DropTarget = C ? C->GetActorLocation() : FVector::ZeroVector;
		for (int32 Try = 0; Try < 12; ++Try)
		{
			const FVector2D XY(FMath::FRandRange(-180000.f, 180000.f), FMath::FRandRange(-180000.f, 180000.f));
			if (GroundAt(XY, Ground) && DryAround(XY, 3000.f))
			{
				DropTarget = Ground;
				break;
			}
		}
	}

	JumpDistance = FMath::FRandRange(15000.f, 70000.f);
	BestPlaneDist = TNumericLimits<float>::Max();
	PlaneTime = 0.f;
	ReactionDelay = FMath::FRandRange(1.5f, 6.f);
}

void UBR_BotBrainComponent::TickPlane(float DeltaTime)
{
	ABR_Character* C = GetCharacter();
	UBR_MatchFlowComponent* Flow = BRBot::GetFlow(GetWorld());
	ABR_Aeroplane* Plane = Flow ? Flow->GetActivePlane() : nullptr;
	if (!Plane)
	{
		return;
	}
	PlaneTime += DeltaTime;
	const float D = FVector::Dist2D(Plane->GetActorLocation(), DropTarget);
	bool bJump = false;
	if (PlaneTime > ReactionDelay)
	{
		bJump = D < JumpDistance || D > BestPlaneDist + 4000.f;
	}
	BestPlaneDist = FMath::Min(BestPlaneDist, D);
	if (bJump)
	{
		Plane->RequestJump(C);
	}
}

void UBR_BotBrainComponent::TickFreefall(float DeltaTime)
{
	ABR_Character* C = GetCharacter();
	UBR_SkydiveComponent* Sky = C->SkydiveComponent;
	FVector To = DropTarget - C->GetActorLocation();
	To.Z = 0.f;
	const float D = To.Size();
	const float Height = Sky ? Sky->GetHeightAboveGround() : 50000.f;
	const float Yaw = To.Rotation().Yaw;

	// Far away: belly-down glide for distance. Close: dive nose-down for speed.
	float Pitch = D > Height * 0.9f ? 0.f : -75.f;
	if (D < 2500.f)
	{
		Pitch = -89.f;
	}
	SetPitchYaw(Pitch, Yaw, DeltaTime, 2.5f);
	if (D > 1500.f)
	{
		C->AddMovementInput(FRotator(0.f, Yaw, 0.f).Vector(), 1.f);
	}

	if (Sky && Sky->CanDeployParachute() && Height < DeployHeight)
	{
		Sky->DeployParachute();
	}
}

void UBR_BotBrainComponent::TickParachute(float DeltaTime)
{
	ABR_Character* C = GetCharacter();
	const UBR_SkydiveComponent* Sky = C->SkydiveComponent;
	FVector To = DropTarget - C->GetActorLocation();
	To.Z = 0.f;
	const float D = To.Size();
	const float Height = Sky ? Sky->GetHeightAboveGround() : 10000.f;
	ShoreTimer -= DeltaTime;
	if (ShoreTimer <= 0.f)
	{
		// Drifting over water: re-aim at the nearest dry land like a player would.
		ShoreTimer = 2.f;
		FVector Ground;
		if (!GroundAt(FVector2D(DropTarget), Ground) || D > Height * 3.f)
		{
			const FVector2D Here(C->GetActorLocation());
			for (int32 I = 0; I < 16; ++I)
			{
				const FVector2D XY = Here + FVector2D(BRBot::RandomDir2D()) * FMath::FRandRange(500.f, FMath::Max(1000.f, Height * 2.f));
				if (GroundAt(XY, Ground) && DryAround(XY, 1500.f))
				{
					DropTarget = Ground;
					break;
				}
			}
		}
	}
	const float Yaw = To.Rotation().Yaw;
	SetPitchYaw(-25.f, Yaw, DeltaTime, 2.f);

	// Close enough to overshoot: push forward to come down steeper; far: let the canopy glide.
	const FVector Fwd = FRotator(0.f, Yaw, 0.f).Vector();
	if (D < 600.f || D < Height * 0.6f)
	{
		C->AddMovementInput(Fwd, 1.f);
	}
	else if (D < Height * 1.2f)
	{
		C->AddMovementInput(Fwd, 0.5f);
	}
}

// ---------------------------------------------------------------------------------------------
// Looting / roaming

bool UBR_BotBrainComponent::FindLoot()
{
	ABR_Character* C = GetCharacter();
	UWorld* World = GetWorld();
	UBR_ArsenalComponent* Arsenal = C->ArsenalComponent;
	UBR_BackpackComponent* Backpack = C->BackpackComponent;
	if (!Arsenal || !Backpack)
	{
		return false;
	}

	const FVector Loc = C->GetActorLocation();
	const float Radius = 5000.f;
	const float RadiusSq = Radius * Radius;

	int32 Primaries = 0;
	TSet<FName> AmmoNeeded;
	for (int32 S = 0; S < UBR_ArsenalComponent::NumSlots; ++S)
	{
		const FBR_GunSlot& Slot = Arsenal->GetSlot(S);
		if (const FBR_GunSpec* Spec = BRGuns::Get(Slot.Gun))
		{
			AmmoNeeded.Add(Spec->Ammo);
			if (S != UBR_ArsenalComponent::PistolSlot)
			{
				++Primaries;
			}
		}
	}
	const bool bHasPistol = !Arsenal->GetSlot(UBR_ArsenalComponent::PistolSlot).IsEmpty();

	AActor* Best = nullptr;
	float BestScore = 0.f;
	auto Consider = [&](AActor* Actor, float Value)
	{
		if (Value <= 0.f)
		{
			return;
		}
		const float Dist = FVector::Dist(Loc, Actor->GetActorLocation());
		const float Score = Value / (1.f + Dist / 800.f);
		if (Score > BestScore)
		{
			BestScore = Score;
			Best = Actor;
		}
	};
	auto Skip = [&](AActor* Actor)
	{
		if (!IsValid(Actor) || Actor->IsHidden() || Blacklist.Contains(Actor) || BRBot::ClaimedByOther(Actor, this))
		{
			return true;
		}
		const FVector P = Actor->GetActorLocation();
		return FVector::DistSquared(P, Loc) > RadiusSq || IsInWater(P) || FMath::Abs(P.Z - Loc.Z) > 350.f + FVector::Dist2D(P, Loc) * 0.15f;
	};

	for (TActorIterator<ABR_WeaponPickup> It(World); It; ++It)
	{
		if (Skip(*It))
		{
			continue;
		}
		const FBR_GunSpec* Spec = BRGuns::Get(It->GetGunIndex());
		if (!Spec)
		{
			continue;
		}
		float Value = 0.f;
		if (Spec->IsPistol())
		{
			Value = bHasPistol ? 0.f : (Primaries == 0 ? 50.f : 12.f);
		}
		else
		{
			// An unarmed player drops everything else to grab the first rifle they see.
			Value = Primaries == 0 ? 400.f : (Primaries == 1 ? 55.f : 0.f);
		}
		Consider(*It, Value);
	}

	for (TActorIterator<ABR_ItemPickup> It(World); It; ++It)
	{
		if (Skip(*It))
		{
			continue;
		}
		const int32 Item = It->GetItem();
		const FBR_ItemSpec* Spec = BRItems::Get(Item);
		if (!Spec)
		{
			continue;
		}
		const bool bRoom = Backpack->RoomFor(Item) > 0;
		const int32 Have = Backpack->CountItem(Item);
		float Value = 0.f;
		switch (Spec->Kind)
		{
		case EBR_ItemKind::Ammo:
			Value = bRoom && AmmoNeeded.Contains(Spec->Id) && Have < 150 ? 45.f : 0.f;
			break;
		case EBR_ItemKind::Heal:
			Value = bRoom && Have < (Spec->HealAmount < 50.f ? 8 : 2) ? (Spec->HealAmount < 50.f ? 28.f : 38.f) : 0.f;
			break;
		case EBR_ItemKind::Boost:
			Value = bRoom && Have < 3 ? 20.f : 0.f;
			break;
		case EBR_ItemKind::Throwable:
			Value = bRoom && Have < 2 ? (Spec->Id == TEXT("FragGrenade") ? 30.f : 18.f) : 0.f;
			break;
		case EBR_ItemKind::Backpack:
		case EBR_ItemKind::Helmet:
		case EBR_ItemKind::Vest:
			if (Spec->Level > Backpack->GetLevel(Spec->Kind))
			{
				Value = (Spec->Kind == EBR_ItemKind::Backpack && Backpack->GetLevel(Spec->Kind) == 0 ? 90.f : 45.f) + 15.f * Spec->Level;
			}
			break;
		default:
			break;
		}
		Consider(*It, Value);
	}

	ReleaseClaim();
	if (Best)
	{
		LootTarget = Best;
		LootTargetTime = 0.f;
		LastGoalDist = TNumericLimits<float>::Max();
		BRBot::Claims.Add(Best, this);
		StuckCount = 0;
		return true;
	}
	return false;
}

void UBR_BotBrainComponent::MaintainLoadout()
{
	ABR_Character* C = GetCharacter();
	UBR_ArsenalComponent* Arsenal = C->ArsenalComponent;
	if (!Arsenal || Arsenal->IsReloading())
	{
		return;
	}
	const int32 Active = Arsenal->GetActiveSlot();
	const bool bRecentFight = GetWorld()->GetTimeSeconds() - LastCombatTime < 3.f;
	if (Active == INDEX_NONE || Arsenal->GetSlot(Active).IsEmpty())
	{
		for (int32 S = 0; S < UBR_ArsenalComponent::NumSlots; ++S)
		{
			if (!Arsenal->GetSlot(S).IsEmpty() && (Arsenal->GetSlot(S).Mag > 0 || ReserveFor(S) > 0))
			{
				Arsenal->RequestEquip(S);
				return;
			}
		}
		return;
	}
	const FBR_GunSlot& Slot = Arsenal->GetSlot(Active);
	const FBR_GunSpec* Spec = BRGuns::Get(Slot.Gun);
	const int32 Reserve = ReserveFor(Active);
	if (Spec && Reserve > 0 && (Slot.Mag == 0 || (!bRecentFight && Slot.Mag < Spec->MagSize * 0.7f)))
	{
		Arsenal->RequestReload();
		return;
	}
	if (Slot.Mag == 0 && Reserve == 0)
	{
		for (int32 S = 0; S < UBR_ArsenalComponent::NumSlots; ++S)
		{
			if (S != Active && !Arsenal->GetSlot(S).IsEmpty() && (Arsenal->GetSlot(S).Mag > 0 || ReserveFor(S) > 0))
			{
				Arsenal->RequestEquip(S);
				return;
			}
		}
	}
}

int32 UBR_BotBrainComponent::ReserveFor(int32 Slot) const
{
	const ABR_Character* C = GetCharacter();
	if (!C || !C->ArsenalComponent || !C->BackpackComponent || Slot == INDEX_NONE)
	{
		return 0;
	}
	const FBR_GunSlot& S = C->ArsenalComponent->GetSlot(Slot);
	const FBR_GunSpec* Spec = BRGuns::Get(S.Gun);
	return Spec ? S.Reserve + C->BackpackComponent->CountItem(BRItems::IndexOf(Spec->Ammo)) : 0;
}

int32 UBR_BotBrainComponent::BestSlotFor(float Distance) const
{
	const ABR_Character* C = GetCharacter();
	if (!C || !C->ArsenalComponent)
	{
		return INDEX_NONE;
	}
	int32 Best = INDEX_NONE;
	float BestScore = -1.f;
	for (int32 S = 0; S < UBR_ArsenalComponent::NumSlots; ++S)
	{
		const FBR_GunSlot& Slot = C->ArsenalComponent->GetSlot(S);
		if (Slot.IsEmpty() || (Slot.Mag <= 0 && ReserveFor(S) <= 0))
		{
			continue;
		}
		const float Score = BRBot::SlotScore(BRGuns::Get(Slot.Gun), Distance) + (S == C->ArsenalComponent->GetActiveSlot() ? 0.15f : 0.f);
		if (Score > BestScore)
		{
			BestScore = Score;
			Best = S;
		}
	}
	return Best;
}

bool UBR_BotBrainComponent::WantsToHeal(int32& OutItem) const
{
	const ABR_Character* C = GetCharacter();
	const UBR_BackpackComponent* Backpack = C ? C->BackpackComponent : nullptr;
	const UBR_DamageReceiverComponent* Damage = C ? C->DamageReceiverComponent : nullptr;
	if (!Backpack || !Damage || Backpack->IsUsingItem())
	{
		return false;
	}
	const float Health = Damage->GetHealth();
	const TArray<FBR_ItemSpec>& All = BRItems::All();
	int32 BestHeal = INDEX_NONE;
	float BestValue = 0.f;
	int32 BestBoost = INDEX_NONE;
	for (int32 I = 0; I < All.Num(); ++I)
	{
		const FBR_ItemSpec& Spec = All[I];
		if (Backpack->CountItem(I) <= 0)
		{
			continue;
		}
		if (Spec.Kind == EBR_ItemKind::Heal && Health < Spec.HealCap - 5.f)
		{
			// Big heals when badly hurt, bandages for top-ups.
			const float Missing = Spec.HealCap - Health;
			const float Value = FMath::Min(Missing, Spec.HealAmount) - (Spec.HealAmount > Missing + 20.f ? 15.f : 0.f);
			if (Value > BestValue)
			{
				BestValue = Value;
				BestHeal = I;
			}
		}
		else if (Spec.Kind == EBR_ItemKind::Boost && Backpack->GetBoost() < 30.f && BestBoost == INDEX_NONE)
		{
			BestBoost = I;
		}
	}
	if (BestHeal != INDEX_NONE && Health < 80.f)
	{
		OutItem = BestHeal;
		return true;
	}
	if (BestBoost != INDEX_NONE && Health < 90.f)
	{
		OutItem = BestBoost;
		return true;
	}
	return false;
}

void UBR_BotBrainComponent::TickLoot(float DeltaTime)
{
	ABR_Character* C = GetCharacter();
	const float Now = GetWorld()->GetTimeSeconds();
	MaintainLoadout();

	if (Now - LastCombatTime > 3.f && WantsToHeal(HealItem))
	{
		const int32 Item = HealItem;
		SetMode(EBR_BotMode::Heal);
		HealItem = Item;
		return;
	}

	const UBR_ZoneManagerComponent* Zone = BRBot::GetZone(GetWorld());
	if (Zone && Zone->bZoneActive && !Zone->IsPointInsideSafeZone(C->GetActorLocation()))
	{
		SetMode(EBR_BotMode::Roam);
		return;
	}

	if (IdleTimer > 0.f)
	{
		IdleTimer -= DeltaTime;
		SetPitchYaw(-6.f + FMath::Sin(NoiseT) * 5.f, LookAroundYaw, DeltaTime, 2.f);
		return;
	}

	LootScanTimer -= DeltaTime;
	AActor* Loot = LootTarget.Get();
	if (!IsValid(Loot) || Loot->IsHidden() || LootScanTimer <= 0.f)
	{
		LootScanTimer = FMath::FRandRange(1.5f, 2.5f);
		if (!FindLoot())
		{
			SetMode(EBR_BotMode::Roam);
			return;
		}
		Loot = LootTarget.Get();
	}
	if (!Loot)
	{
		return;
	}

	LootTargetTime += DeltaTime;
	const FVector Goal = Loot->GetActorLocation();
	const float Dist2D = FVector::Dist2D(C->GetActorLocation(), Goal);
	if (MoveTowards(Goal, 110.f, Dist2D > 1800.f, DeltaTime))
	{
		// Look down at the item like a player walking over it.
		LookAt(Goal, DeltaTime, 6.f);
		if (FMath::Abs(Goal.Z - C->GetActorLocation().Z) < 220.f)
		{
			if (ABR_WeaponPickup* Weapon = Cast<ABR_WeaponPickup>(Loot))
			{
				C->ArsenalComponent->RequestPickup(Weapon);
			}
			else if (ABR_ItemPickup* Item = Cast<ABR_ItemPickup>(Loot))
			{
				C->BackpackComponent->RequestPickup(Item);
			}
		}
		Blacklist.Add(Loot);
		ReleaseClaim();
		LootScanTimer = 0.f;
		if (FMath::FRand() < 0.2f)
		{
			IdleTimer = FMath::FRandRange(0.5f, 1.4f);
			LookAroundYaw = C->GetControlRotation().Yaw + FMath::FRandRange(-120.f, 120.f);
		}
		return;
	}
	if (StuckCount >= 4 || LootTargetTime > 15.f)
	{
		// Unreachable spot (roof, cliff top): give up on everything around it.
		for (TActorIterator<ABR_ItemPickup> It(GetWorld()); It; ++It)
		{
			if (FVector::DistSquared(It->GetActorLocation(), Goal) < 900.f * 900.f)
			{
				Blacklist.Add(*It);
			}
		}
		for (TActorIterator<ABR_WeaponPickup> It(GetWorld()); It; ++It)
		{
			if (FVector::DistSquared(It->GetActorLocation(), Goal) < 900.f * 900.f)
			{
				Blacklist.Add(*It);
			}
		}
		Blacklist.Add(Loot);
		ReleaseClaim();
		LootScanTimer = 0.f;
		StuckCount = 0;
	}
}

bool UBR_BotBrainComponent::ChooseRoamGoal()
{
	const ABR_Character* C = GetCharacter();
	const FVector Loc = C->GetActorLocation();
	const UBR_ZoneManagerComponent* Zone = BRBot::GetZone(GetWorld());
	FVector Ground;
	for (int32 Try = 0; Try < 10; ++Try)
	{
		FVector2D XY;
		if (Zone && Zone->bZoneActive)
		{
			const float R = FMath::Max(2000.f, Zone->TargetRadius > 0.f ? Zone->TargetRadius : Zone->CurrentRadius);
			if (FVector::Dist2D(Loc, Zone->SafeCenter) > R * 0.75f)
			{
				XY = FVector2D(Zone->SafeCenter) + FVector2D(BRBot::RandomDir2D()) * FMath::FRandRange(0.f, R * 0.55f);
			}
			else
			{
				XY = FVector2D(Loc) + FVector2D(BRBot::RandomDir2D()) * FMath::FRandRange(2500.f, 7000.f);
				if (FVector2D::Distance(XY, FVector2D(Zone->SafeCenter)) > R * 0.75f)
				{
					continue;
				}
			}
		}
		else
		{
			XY = FVector2D(Loc) + FVector2D(BRBot::RandomDir2D()) * FMath::FRandRange(3000.f, 9000.f);
			// Usually head for the nearest town not yet searched, where the loot is.
			TArray<FVector4> Areas;
			UBR_LootDirector::GetAreas(Areas);
			int32 BestArea = INDEX_NONE;
			float BestDist = 70000.f;
			for (int32 I = 0; I < Areas.Num(); ++I)
			{
				const float Dist = FVector2D::Distance(FVector2D(Loc), FVector2D(Areas[I].X, Areas[I].Y));
				if (Dist < (float)Areas[I].Z)
				{
					VisitedAreas.Add(I);
				}
				else if (!VisitedAreas.Contains(I) && Dist < BestDist)
				{
					BestDist = Dist;
					BestArea = I;
				}
			}
			if (BestArea != INDEX_NONE && Try < 6)
			{
				XY = FVector2D(Areas[BestArea].X, Areas[BestArea].Y) + FVector2D(BRBot::RandomDir2D()) * FMath::FRandRange(0.f, (float)Areas[BestArea].Z * 0.5f);
			}
		}
		if (GroundAt(XY, Ground))
		{
			MoveGoal = Ground;
			bHasMoveGoal = true;
			return true;
		}
	}
	return false;
}

void UBR_BotBrainComponent::TickRoam(float DeltaTime)
{
	const float Now = GetWorld()->GetTimeSeconds();
	MaintainLoadout();
	if (Now - LastCombatTime > 3.f && WantsToHeal(HealItem))
	{
		const int32 Item = HealItem;
		SetMode(EBR_BotMode::Heal);
		HealItem = Item;
		return;
	}

	const ABR_Character* C = GetCharacter();
	const UBR_ZoneManagerComponent* Zone = BRBot::GetZone(GetWorld());
	const bool bOutside = Zone && Zone->bZoneActive && !Zone->IsPointInsideSafeZone(C->GetActorLocation());

	LootScanTimer -= DeltaTime;
	if (!bOutside && LootScanTimer <= 0.f)
	{
		LootScanTimer = 3.f;
		if (FindLoot())
		{
			SetMode(EBR_BotMode::Loot);
			return;
		}
	}

	if (!bHasMoveGoal && !ChooseRoamGoal())
	{
		return;
	}
	const float Dist = FVector::Dist2D(C->GetActorLocation(), MoveGoal);
	if (MoveTowards(MoveGoal, 300.f, bOutside || Dist > 2500.f, DeltaTime) || StuckCount >= 4)
	{
		bHasMoveGoal = false;
		StuckCount = 0;
	}
}

void UBR_BotBrainComponent::TickHeal(float DeltaTime)
{
	ABR_Character* C = GetCharacter();
	UBR_BackpackComponent* Backpack = C->BackpackComponent;
	if (!Backpack || HealItem == INDEX_NONE)
	{
		SetMode(EBR_BotMode::Loot);
		return;
	}
	C->DebugSetSprint(false);
	if (ModeTime < 0.3f)
	{
		return;
	}
	if (!Backpack->IsUsingItem())
	{
		if (ModeTime < 0.6f)
		{
			Backpack->RequestUse(HealItem);
			return;
		}
		int32 Next = INDEX_NONE;
		if (ModeTime < 20.f && WantsToHeal(Next))
		{
			HealItem = Next;
			ModeTime = 0.f;
			return;
		}
		SetMode(EBR_BotMode::Loot);
		return;
	}
	LookAroundTimer -= DeltaTime;
	if (LookAroundTimer <= 0.f)
	{
		LookAroundTimer = FMath::FRandRange(0.8f, 2.f);
		LookAroundYaw = C->GetControlRotation().Yaw + FMath::FRandRange(-70.f, 70.f);
	}
	SetPitchYaw(-3.f, LookAroundYaw, DeltaTime, 2.f);
}

// ---------------------------------------------------------------------------------------------
// Combat

bool UBR_BotBrainComponent::CanSee(const APawn* Other, const FVector& EyeLoc) const
{
	const UWorld* World = GetWorld();
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BRBotSight), false, GetOwner());
	Params.AddIgnoredActor(Other);
	const FVector Base = Other->GetActorLocation();
	const FVector Points[2] = { Base + FVector(0.f, 0.f, 60.f), Base + FVector(0.f, 0.f, 10.f) };
	for (const FVector& P : Points)
	{
		if (!World->LineTraceTestByChannel(EyeLoc, P, ECC_Visibility, Params))
		{
			return true;
		}
	}
	return false;
}

void UBR_BotBrainComponent::Perceive()
{
	ABR_Character* C = GetCharacter();
	UWorld* World = GetWorld();
	const float Now = World->GetTimeSeconds();
	const FVector Eye = EyeLocation();
	const FRotator View = C->GetControlRotation();
	const FVector Fwd = FRotator(0.f, View.Yaw, 0.f).Vector();

	const bool bHasGun = C->ArsenalComponent && BestSlotFor(3000.f) != INDEX_NONE;
	const ABR_GameState* GS = World->GetGameState<ABR_GameState>();
	const bool bTeams = GS && GS->TeamSize != EBR_TeamSize::Solo;
	const ABR_PlayerState* MyPS = C->GetPlayerState<ABR_PlayerState>();

	APawn* Attacker = nullptr;
	if (const UBR_DamageReceiverComponent* Damage = C->DamageReceiverComponent)
	{
		if (Damage->GetLastDamageTime() > LastDamageSeen)
		{
			LastDamageSeen = Damage->GetLastDamageTime();
			Attacker = Damage->GetLastAttacker();
			LastCombatTime = Now;
		}
	}

	float SightRange = FMath::Lerp(9000.f, 16000.f, Skill);
	if (const FBR_GunSpec* Spec = C->ArsenalComponent ? C->ArsenalComponent->GetActiveSpec() : nullptr)
	{
		SightRange = FMath::Max(SightRange, FMath::Min(BRBot::EffectiveRange(Spec) * 1.2f, 25000.f));
	}

	APawn* Best = nullptr;
	float BestScore = TNumericLimits<float>::Max();
	bool bCurrentVisible = false;
	for (TActorIterator<ABR_Character> It(World); It; ++It)
	{
		ABR_Character* Other = *It;
		if (Other == C || Other->IsHidden() || BRBot::IsDead(Other))
		{
			continue;
		}
		if (Other->SkydiveComponent && Other->SkydiveComponent->GetSkydiveState() != EBR_SkydiveState::None)
		{
			continue;
		}
		if (bTeams && MyPS)
		{
			const ABR_PlayerState* OtherPS = Other->GetPlayerState<ABR_PlayerState>();
			if (OtherPS && OtherPS->TeamId != INDEX_NONE && OtherPS->TeamId == MyPS->TeamId)
			{
				continue;
			}
		}
		const FVector Delta = Other->GetActorLocation() - Eye;
		const float Dist = Delta.Size();
		if (Dist > SightRange)
		{
			continue;
		}
		const bool bIsCurrent = Other == Target.Get();
		const bool bInFov = FVector::DotProduct(Delta.GetSafeNormal2D(), Fwd) > 0.42f;
		const bool bHeard = Dist < 900.f || Other == Attacker || (bIsCurrent && Now - LastSeenTime < 2.f);
		if (!bInFov && !bHeard)
		{
			continue;
		}
		if (!CanSee(Other, Eye))
		{
			continue;
		}
		if (bIsCurrent)
		{
			bCurrentVisible = true;
		}
		const float Score = Dist * (bIsCurrent ? 0.6f : 1.f) * (Other == Attacker ? 0.5f : 1.f);
		if (Score < BestScore)
		{
			BestScore = Score;
			Best = Other;
		}
	}

	if (!bHasGun)
	{
		// Unarmed: no fights, just keep looting (and run if shot).
		Target = nullptr;
		return;
	}

	if (Best)
	{
		if (Best != Target.Get())
		{
			const bool bSurprise = Best == Attacker || FVector::DotProduct((Best->GetActorLocation() - Eye).GetSafeNormal2D(), Fwd) < 0.7f;
			TargetAcquiredTime = Now;
			ReactionDelay = FMath::Lerp(0.65f, 0.22f, Skill) + FMath::FRandRange(0.f, 0.25f) + (bSurprise ? 0.25f : 0.f);
			const float Err = FMath::Lerp(9.f, 3.5f, Skill);
			AimError = FVector2D(FMath::FRandRange(-Err, Err), FMath::FRandRange(-Err * 0.6f, Err * 0.6f));
			BurstTimer = 0.f;
		}
		Target = Best;
		LastSeenLoc = Best->GetActorLocation();
		LastSeenTime = Now;
		LastCombatTime = Now;
	}
	else if (!bCurrentVisible && Attacker && !Target.IsValid())
	{
		// Shot from somewhere unseen: turn towards it and hunt.
		Target = Attacker;
		LastSeenLoc = Attacker->GetActorLocation() + FVector(FMath::FRandRange(-600.f, 600.f), FMath::FRandRange(-600.f, 600.f), 0.f);
		LastSeenTime = Now - 0.5f;
		TargetAcquiredTime = Now;
		ReactionDelay = FMath::Lerp(0.8f, 0.35f, Skill);
	}
}

void UBR_BotBrainComponent::TickCombat(float DeltaTime)
{
	ABR_Character* C = GetCharacter();
	UBR_ArsenalComponent* Arsenal = C->ArsenalComponent;
	UWorld* World = GetWorld();
	const float Now = World->GetTimeSeconds();
	APawn* T = Target.Get();
	if (!T || BRBot::IsDead(T) || !Arsenal)
	{
		Target = nullptr;
		ReleaseInputs();
		SetMode(EBR_BotMode::Loot);
		IdleTimer = FMath::FRandRange(0.4f, 1.2f);
		LookAroundYaw = C->GetControlRotation().Yaw + FMath::FRandRange(-60.f, 60.f);
		return;
	}
	LastCombatTime = Now;
	GrenadeCooldown -= DeltaTime;

	const FVector Eye = EyeLocation();
	const float Dist = FVector::Dist(Eye, T->GetActorLocation());
	const bool bVisible = Now - LastSeenTime < 0.45f;

	WeaponCheckTimer -= DeltaTime;
	if (WeaponCheckTimer <= 0.f && !Arsenal->IsReloading())
	{
		WeaponCheckTimer = FMath::FRandRange(1.f, 2.f);
		const int32 Best = BestSlotFor(Dist);
		if (Best != INDEX_NONE && Best != Arsenal->GetActiveSlot())
		{
			Arsenal->RequestEquip(Best);
		}
	}

	if (!bVisible)
	{
		Arsenal->DebugSetTrigger(0);
		Arsenal->DebugSetAim(0);
		bTriggerDown = false;
		C->UnCrouch();
		if (Now - LastSeenTime > 12.f)
		{
			Target = nullptr;
			SetMode(EBR_BotMode::Loot);
			return;
		}
		if (GrenadeCooldown <= 0.f && Now - LastSeenTime > 1.f && Dist > 900.f && Dist < 3200.f)
		{
			GrenadeCooldown = FMath::FRandRange(8.f, 16.f);
			if (FMath::FRand() < 0.5f)
			{
				StartGrenade();
				return;
			}
		}
		MaintainLoadout();
		// Push to where they were last seen, weapon up.
		if (MoveTowards(LastSeenLoc, 250.f, false, DeltaTime, false))
		{
			LookAroundTimer -= DeltaTime;
			if (LookAroundTimer <= 0.f)
			{
				LookAroundTimer = FMath::FRandRange(0.6f, 1.5f);
				LookAroundYaw = C->GetControlRotation().Yaw + FMath::FRandRange(-100.f, 100.f);
			}
			SetPitchYaw(-2.f, LookAroundYaw, DeltaTime, 3.f);
		}
		else
		{
			LookAt(LastSeenLoc + FVector(0.f, 0.f, 60.f), DeltaTime, 5.f);
		}
		return;
	}

	// Aim: error shrinks while tracking; small hand noise remains.
	AimError *= FMath::Exp(-DeltaTime * (0.9f + Skill * 1.8f));
	const FVector TargetVel = T->GetVelocity();
	const float Lateral = FVector::CrossProduct((T->GetActorLocation() - Eye).GetSafeNormal(), TargetVel).Size();
	const float Noise = FMath::Lerp(1.4f, 0.4f, Skill) + Lateral / 900.f;
	const FVector AimPoint = T->GetActorLocation() + FVector(0.f, 0.f, FMath::Lerp(35.f, 55.f, Skill));
	FRotator Desired = (AimPoint - Eye).Rotation();
	Desired.Yaw += AimError.X + FMath::Sin(NoiseT * 2.3f) * Noise;
	Desired.Pitch += AimError.Y + FMath::Sin(NoiseT * 3.1f + 1.f) * Noise * 0.6f;
	SetPitchYaw(Desired.Pitch, Desired.Yaw, DeltaTime, FMath::Lerp(6.f, 13.f, Skill));
	const FRotator Current = C->GetControlRotation();
	const float OffAngle = FMath::Abs(FRotator::NormalizeAxis(Current.Yaw - Desired.Yaw)) + FMath::Abs(FRotator::NormalizeAxis(Current.Pitch - Desired.Pitch));

	const FBR_GunSpec* Spec = Arsenal->GetActiveSpec();
	const int32 Active = Arsenal->GetActiveSlot();
	const bool bArmed = Spec && Active != INDEX_NONE && Arsenal->CanUseWeapon();
	const int32 Mag = Active != INDEX_NONE ? Arsenal->GetSlot(Active).Mag : 0;
	if (bArmed && Mag == 0 && !Arsenal->IsReloading())
	{
		MaintainLoadout();
	}

	Arsenal->DebugSetAim(bArmed && Dist > 1500.f ? 1 : 0);

	const bool bReady = bArmed && Mag > 0 && Now - TargetAcquiredTime > ReactionDelay && OffAngle < 6.f + 800.f / FMath::Max(Dist, 100.f);
	BurstTimer -= DeltaTime;
	if (!bReady)
	{
		bTriggerDown = false;
	}
	else if (Spec->bAutomatic)
	{
		if (BurstTimer <= 0.f)
		{
			bTriggerDown = !bTriggerDown;
			if (bTriggerDown)
			{
				BurstTimer = Dist < 2000.f ? FMath::FRandRange(0.35f, 0.9f) : FMath::FRandRange(0.12f, 0.3f);
			}
			else
			{
				BurstTimer = FMath::FRandRange(0.12f, 0.35f) + Dist / 20000.f;
			}
		}
	}
	else
	{
		if (bTriggerDown)
		{
			bTriggerDown = false;
		}
		else if (BurstTimer <= 0.f)
		{
			bTriggerDown = true;
			BurstTimer = 60.f / FMath::Max(Spec->RPM, 30.f) + (Spec->bBoltAction ? FMath::FRandRange(0.6f, 1.2f) : FMath::FRandRange(0.12f, 0.35f)) + Dist / 30000.f;
		}
	}
	Arsenal->DebugSetTrigger(bTriggerDown ? 1 : 0);

	// Movement: keep a comfortable range, strafe, sometimes crouch or hop.
	C->DebugSetSprint(false);
	StrafeTimer -= DeltaTime;
	if (StrafeTimer <= 0.f)
	{
		StrafeTimer = FMath::FRandRange(0.5f, 1.6f);
		StrafeSign = FMath::FRand() < 0.5f ? -1.f : 1.f;
		if (FMath::FRand() < 0.25f)
		{
			StrafeSign = 0.f;
		}
	}
	const float Range = BRBot::EffectiveRange(Spec);
	const FVector ToT = (T->GetActorLocation() - C->GetActorLocation()).GetSafeNormal2D();
	const FVector Right = FVector::CrossProduct(FVector::UpVector, ToT);
	float Forward = 0.f;
	if (Dist > Range)
	{
		Forward = 1.f;
	}
	else if (Dist < Range * 0.25f && Spec && Spec->Class != EBR_GunClass::Shotgun)
	{
		Forward = -0.6f;
	}

	CrouchTimer -= DeltaTime;
	if (CrouchTimer <= 0.f)
	{
		CrouchTimer = FMath::FRandRange(1.f, 3.f);
		if (Dist > 3500.f && FMath::FRand() < 0.45f)
		{
			C->Crouch();
		}
		else
		{
			C->UnCrouch();
		}
	}
	const bool bCrouched = C->bIsCrouched;
	FVector Move = ToT * Forward + Right * StrafeSign * (bCrouched ? 0.f : 1.f);
	if (!Move.IsNearlyZero())
	{
		bool bCanJump = false;
		if (!IsBlocked(C->GetActorLocation(), Move.GetSafeNormal2D(), bCanJump))
		{
			C->AddMovementInput(Move.GetSafeNormal2D(), FMath::Min(1.f, Move.Size()));
		}
		else
		{
			StrafeSign = -StrafeSign;
		}
	}
	if (Dist < 1500.f && FMath::FRand() < DeltaTime * 0.12f)
	{
		C->Jump();
	}

	if (GrenadeCooldown <= 0.f && Dist > 1200.f && Dist < 3200.f)
	{
		GrenadeCooldown = FMath::FRandRange(8.f, 16.f);
		if (FMath::FRand() < 0.3f)
		{
			StartGrenade();
		}
	}
}

void UBR_BotBrainComponent::StartGrenade()
{
	ABR_Character* C = GetCharacter();
	if (!C->ThrowableComponent || !C->BackpackComponent || !C->ArsenalComponent)
	{
		return;
	}
	int32 Item = BRItems::IndexOf(TEXT("FragGrenade"));
	if (C->BackpackComponent->CountItem(Item) <= 0)
	{
		Item = BRItems::IndexOf(TEXT("Molotov"));
		if (C->BackpackComponent->CountItem(Item) <= 0)
		{
			return;
		}
	}
	C->ArsenalComponent->DebugSetTrigger(0);
	C->ArsenalComponent->DebugSetAim(0);
	bTriggerDown = false;
	GrenadeReturnSlot = C->ArsenalComponent->GetActiveSlot();
	C->ThrowableComponent->DebugSetHold(0);
	C->ThrowableComponent->DebugSetUnder(0);
	C->ThrowableComponent->RequestReady(Item);
	GrenadeStage = 1;
	GrenadeTimer = 0.f;
}

void UBR_BotBrainComponent::TickGrenade(float DeltaTime)
{
	ABR_Character* C = GetCharacter();
	UBR_ThrowableComponent* Throwable = C->ThrowableComponent;
	GrenadeTimer += DeltaTime;

	// Ballistic pitch for the throw speed so the nade lands near the last seen spot.
	const FVector Eye = EyeLocation();
	const FVector Rel = LastSeenLoc - Eye;
	const float D = FMath::Max(100.f, FVector(Rel.X, Rel.Y, 0.f).Size());
	const float H = Rel.Z;
	const float V = BRBot::GrenadeSpeed;
	const float G = 980.f;
	const float Disc = V * V * V * V - G * (G * D * D + 2.f * H * V * V);
	const float Theta = Disc >= 0.f ? FMath::RadiansToDegrees(FMath::Atan((V * V - FMath::Sqrt(Disc)) / (G * D))) : 45.f;
	SetPitchYaw(FMath::Clamp(Theta - BRBot::GrenadePitchBias, -30.f, 60.f), Rel.Rotation().Yaw, DeltaTime, 8.f);

	if (!Throwable)
	{
		GrenadeStage = 0;
		return;
	}
	if (GrenadeStage == 1)
	{
		if (GrenadeTimer > 0.4f && !Throwable->IsReady())
		{
			GrenadeStage = 0;
			return;
		}
		if (GrenadeTimer > 0.7f)
		{
			Throwable->DebugSetHold(1);
			GrenadeStage = 2;
			GrenadeTimer = 0.f;
		}
	}
	else if (GrenadeStage == 2)
	{
		if (GrenadeTimer > FMath::Lerp(0.6f, 1.6f, Skill))
		{
			Throwable->DebugSetHold(0);
			GrenadeStage = 3;
			GrenadeTimer = 0.f;
		}
	}
	else if (GrenadeTimer > 1.f)
	{
		if (GrenadeReturnSlot != INDEX_NONE && C->ArsenalComponent)
		{
			C->ArsenalComponent->RequestEquip(GrenadeReturnSlot);
		}
		GrenadeStage = 0;
	}
}

// ---------------------------------------------------------------------------------------------
// Steering

bool UBR_BotBrainComponent::IsBlocked(const FVector& From, const FVector& Dir, bool& bOutCanJump) const
{
	const ABR_Character* C = GetCharacter();
	const UWorld* World = GetWorld();
	bOutCanJump = false;
	if (!C || !World)
	{
		return false;
	}
	const float HalfHeight = C->GetCapsuleComponent() ? C->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 90.f;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BRBotSteer), false, C);
	const FCollisionShape Sphere = FCollisionShape::MakeSphere(28.f);
	const float Probe = 170.f;
	const FVector Knee = From + FVector(0.f, 0.f, -HalfHeight + 55.f);
	const FVector Chest = From + FVector(0.f, 0.f, HalfHeight * 0.5f);
	FHitResult Hit;
	const bool bKnee = World->SweepSingleByChannel(Hit, Knee, Knee + Dir * Probe, FQuat::Identity, ECC_Pawn, Sphere, Params) && Hit.ImpactNormal.Z < 0.7f;
	if (!bKnee)
	{
		// Don't walk into the sea.
		FHitResult Down;
		const FVector Ahead = From + Dir * 350.f;
		if (World->LineTraceSingleByChannel(Down, Ahead, Ahead - FVector(0.f, 0.f, 3000.f), ECC_Visibility, Params))
		{
			return IsInWater(Down.ImpactPoint) && !IsInWater(From - FVector(0.f, 0.f, HalfHeight));
		}
		return false;
	}
	const bool bChest = World->SweepSingleByChannel(Hit, Chest, Chest + Dir * Probe, FQuat::Identity, ECC_Pawn, Sphere, Params);
	bOutCanJump = !bChest;
	return bChest;
}

bool UBR_BotBrainComponent::MoveTowards(const FVector& Goal, float Accept, bool bSprint, float DeltaTime, bool bFaceMove)
{
	ABR_Character* C = GetCharacter();
	const FVector Loc = C->GetActorLocation();
	FVector To = Goal - Loc;
	To.Z = 0.f;
	const float D = To.Size();
	if (D <= Accept)
	{
		C->DebugSetSprint(false);
		StuckTimer = 0.f;
		return true;
	}
	FVector Dir = To / D;

	if (DetourTimer > 0.f)
	{
		DetourTimer -= DeltaTime;
		Dir = DetourDir;
	}
	else
	{
		AvoidTimer -= DeltaTime;
		if (AvoidTimer <= 0.f)
		{
			AvoidTimer = 0.2f;
			AvoidDir = Dir;
			bool bCanJump = false;
			if (IsBlocked(Loc, Dir, bCanJump))
			{
				static const float Angles[] = { 35.f, -35.f, 70.f, -70.f, 110.f, -110.f, 150.f, -150.f };
				const float Side = FMath::FRand() < 0.5f ? 1.f : -1.f;
				for (float A : Angles)
				{
					const FVector Try = Dir.RotateAngleAxis(A * Side, FVector::UpVector);
					bool bTryJump = false;
					if (!IsBlocked(Loc, Try, bTryJump))
					{
						AvoidDir = Try;
						break;
					}
				}
			}
			else if (bCanJump && C->GetCharacterMovement() && C->GetCharacterMovement()->IsMovingOnGround())
			{
				C->Jump();
			}
		}
		Dir = AvoidDir;
	}

	StuckTimer += DeltaTime;
	if (StuckTimer > 1.2f)
	{
		// Sliding along a wall or cliff moves the pawn but gets no closer: that counts as stuck too.
		if (D > LastGoalDist - 90.f)
		{
			++StuckCount;
			if (FVector::Dist2D(Loc, LastProgressLoc) < 110.f)
			{
				C->Jump();
			}
			if (StuckCount >= 2)
			{
				DetourTimer = FMath::FRandRange(1.f, 2.2f);
				DetourDir = Dir.RotateAngleAxis(FMath::FRand() < 0.5f ? 90.f : -90.f, FVector::UpVector);
			}
		}
		else
		{
			StuckCount = 0;
		}
		LastGoalDist = D;
		LastProgressLoc = Loc;
		StuckTimer = 0.f;
	}

	C->DebugSetSprint(bSprint && !C->bIsCrouched);
	C->AddMovementInput(Dir, 1.f);
	if (bFaceMove)
	{
		LookAlong(Dir, DeltaTime);
	}
	return false;
}

void UBR_BotBrainComponent::LookAt(const FVector& Point, float DeltaTime, float Speed)
{
	const FRotator R = (Point - EyeLocation()).Rotation();
	SetPitchYaw(R.Pitch, R.Yaw, DeltaTime, Speed);
}

void UBR_BotBrainComponent::LookAlong(const FVector& Dir, float DeltaTime)
{
	const float Yaw = Dir.Rotation().Yaw + FMath::Sin(NoiseT * 0.6f) * 14.f + FMath::Sin(NoiseT * 1.7f) * 4.f;
	const float Pitch = -5.f + FMath::Sin(NoiseT * 0.45f) * 5.f;
	SetPitchYaw(Pitch, Yaw, DeltaTime, 3.5f);
}

void UBR_BotBrainComponent::SetPitchYaw(float Pitch, float Yaw, float DeltaTime, float Speed)
{
	AController* Ctrl = GetController();
	if (!Ctrl)
	{
		return;
	}
	const FRotator Current = Ctrl->GetControlRotation().GetNormalized();
	const FRotator Wanted(FMath::Clamp(Pitch, -89.f, 89.f), Yaw, 0.f);
	Ctrl->SetControlRotation(FMath::RInterpTo(Current, Wanted, DeltaTime, Speed));
}

namespace BRBot
{
	static void AutoPlay(const TArray<FString>& Args, UWorld* World)
	{
		APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
		APawn* Pawn = PC ? PC->GetPawn() : nullptr;
		if (!Pawn || !Pawn->HasAuthority())
		{
			return;
		}
		const bool bOn = Args.Num() == 0 || FCString::Atoi(*Args[0]) != 0;
		UBR_BotBrainComponent* Brain = Pawn->FindComponentByClass<UBR_BotBrainComponent>();
		if (bOn && !Brain)
		{
			Brain = NewObject<UBR_BotBrainComponent>(Pawn, TEXT("AutoPlayBrain"));
			Brain->Skill = Args.Num() > 1 ? FCString::Atof(*Args[1]) : 0.75f;
			if (ABR_Character* Character = Cast<ABR_Character>(Pawn))
			{
				if (Character->ArsenalComponent)
				{
					Character->ArsenalComponent->DebugSetIronSights(false);
				}
			}
			Brain->RegisterComponent();
		}
		else if (!bOn && Brain)
		{
			Brain->DestroyComponent();
		}
	}

	static void BotInfo(const TArray<FString>& Args, UWorld* World)
	{
		TMap<EBR_BotMode, int32> Counts;
		for (TActorIterator<ABR_Character> It(World); It; ++It)
		{
			if (const UBR_BotBrainComponent* Brain = It->FindComponentByClass<UBR_BotBrainComponent>())
			{
				Counts.FindOrAdd(Brain->GetMode())++;
			}
		}
		const UEnum* Enum = StaticEnum<EBR_BotMode>();
		for (const TPair<EBR_BotMode, int32>& Pair : Counts)
		{
			UE_LOG(LogTemp, Display, TEXT("BotInfo %s = %d"), *Enum->GetNameStringByValue((int64)Pair.Key), Pair.Value);
		}
	}

	static FAutoConsoleCommandWithWorldAndArgs AutoPlayCmd(TEXT("BR.AutoPlay"), TEXT("BR.AutoPlay 1|0 [skill]: the local player's pawn plays by itself (bot brain)."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&AutoPlay));
	static FAutoConsoleCommandWithWorldAndArgs BotInfoCmd(TEXT("BR.BotInfo"), TEXT("Logs how many bots are in each mode."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&BotInfo));
}
namespace BRBot
{
	static void SpawnBots(const TArray<FString>& Args, UWorld* World)
	{
		APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
		APawn* Me = PC ? PC->GetPawn() : nullptr;
		if (!Me || !Me->HasAuthority())
		{
			return;
		}
		const int32 Count = Args.Num() > 0 ? FMath::Max(1, FCString::Atoi(*Args[0])) : 1;
		const float Dist = Args.Num() > 2 ? FCString::Atof(*Args[2]) : 2500.f;
		for (int32 I = 0; I < Count; ++I)
		{
			const float Yaw = Me->GetControlRotation().Yaw + FMath::FRandRange(-50.f, 50.f);
			FVector Loc = Me->GetActorLocation() + FRotator(0.f, Yaw, 0.f).Vector() * Dist * FMath::FRandRange(0.8f, 1.2f);
			FHitResult Hit;
			if (World->LineTraceSingleByChannel(Hit, Loc + FVector(0.f, 0.f, 3000.f), Loc - FVector(0.f, 0.f, 6000.f), ECC_Visibility))
			{
				Loc = Hit.ImpactPoint + FVector(0.f, 0.f, 100.f);
			}
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
			ABR_BotController* Bot = World->SpawnActor<ABR_BotController>(ABR_BotController::StaticClass(), Loc, FRotator::ZeroRotator, Params);
			ABR_Character* Pawn = World->SpawnActor<ABR_Character>(Me->GetClass(), Loc, FRotator(0.f, Yaw + 180.f, 0.f), Params);
			if (!Bot || !Pawn)
			{
				continue;
			}
			Bot->Skill = FMath::FRandRange(0.35f, 0.7f);
			Bot->Possess(Pawn);
			Bot->SetControlRotation(Pawn->GetActorRotation());
			if (Bot->PlayerState)
			{
				Bot->PlayerState->SetPlayerName(FString::Printf(TEXT("Bot%d"), FMath::RandRange(10, 99)));
			}
			const int32 Gun = BRGuns::IndexOf(Args.Num() > 1 ? FName(*Args[1]) : FName(TEXT("M416")));
			if (Pawn->ArsenalComponent && Gun != INDEX_NONE)
			{
				Pawn->ArsenalComponent->GiveGun(Gun);
			}
		}
	}

	static FAutoConsoleCommandWithWorldAndArgs SpawnBotCmd(TEXT("BR.SpawnBot"), TEXT("BR.SpawnBot [count] [gun] [dist]: armed bots in front of the player."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&SpawnBots));
}