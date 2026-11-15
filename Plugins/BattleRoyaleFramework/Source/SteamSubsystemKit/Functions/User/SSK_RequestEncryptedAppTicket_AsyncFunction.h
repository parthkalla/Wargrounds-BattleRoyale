// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "SSK_SharedFile.h"
#include "Kismet/BlueprintAsyncActionBase.h"
#include "SSK_RequestEncryptedAppTicket_AsyncFunction.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRequestEncryptedAppTicket, TEnumAsByte<ESSK_Result>, Result);
UCLASS()
class STEAMSUBSYSTEMKIT_API USSK_RequestEncryptedAppTicket_AsyncFunction : public UBlueprintAsyncActionBase
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintCallable, DisplayName="Request Encrypted App Ticket",meta = (BlueprintInternalUseOnly = "true"), Category="Steam Subsystem Kit || SDK Functions || User")
	static USSK_RequestEncryptedAppTicket_AsyncFunction* RequestEncryptedAppTicket(const TArray<uint8>& EncryptedAppTicket);
	
	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit | User")
	FOnRequestEncryptedAppTicket OnSuccess;

	UPROPERTY(BlueprintAssignable, Category = "Steam Subsystem Kit | User")
	FOnRequestEncryptedAppTicket OnFailure;
private:
	TArray<uint8> m_EncryptedAppTicket;
	virtual void Activate() override;
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
	void OnRequestEncryptedAppTicket(EncryptedAppTicketResponse_t* EncryptedAppTicketResponse, bool bIOFailure);
	SteamAPICall_t m_SteamAPICall;
	CCallResult<USSK_RequestEncryptedAppTicket_AsyncFunction, EncryptedAppTicketResponse_t> m_Callback;
#endif
};
