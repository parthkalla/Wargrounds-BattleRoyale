#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "BR_Lobby.generated.h"

class ACameraActor;
class SWidget;
class UAnimSequenceBase;
class USkeletalMeshComponent;
class UStaticMeshComponent;

/** Front-end lobby (L_BR_Lobby): no pawn, a staged 3D scene and the Slate menu that picks the mode and starts the match. */
UCLASS()
class BATTLEROYALEFRAMEWORK_API ABR_LobbyGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ABR_LobbyGameMode();
	virtual void StartPlay() override;
	virtual void HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer) override;
};

/** Lobby player controller: carries the party chat between the lobby host and the friends that joined. */
UCLASS()
class BATTLEROYALEFRAMEWORK_API ABR_LobbyPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	UFUNCTION(Server, Reliable)
	void Server_SendChat(const FString& Message);

	UFUNCTION(Client, Reliable)
	void Client_ReceiveChat(const FString& From, const FString& Message);

	/** Every chat line this player has received, oldest first. */
	TArray<FString> ChatLog;
};

USTRUCT()
struct FBR_LobbySlot
{
	GENERATED_BODY()

	UPROPERTY(Transient)
	TObjectPtr<USkeletalMeshComponent> Body;

	UPROPERTY(Transient)
	TObjectPtr<USkeletalMeshComponent> Skin;

	UPROPERTY(Transient)
	TObjectPtr<USkeletalMeshComponent> Extra;

	int32 SkinIndex = -1;
	float Show = 0.f;
};

/** Hangar, transport plane, lights and the squad line-up behind the lobby menu. Everything is spawned at runtime. */
UCLASS()
class BATTLEROYALEFRAMEWORK_API ABR_LobbyScene : public AActor
{
	GENERATED_BODY()

public:
	ABR_LobbyScene();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	static constexpr int32 MaxSlots = 5;

	void SetSquadSize(int32 Count);
	/** Bit per slot: which line-up characters stand in the scene (empty slots stay free for invites). */
	void SetFilledMask(uint32 Mask);
	void SetPlayerSkin(int32 Index);
	/** 0 squad line-up, 1 close-up on the player (character tab). */
	void SetView(int32 View);

	int32 GetSquadSize() const { return SquadSize; }
	/** World position above a slot's head, for nameplates; false when the slot is hidden. */
	bool GetSlotHead(int32 Slot, FVector& Out) const;

	UPROPERTY(Transient)
	TObjectPtr<ACameraActor> Camera;

private:
	void BuildEnvironment();
	void BuildSlot(int32 Slot);
	void ApplySkin(int32 Slot, int32 SkinIndex);
	FVector SlotLocation(int32 Slot) const;

	UPROPERTY(Transient)
	TArray<FBR_LobbySlot> Slots;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequenceBase> IdleAnim;

	UPROPERTY(Transient)
	TObjectPtr<USkeletalMeshComponent> Plane;

	bool IsSlotShown(int32 Slot) const { return Slot < SquadSize && ((FilledMask >> Slot) & 1u) != 0; }

	int32 SquadSize = 4;
	uint32 FilledMask = ~0u;
	int32 View = 0;
	float Clock = 0.f;
	FVector CamLoc = FVector::ZeroVector;
	FVector CamTarget = FVector::ZeroVector;
	float CamFov = 55.f;
	bool bCamInit = false;
};

/** Hosts the Slate lobby menu and draws the squad nameplates. */
UCLASS()
class BATTLEROYALEFRAMEWORK_API ABR_LobbyHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void DrawHUD() override;

	ABR_LobbyScene* GetScene() const;
	void SetTab(int32 Index);
	void OpenModeSelect(bool bOpen);
	void OpenFriends(bool bOpen);
	void OpenChat(bool bOpen);

private:
	TSharedPtr<SWidget> Menu;
	mutable TWeakObjectPtr<ABR_LobbyScene> Scene;
};
