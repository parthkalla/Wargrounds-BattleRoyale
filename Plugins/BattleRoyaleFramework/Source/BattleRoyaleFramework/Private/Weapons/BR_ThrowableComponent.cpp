#include "Weapons/BR_ThrowableComponent.h"
#include "Items/BR_ItemTransforms.h"
#include "Game/BR_Fx.h"
#include "Weapons/BR_ArsenalComponent.h"
#include "Weapons/BR_Grenade.h"
#include "Animations/BR_LocomotionAnimInstance.h"
#include "Components/Player/BR_DamageReceiverComponent.h"
#include "Components/Player/BR_SkydiveComponent.h"
#include "Components/Player/BR_SwimComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "InputCoreTypes.h"
#include "Items/BR_BackpackComponent.h"
#include "Items/BR_ItemTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "Sound/SoundBase.h"
#include "Audio/BR_Audio.h"

static TAutoConsoleVariable<float> CVarBRNadeHandX(TEXT("BR.NadeHandX"), 0.f, TEXT("Held throwable offset from palm_r_Socket (X)."));
static TAutoConsoleVariable<float> CVarBRNadeHandY(TEXT("BR.NadeHandY"), 0.f, TEXT("Held throwable offset from palm_r_Socket (Y)."));
static TAutoConsoleVariable<float> CVarBRNadeHandZ(TEXT("BR.NadeHandZ"), 0.f, TEXT("Held throwable offset from palm_r_Socket (Z)."));

namespace BRThrow
{
	constexpr float SwingTime = 0.5f;
	/** Fraction of the swing at which the throwable leaves the hand. */
	constexpr float ReleaseFrac = 0.3f;
	constexpr float OverSpeed = 1450.f;
	constexpr float UnderSpeed = 650.f;
	const TCHAR* PinSound = TEXT("/Game/DEFINITIVE_FPS_KIT/Map/Main_Menu/Main_Menu_UI/HUD/Sounds/Weapon_Add_Attach/add_Attach_Weapon_Impact_02.add_Attach_Weapon_Impact_02");
}

UBR_ThrowableComponent::UBR_ThrowableComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);
}

void UBR_ThrowableComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (HeldMesh)
	{
		HeldMesh->DestroyComponent();
		HeldMesh = nullptr;
	}
	Super::EndPlay(EndPlayReason);
}

void UBR_ThrowableComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UBR_ThrowableComponent, ReadyItem);
	DOREPLIFETIME_CONDITION(UBR_ThrowableComponent, bCocked, COND_SkipOwner);
	DOREPLIFETIME_CONDITION(UBR_ThrowableComponent, bUnder, COND_SkipOwner);
}

UBR_ArsenalComponent* UBR_ThrowableComponent::GetArsenal() const
{
	return GetOwner() ? GetOwner()->FindComponentByClass<UBR_ArsenalComponent>() : nullptr;
}

UBR_BackpackComponent* UBR_ThrowableComponent::GetBag() const
{
	return GetOwner() ? GetOwner()->FindComponentByClass<UBR_BackpackComponent>() : nullptr;
}

bool UBR_ThrowableComponent::IsCocked() const
{
	return IsLocallyControlled() ? bLocalHold : bCocked;
}

float UBR_ThrowableComponent::GetCookTime() const
{
	const UWorld* World = GetWorld();
	return bLocalHold && World ? static_cast<float>(World->GetTimeSeconds() - PinTime) : 0.f;
}

bool UBR_ThrowableComponent::CanThrow() const
{
	const APawn* Pawn = GetOwningPawn();
	if (!Pawn || Pawn->GetAttachParentActor())
	{
		return false;
	}
	if (const UBR_SkydiveComponent* Sky = Pawn->FindComponentByClass<UBR_SkydiveComponent>())
	{
		if (Sky->bIsSkydiving)
		{
			return false;
		}
	}
	if (const UBR_SwimComponent* Swim = Pawn->FindComponentByClass<UBR_SwimComponent>())
	{
		if (Swim->IsSwimming())
		{
			return false;
		}
	}
	if (const UBR_DamageReceiverComponent* Receiver = Pawn->FindComponentByClass<UBR_DamageReceiverComponent>())
	{
		if (Receiver->GetHealth() <= 0.f)
		{
			return false;
		}
	}
	return true;
}

