// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "SSK_FriendsLibrary.h"
#include "SSK_SharedFile.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "SSK_SetPersonaName_AsyncFunction.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FSetPersonaNameDelegate);
UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_SetPersonaName_AsyncFunction : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()
public:

	UFUNCTION(BlueprintCallable, DisplayName="Set Steam Persona Name",meta = (BlueprintInternalUseOnly = "true",Keywords="SetPersonaName"), Category= "Steam Subsystem Kit || SDK Functions || Friends")
	static USSK_SetPersonaName_AsyncFunction* SetPersonaName(const FString& PersonaName);
	
	UPROPERTY(BlueprintAssignable)
	FSetPersonaNameDelegate OnSuccess;

	UPROPERTY(BlueprintAssignable)
	FSetPersonaNameDelegate OnFailure;
private:
	FString m_PersonaName;
	virtual void Activate() override;
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)
	SteamAPICall_t m_CallbackHandle;
	void OnSetPersonaName(PersonaStateChange_t* PersonaStateChange, bool bIOFailure);
	CCallResult<USSK_SetPersonaName_AsyncFunction, PersonaStateChange_t> m_Callback;
	#endif
};
