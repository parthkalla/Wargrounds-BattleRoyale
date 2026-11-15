// Copyright (c) 2025 Asrock Studios. All Rights Reserved.


#include "SSK_GameServerSubsystem.h"

#include "Async/Async.h"

USSK_GameServerSubsystem::USSK_GameServerSubsystem()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	m_CallbackAssociateWithClanResult.Register(this, &USSK_GameServerSubsystem::OnAssociateWithClanResultCallbck);
	m_CallbackComputeNewPlayerCompatibilityResult.Register(this, &USSK_GameServerSubsystem::OnComputeNewPlayerCompatibilityResultCallbck);
	m_CallbackGSClientApprove.Register(this, &USSK_GameServerSubsystem::OnGSClientApproveCallbck);
	m_CallbackGSClientDeny.Register(this, &USSK_GameServerSubsystem::OnGSClientDenyCallbck);
	m_CallbackGSClientGroupStatus.Register(this, &USSK_GameServerSubsystem::OnGSClientGroupStatusCallbck);
	m_CallbackGSClientKick.Register(this, &USSK_GameServerSubsystem::OnGSClientKickCallbck);
	m_CallbackGSPolicyResponse.Register(this, &USSK_GameServerSubsystem::OnGSPolicyResponseCallbck);


 	if(IsRunningDedicatedServer())
 	{
 		m_CallbackAssociateWithClanResult.SetGameserverFlag();
 		m_CallbackGSClientApprove.SetGameserverFlag();
 		m_CallbackComputeNewPlayerCompatibilityResult.SetGameserverFlag();
 		m_CallbackGSClientDeny.SetGameserverFlag();
 		m_CallbackGSClientGroupStatus.SetGameserverFlag();
 		m_CallbackGSClientKick.SetGameserverFlag();
 		m_CallbackGSPolicyResponse.SetGameserverFlag();
 	}
#endif
}

USSK_GameServerSubsystem::~USSK_GameServerSubsystem()
{
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	m_CallbackAssociateWithClanResult.Unregister();
	m_CallbackComputeNewPlayerCompatibilityResult.Unregister();
	m_CallbackGSClientApprove.Unregister();
	m_CallbackGSClientDeny.Unregister();
	m_CallbackGSClientGroupStatus.Unregister();
	m_CallbackGSClientKick.Unregister();
	m_CallbackGSPolicyResponse.Unregister();
#endif
}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
void USSK_GameServerSubsystem::OnAssociateWithClanResultCallbck(AssociateWithClanResult_t* pCallback)
{
	auto Param = *pCallback;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnAssociateWithClanResult.Broadcast(static_cast<ESSK_Result>(Param.m_eResult));
	});
}

void USSK_GameServerSubsystem::OnComputeNewPlayerCompatibilityResultCallbck(ComputeNewPlayerCompatibilityResult_t* pCallback)
{
	auto Param = *pCallback;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnComputeNewPlayerCompatibilityResult.Broadcast(static_cast<ESSK_Result>(Param.m_eResult), Param.m_SteamIDCandidate, Param.m_cPlayersThatDontLikeCandidate, Param.m_cPlayersThatCandidateDoesntLike, Param.m_cClanPlayersThatDontLikeCandidate);
	});
}

void USSK_GameServerSubsystem::OnGSClientApproveCallbck(GSClientApprove_t* pCallback)
{
	auto Param = *pCallback;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnGSClientApprove.Broadcast(Param.m_SteamID, Param.m_OwnerSteamID);
	});
}

void USSK_GameServerSubsystem::OnGSClientDenyCallbck(GSClientDeny_t* pCallback)
{
	auto Param = *pCallback;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnGSClientDeny.Broadcast(Param.m_SteamID, static_cast<ESSK_DenyReason>(Param.m_eDenyReason), Param.m_rgchOptionalText);
	});
}

void USSK_GameServerSubsystem::OnGSClientGroupStatusCallbck(GSClientGroupStatus_t* pCallback)
{
	auto Param = *pCallback;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnGSClientGroupStatus.Broadcast(Param.m_SteamIDUser, Param.m_SteamIDGroup, Param.m_bMember, Param.m_bOfficer);
	});
}

void USSK_GameServerSubsystem::OnGSClientKickCallbck(GSClientKick_t* pCallback)
{
	auto Param = *pCallback;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnGSClientKick.Broadcast(Param.m_SteamID, static_cast<ESSK_DenyReason>(Param.m_eDenyReason));
	});
}

void USSK_GameServerSubsystem::OnGSPolicyResponseCallbck(GSPolicyResponse_t* pCallback)
{
	auto Param = *pCallback;
	AsyncTask(ENamedThreads::GameThread, [this, Param]()
	{
		OnGSPolicyResponse.Broadcast(Param.m_bSecure == 1);
	});
}
#endif