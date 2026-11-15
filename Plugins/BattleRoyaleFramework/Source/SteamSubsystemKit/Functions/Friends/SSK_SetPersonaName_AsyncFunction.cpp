// Copyright (c) 2025 Asrock Studios. All Rights Reserved.


#include "SSK_SetPersonaName_AsyncFunction.h"

#include "Async/Async.h"

USSK_SetPersonaName_AsyncFunction* USSK_SetPersonaName_AsyncFunction::SetPersonaName(const FString& PersonaName)
{
	USSK_SetPersonaName_AsyncFunction* BlueprintNode = NewObject<USSK_SetPersonaName_AsyncFunction>();
	BlueprintNode->m_PersonaName = PersonaName;
	return BlueprintNode;
}

#if WITH_STEAM_LEGACY_FRIENDS
void USSK_SetPersonaName_AsyncFunction::OnSetPersonaName(PersonaStateChange_t* PersonaStateChange, bool bIOFailure)
{
	auto Param = *PersonaStateChange;
	AsyncTask(ENamedThreads::GameThread, [this, Param, bIOFailure]()
	{
		if(bIOFailure)
		{
			OnFailure.Broadcast();
		}
		else
		{
			OnSuccess.Broadcast();
		}
	});
	SetReadyToDestroy();
	MarkAsGarbage();
}
#endif

void USSK_SetPersonaName_AsyncFunction::Activate()
{
	Super::Activate();
#if WITH_STEAM_LEGACY_FRIENDS
	if(SteamFriends() == nullptr)
	{
		OnFailure.Broadcast();
		SetReadyToDestroy();
		MarkAsGarbage();
		return;
	}
	m_CallbackHandle = SteamFriends()->SetPersonaName(TCHAR_TO_UTF8(*m_PersonaName));
	if(m_CallbackHandle == k_uAPICallInvalid)
	{
		OnFailure.Broadcast();
		SetReadyToDestroy();
		MarkAsGarbage();
		return;
	}
	m_Callback.Set(m_CallbackHandle, this, &USSK_SetPersonaName_AsyncFunction::OnSetPersonaName);
#else
	OnFailure.Broadcast();
	SetReadyToDestroy();
	MarkAsGarbage();
#endif
}
