// Copyright (c) 2025 Asrock Studios. All Rights Reserved.


#include "SSK_GetDurationControl_AsyncFunction.h"

#include "Async/Async.h"

USSK_GetDurationControl_AsyncFunction* USSK_GetDurationControl_AsyncFunction::GetDurationControl()
{
	USSK_GetDurationControl_AsyncFunction* BlueprintNode = NewObject<USSK_GetDurationControl_AsyncFunction>();
	return BlueprintNode;
}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
void USSK_GetDurationControl_AsyncFunction::OnDurationControl(DurationControl_t* DurationControl, bool bIOFailure)
{
	auto Param = *DurationControl;
	AsyncTask(ENamedThreads::GameThread, [this, Param, bIOFailure]()
	{
		if(bIOFailure)
		{
			OnFailure.Broadcast(ESSK_Result::ResultFail,ESSK_DurationControlNotification::DurationControlNotification_None,ESSK_DurationControlProgress::DurationControlProgress_Full,0,false,0);
		}
		else
		{
			TEnumAsByte<ESSK_DurationControlNotification> Notification = static_cast<ESSK_DurationControlNotification>(Param.m_notification);
			TEnumAsByte<ESSK_DurationControlProgress> Progress = static_cast<ESSK_DurationControlProgress>(Param.m_progress);
			TEnumAsByte<ESSK_Result> Result = static_cast<ESSK_Result>(Param.m_eResult);
			OnSuccess.Broadcast(Result,Notification,Progress,Param.m_csecsLast5h,Param.m_bApplicable,Param.m_appid);
		}
	});
	SetReadyToDestroy();
	MarkAsGarbage();
}
#endif

void USSK_GetDurationControl_AsyncFunction::Activate()
{
	Super::Activate();
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
	if(!SteamUser())
	{
		OnFailure.Broadcast(ESSK_Result::ResultBusy,ESSK_DurationControlNotification::DurationControlNotification_None,ESSK_DurationControlProgress::DurationControlProgress_Full,0,false,0);
		SetReadyToDestroy();
		MarkAsGarbage();
		return;
	}
	m_SteamAPICall = SteamUser()->GetDurationControl();
	m_Callback.Set(m_SteamAPICall, this, &USSK_GetDurationControl_AsyncFunction::OnDurationControl);
#else
	OnFailure.Broadcast(ESSK_Result::ResultFail,ESSK_DurationControlNotification::DurationControlNotification_None,ESSK_DurationControlProgress::DurationControlProgress_Full,0,false,0);
	SetReadyToDestroy();
	MarkAsGarbage();
#endif
}