int32 UBR_ThrowableComponent::NextThrowable(int32 After) const
{
	const UBR_BackpackComponent* Bag = GetBag();
	if (!Bag)
	{
		return INDEX_NONE;
	}
	static const TCHAR* Order[] = { TEXT("FragGrenade"), TEXT("Molotov"), TEXT("SmokeGrenade") };
	int32 Start = 0;
	for (int32 i = 0; i < 3; ++i)
	{
		if (BRItems::IndexOf(Order[i]) == After)
		{
			Start = i + 1;
		}
	}
	for (int32 k = 0; k < 3; ++k)
	{
		const int32 Item = BRItems::IndexOf(Order[(Start + k) % 3]);
		if (Item != INDEX_NONE && Bag->CountItem(Item) > 0)
		{
			return Item;
		}
	}
	return INDEX_NONE;
}

void UBR_ThrowableComponent::RequestReady(int32 Item)
{
	if (Item != INDEX_NONE && ReadyItem == INDEX_NONE)
	{
		if (UBR_ArsenalComponent* Arsenal = GetArsenal())
		{
			PrevSlot = Arsenal->GetActiveSlot();
			if (Arsenal->IsArmed())
			{
				Arsenal->RequestEquip(INDEX_NONE);
			}
		}
	}
	if (Item == INDEX_NONE)
	{
		bLocalHold = false;
		bPendingRelease = false;
	}
	ReadyItem = Item;
	OnRep_Ready();
	if (!IsServer())
	{
		ServerReady(Item);
	}
	else
	{
		bCocked = false;
	}
}

void UBR_ThrowableComponent::ServerReady_Implementation(int32 Item)
{
	const UBR_BackpackComponent* Bag = GetBag();
	if (Item != INDEX_NONE && (!Bag || Bag->CountItem(Item) <= 0 || BRNades::TypeOf(Item) == EBR_NadeType::None))
	{
		Item = INDEX_NONE;
	}
	ReadyItem = Item;
	bCocked = false;
	OnRep_Ready();
}

void UBR_ThrowableComponent::ServerCock_Implementation(bool bNewCocked, bool bNewUnder)
{
	bCocked = bNewCocked;
	bUnder = bNewUnder;
	if (bNewCocked && !IsLocallyControlled())
	{
		BRAudio::PlayAt(this, LoadObject<USoundBase>(nullptr, BRThrow::PinSound), GetOwner()->GetActorLocation(), BRAudio::ECat::Foley, 0.5f, 0.03f);
	}
}

void UBR_ThrowableComponent::OnRep_Ready()
{
	UpdateHeldMesh();
}

void UBR_ThrowableComponent::ComputeThrow(bool bThrowUnder, FVector& OutStart, FVector& OutVelocity) const
{
	const APawn* Pawn = GetOwningPawn();
	if (!Pawn)
	{
		return;
	}
	const FRotator Aim = Pawn->GetBaseAimRotation();
	const FRotator Yaw(0.f, Aim.Yaw, 0.f);
	const FVector Fwd = Yaw.Vector();
	const FVector Right = FRotationMatrix(Yaw).GetScaledAxis(EAxis::Y);
	const FVector Eye = Pawn->GetActorLocation() + FVector(0.f, 0.f, 60.f);
	OutStart = bThrowUnder ? Pawn->GetActorLocation() + Fwd * 45.f + Right * 12.f : Eye + Fwd * 35.f + Right * 15.f;
	FHitResult Block;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BRThrowStart), false, Pawn);
	if (GetWorld()->SweepSingleByChannel(Block, Eye, OutStart, FQuat::Identity, ECC_WorldStatic, FCollisionShape::MakeSphere(6.f), Params))
	{
		OutStart = Block.Location;
	}
	const float Pitch = FMath::Clamp(FRotator::NormalizeAxis(Aim.Pitch) + (bThrowUnder ? 12.f : 10.f), -70.f, 80.f);
	OutVelocity = FRotator(Pitch, Aim.Yaw, 0.f).Vector() * (bThrowUnder ? BRThrow::UnderSpeed : BRThrow::OverSpeed) + Pawn->GetVelocity() * 0.5f;
}

bool UBR_ThrowableComponent::PredictPath(TArray<FVector>& OutPoints) const
{
	OutPoints.Reset();
	const APawn* Pawn = GetOwningPawn();
	UWorld* World = GetWorld();
	if (!Pawn || !World || !IsReady())
	{
		return false;
	}
	FVector Pos, Vel;
	ComputeThrow(IsUnderhand(), Pos, Vel);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BRThrowArc), false, Pawn);
	const float Step = 1.f / 30.f;
	for (int32 i = 0; i < 120; ++i)
	{
		OutPoints.Add(Pos);
		const FVector Next = Pos + Vel * Step + FVector(0.f, 0.f, 0.5f * BRNades::Gravity * Step * Step);
		FHitResult Hit;
		if (World->SweepSingleByChannel(Hit, Pos, Next, FQuat::Identity, ECC_WorldStatic, FCollisionShape::MakeSphere(5.f), Params))
		{
			OutPoints.Add(Hit.Location);
			return true;
		}
		Vel.Z += BRNades::Gravity * Step;
		Pos = Next;
	}
	return true;
}

