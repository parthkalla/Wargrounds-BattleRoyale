// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "SSK_SharedFile.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "SSK_GameServerSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FAssociateWithClanResultDelegate, TEnumAsByte<ESSK_Result>, Result);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_FiveParams(FComputeNewPlayerCompatibilityResultDelegate, TEnumAsByte<ESSK_Result>, Result, FSSK_SteamId, SteamID, int32, PlayersThatDontLikeCandidate, int32, PlayersThatCandidateDoesntLike, int32, ClanPlayersThatDontLikeCandidate);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FGSClientApproveDelegate, FSSK_SteamId, SteamID, FSSK_SteamId, OwnerSteamID);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FGSClientDenyDelegate, FSSK_SteamId, SteamID, TEnumAsByte<ESSK_DenyReason>, Reason, const FString&, OptionalText);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(FGSClientGroupStatusDelegate, FSSK_SteamId, SteamID, FSSK_SteamId, GroupID, bool, Member, bool, Officer);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FGSClientKickDelegate, FSSK_SteamId, SteamID, TEnumAsByte<ESSK_DenyReason>, Reason);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FGSPolicyResponseDelegate, bool, Secure);

UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_GameServerSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()
public:

	USSK_GameServerSubsystem();
	~USSK_GameServerSubsystem();
	
	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || Game Server")
	FAssociateWithClanResultDelegate OnAssociateWithClanResult;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || Game Server")
	FComputeNewPlayerCompatibilityResultDelegate OnComputeNewPlayerCompatibilityResult;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || Game Server")
	FGSClientApproveDelegate OnGSClientApprove;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || Game Server")
	FGSClientDenyDelegate OnGSClientDeny;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || Game Server")
	FGSClientGroupStatusDelegate OnGSClientGroupStatus;
	
	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || Game Server")
	FGSClientKickDelegate OnGSClientKick;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit || Game Server")
	FGSPolicyResponseDelegate OnGSPolicyResponse;
	
private:
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	//AssociateWithClanResult_t
	STEAM_CALLBACK_MANUAL(USSK_GameServerSubsystem, OnAssociateWithClanResultCallbck, AssociateWithClanResult_t, m_CallbackAssociateWithClanResult);
	//ComputeNewPlayerCompatibilityResult_t
	STEAM_CALLBACK_MANUAL(USSK_GameServerSubsystem, OnComputeNewPlayerCompatibilityResultCallbck, ComputeNewPlayerCompatibilityResult_t, m_CallbackComputeNewPlayerCompatibilityResult);
	//GSClientApprove_t
	STEAM_CALLBACK_MANUAL(USSK_GameServerSubsystem, OnGSClientApproveCallbck, GSClientApprove_t, m_CallbackGSClientApprove);
	//GSClientDeny_t
	STEAM_CALLBACK_MANUAL(USSK_GameServerSubsystem, OnGSClientDenyCallbck, GSClientDeny_t, m_CallbackGSClientDeny);
	//GSClientGroupStatus_t
	STEAM_CALLBACK_MANUAL(USSK_GameServerSubsystem, OnGSClientGroupStatusCallbck, GSClientGroupStatus_t, m_CallbackGSClientGroupStatus);
	//GSClientKick_t
	STEAM_CALLBACK_MANUAL(USSK_GameServerSubsystem, OnGSClientKickCallbck, GSClientKick_t, m_CallbackGSClientKick);
	//GSPolicyResponse_t
	STEAM_CALLBACK_MANUAL(USSK_GameServerSubsystem, OnGSPolicyResponseCallbck, GSPolicyResponse_t, m_CallbackGSPolicyResponse);
#endif
};