void UBR_ThrowableComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (IsLocallyControlled())
	{
		TickLocalInput();
	}
	UpdateHeldMesh();
	UpdateAnim(DeltaTime);

	UBR_ArsenalComponent* Arsenal = GetArsenal();
	const UWorld* World = GetWorld();
	const bool bFace = IsReady() || (World && World->GetTimeSeconds() - SwingStart < BRThrow::SwingTime);
	if (Arsenal && bFace != bFaceApplied)
	{
		Arsenal->SetForceFaceCamera(bFace);
		bFaceApplied = bFace;
	}
}

void UBR_ThrowableComponent::TickLocalInput()
{
	const APawn* Pawn = GetOwningPawn();
	// Bots have no player controller: they draw with RequestReady and hold / release through DebugHold.
	APlayerController* PC = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	UWorld* World = GetWorld();
	if (!Pawn || !Pawn->GetController() || !World)
	{
		return;
	}
	auto JustPressed = [PC](const FKey& Key) { return PC && PC->WasInputKeyJustPressed(Key); };
	auto Down = [PC](const FKey& Key) { return PC && PC->IsInputKeyDown(Key); };
	const double Now = World->GetTimeSeconds();
	UBR_BackpackComponent* Bag = GetBag();

	if (bPendingRelease && Now >= ReleaseAt)
	{
		DoRelease();
	}

	if (!CanThrow())
	{
		if (IsReady())
		{
			RequestReady(INDEX_NONE);
		}
		return;
	}

	if (JustPressed(EKeys::Four))
	{
		const int32 Next = NextThrowable(ReadyItem);
		if (Next == INDEX_NONE || (IsReady() && Next == ReadyItem))
		{
			if (IsReady())
			{
				RequestReady(INDEX_NONE);
				if (UBR_ArsenalComponent* Arsenal = GetArsenal())
				{
					Arsenal->RequestEquip(PrevSlot);
				}
			}
		}
		else if (!bLocalHold)
		{
			RequestReady(Next);
		}
	}
	if (IsReady() && (JustPressed(EKeys::One) || JustPressed(EKeys::Two) || JustPressed(EKeys::Three) || JustPressed(EKeys::X)))
	{
		RequestReady(INDEX_NONE);
		return;
	}
	if (IsReady() && Bag && Bag->CountItem(ReadyItem) <= 0 && !bPendingRelease)
	{
		RequestReady(INDEX_NONE);
		return;
	}
	if (!IsReady())
	{
		if (bRestoreGun && !bPendingRelease && Now - SwingStart > BRThrow::SwingTime)
		{
			bRestoreGun = false;
			if (UBR_ArsenalComponent* Arsenal = GetArsenal())
			{
				Arsenal->RequestEquip(PrevSlot);
			}
		}
		return;
	}

	const bool bInventory = Bag && Bag->IsInventoryOpen();
	const bool bHeld = DebugHold >= 0 ? DebugHold > 0 : (Down(EKeys::LeftMouseButton) && !bInventory);
	const bool bUnderWanted = DebugUnder >= 0 ? DebugUnder > 0 : Down(EKeys::RightMouseButton);

	if (!bLocalHold && !bPendingRelease && bHeld && Now >= NextThrowTime)
	{
		bLocalHold = true;
		bLocalUnder = bUnderWanted;
		PinTime = Now;
		BRFx::OwnerSound(this, LoadObject<USoundBase>(nullptr, BRThrow::PinSound), 0.6f);
		if (IsServer())
		{
			ServerCock_Implementation(true, bUnderWanted);
		}
		else
		{
			ServerCock(true, bUnderWanted);
		}
	}
	else if (bLocalHold)
	{
		if (bUnderWanted != bLocalUnder)
		{
			bLocalUnder = bUnderWanted;
			if (!IsServer())
			{
				ServerCock(true, bUnderWanted);
			}
			else
			{
				bUnder = bUnderWanted;
			}
		}
		const bool bCookedOff = BRNades::TypeOf(ReadyItem) == EBR_NadeType::Frag && Now - PinTime >= BRNades::FragFuse;
		if (!bHeld || bCookedOff)
		{
			bLocalHold = false;
			StartSwing(bLocalUnder);
			bPendingRelease = true;
			ReleaseAt = bCookedOff ? Now : Now + BRThrow::SwingTime * BRThrow::ReleaseFrac;
		}
	}
}

void UBR_ThrowableComponent::StartSwing(bool bThrowUnder)
{
	if (const UWorld* World = GetWorld())
	{
		SwingStart = World->GetTimeSeconds();
	}
	bSwingUnder = bThrowUnder;
}

void UBR_ThrowableComponent::DoRelease()
{
	bPendingRelease = false;
	const UWorld* World = GetWorld();
	if (!World || !IsReady())
	{
		return;
	}
	const float Cook = static_cast<float>(World->GetTimeSeconds() - PinTime);
	FVector Start, Vel;
	ComputeThrow(bSwingUnder, Start, Vel);
	if (BRNades::TypeOf(ReadyItem) == EBR_NadeType::Frag && Cook >= BRNades::FragFuse)
	{
		Vel = FVector::ZeroVector;
	}
	NextThrowTime = World->GetTimeSeconds() + 0.8;
	const UBR_BackpackComponent* Bag = GetBag();
	if (Bag && Bag->CountItem(ReadyItem) <= 1)
	{
		bRestoreGun = true;
	}
	if (IsServer())
	{
		ServerThrow_Implementation(Start, Vel, Cook, bSwingUnder);
	}
	else
	{
		ServerThrow(Start, Vel, Cook, bSwingUnder);
	}
}

void UBR_ThrowableComponent::ServerThrow_Implementation(FVector_NetQuantize Start, FVector_NetQuantize Velocity, float CookTime, bool bThrowUnder)
{
	APawn* Pawn = GetOwningPawn();
	UBR_BackpackComponent* Bag = GetBag();
	UWorld* World = GetWorld();
	const int32 Item = ReadyItem;
	if (!Pawn || !Bag || !World || Item == INDEX_NONE || Bag->RemoveItem(Item, 1) <= 0)
	{
		return;
	}
	// Keep the start near the thrower.
	FVector From = Start;
	if (FVector::Dist(From, Pawn->GetActorLocation()) > 250.f)
	{
		From = Pawn->GetActorLocation() + FVector(0.f, 0.f, 50.f);
	}
	FActorSpawnParameters Params;
	Params.Owner = Pawn;
	Params.Instigator = Pawn;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Params.bDeferConstruction = true;
	if (ABR_Grenade* Nade = World->SpawnActor<ABR_Grenade>(ABR_Grenade::StaticClass(), FTransform(Pawn->GetActorRotation(), From), Params))
	{
		Nade->Init(Item, FVector(Velocity).GetClampedToMaxSize(2500.f), FMath::Clamp(CookTime, 0.f, BRNades::FragFuse));
		UGameplayStatics::FinishSpawningActor(Nade, FTransform(Pawn->GetActorRotation(), From));
	}
	bCocked = false;
	bUnder = bThrowUnder;
	MulticastThrow(bThrowUnder);
	if (Bag->CountItem(Item) <= 0)
	{
		ReadyItem = INDEX_NONE;
		OnRep_Ready();
	}
}

void UBR_ThrowableComponent::MulticastThrow_Implementation(bool bThrowUnder)
{
	if (!IsLocallyControlled())
	{
		StartSwing(bThrowUnder);
	}
}

void UBR_ThrowableComponent::UpdateHeldMesh()
{
	ACharacter* C = Cast<ACharacter>(GetOwner());
	const UWorld* World = GetWorld();
	if (!C || !C->GetMesh() || !World)
	{
		return;
	}
	const double SinceSwing = World->GetTimeSeconds() - SwingStart;
	const bool bThrownAway = SinceSwing >= BRThrow::SwingTime * BRThrow::ReleaseFrac && SinceSwing < 0.8;
	const int32 Want = bThrownAway ? INDEX_NONE : ReadyItem;
	if (!HeldMesh)
	{
		if (Want == INDEX_NONE)
		{
			return;
		}
		HeldMesh = NewObject<UStaticMeshComponent>(C, TEXT("HeldThrowable"));
		HeldMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		HeldMesh->SetGenerateOverlapEvents(false);
		HeldMesh->RegisterComponent();
		HeldMesh->AttachToComponent(C->GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale, TEXT("palm_r_Socket"));
	}
	if (Want != HeldItem)
	{
		HeldItem = Want;
		const FBR_ItemSpec* Spec = BRItems::Get(Want);
		UStaticMesh* SM = Spec ? Cast<UStaticMesh>(Spec->Mesh.TryLoad()) : nullptr;
		HeldMesh->SetStaticMesh(SM);
		HeldMesh->SetVisibility(SM != nullptr);
		if (SM)
		{
			HeldMesh->SetRelativeScale3D(FVector(Spec->MeshScale));
		}
	}
	if (HeldItem != INDEX_NONE && HeldMesh->GetStaticMesh())
	{
		const FBR_ItemSpec* Spec = BRItems::Get(HeldItem);
		const float S = Spec ? Spec->MeshScale : 1.f;
		const FVector Centre = HeldMesh->GetStaticMesh()->GetBounds().Origin * S;
		const FVector Hand(CVarBRNadeHandX.GetValueOnGameThread(), CVarBRNadeHandY.GetValueOnGameThread(), CVarBRNadeHandZ.GetValueOnGameThread());
		const FTransform Placed(FQuat::Identity, Hand - Centre, FVector(S));
		HeldMesh->SetRelativeTransform(UBR_ItemTransforms::ThrowableFor(Spec ? Spec->Id : NAME_None) * Placed);
	}
}

void UBR_ThrowableComponent::UpdateAnim(float DeltaTime)
{
	ACharacter* C = Cast<ACharacter>(GetOwner());
	UBR_LocomotionAnimInstance* Anim = C && C->GetMesh() ? Cast<UBR_LocomotionAnimInstance>(C->GetMesh()->GetAnimInstance()) : nullptr;
	const UWorld* World = GetWorld();
	if (!Anim || !World)
	{
		return;
	}
	const float Swing = static_cast<float>(World->GetTimeSeconds() - SwingStart) / BRThrow::SwingTime;
	const bool bSwinging = Swing >= 0.f && Swing < 1.f;
	Alpha = FMath::FInterpTo(Alpha, IsReady() || bSwinging ? 1.f : 0.f, DeltaTime, 9.f);
	Cock = FMath::FInterpTo(Cock, IsCocked() ? 1.f : 0.f, DeltaTime, 10.f);
	UnderBlend = FMath::FInterpTo(UnderBlend, (bSwinging ? bSwingUnder : IsUnderhand()) ? 1.f : 0.f, DeltaTime, 10.f);
	if (bSwinging)
	{
		Cock = 0.f;
	}
	Anim->ThrowAlpha = Alpha;
	Anim->ThrowCock = Cock;
	Anim->ThrowUnder = UnderBlend;
	Anim->ThrowSwing = bSwinging ? Swing : -1.f;
}

namespace BRThrowDebug
{
	UBR_ThrowableComponent* Local(UWorld* World)
	{
		APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
		APawn* Pawn = PC ? PC->GetPawn() : nullptr;
		return Pawn ? Pawn->FindComponentByClass<UBR_ThrowableComponent>() : nullptr;
	}

	/** BR.Nade <FragGrenade|Molotov|SmokeGrenade|off> : gives one if missing and draws it. */
	void Ready(const TArray<FString>& Args, UWorld* World)
	{
		UBR_ThrowableComponent* T = Local(World);
		if (!T || Args.Num() == 0)
		{
			return;
		}
		const int32 Item = BRItems::IndexOf(FName(*Args[0]));
		if (Item == INDEX_NONE)
		{
			T->RequestReady(INDEX_NONE);
			return;
		}
		if (UBR_BackpackComponent* Bag = T->GetOwner()->FindComponentByClass<UBR_BackpackComponent>())
		{
			if (Bag->CountItem(Item) <= 0)
			{
				Bag->AddItem(Item, 2);
			}
		}
		T->RequestReady(Item);
	}

	void Hold(const TArray<FString>& Args, UWorld* World)
	{
		if (UBR_ThrowableComponent* T = Local(World))
		{
			T->DebugSetHold(Args.Num() > 0 ? (Args[0] == TEXT("x") ? -1 : FCString::Atoi(*Args[0])) : -1);
		}
	}

	void Under(const TArray<FString>& Args, UWorld* World)
	{
		if (UBR_ThrowableComponent* T = Local(World))
		{
			T->DebugSetUnder(Args.Num() > 0 ? (Args[0] == TEXT("x") ? -1 : FCString::Atoi(*Args[0])) : -1);
		}
	}

	static FAutoConsoleCommandWithWorldAndArgs ReadyCmd(TEXT("BR.Nade"), TEXT("BR.Nade <FragGrenade|Molotov|SmokeGrenade|off>"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Ready));
	static FAutoConsoleCommandWithWorldAndArgs HoldCmd(TEXT("BR.NadeHold"), TEXT("BR.NadeHold 1|0|x"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Hold));
	static FAutoConsoleCommandWithWorldAndArgs UnderCmd(TEXT("BR.NadeUnder"), TEXT("BR.NadeUnder 1|0|x"), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Under));
}
