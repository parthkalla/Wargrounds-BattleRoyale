// Copyright (c) 2025 Asrock Studios. All Rights Reserved.


#include "SSK_FileShare_AsyncFunction.h"

#include "Async/Async.h"

USSK_FileShare_AsyncFunction* USSK_FileShare_AsyncFunction::FileShareAsync(const FString& FileName)
{
	USSK_FileShare_AsyncFunction* Node = NewObject<USSK_FileShare_AsyncFunction>();
	Node->Var_FileName = FileName;
	return Node;
}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
void USSK_FileShare_AsyncFunction::OnFileShare(RemoteStorageFileShareResult_t* RemoteStorageFileShareResult,
                                               bool bIOFailure)
{
	auto Param = *RemoteStorageFileShareResult;
	AsyncTask(ENamedThreads::GameThread, [this, Param, bIOFailure]()
	{
        if(bIOFailure)
        {
            OnFailure.Broadcast(static_cast<ESSK_Result>(-1), TEXT(""), FSSK_UGCHandle());
        }
        else
        {
            TEnumAsByte<ESSK_Result> Result = static_cast<ESSK_Result>(Param.m_eResult);
            FString SharedFile = UTF8_TO_TCHAR(Param.m_rgchFilename);
            FSSK_UGCHandle UGCHandle = FSSK_UGCHandle(Param.m_hFile);
            OnSuccess.Broadcast(Result, SharedFile, UGCHandle);
        }
    });
	SetReadyToDestroy();
	MarkAsGarbage();
}
#endif

void USSK_FileShare_AsyncFunction::Activate()
{
	Super::Activate();
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
	if(!SteamRemoteStorage())
	{
		OnFailure.Broadcast(static_cast<ESSK_Result>(-1), TEXT(""), FSSK_UGCHandle());
		SetReadyToDestroy();
		MarkAsGarbage();
		return;
	}
	CallbackHandle = SteamRemoteStorage()->FileShare(TCHAR_TO_UTF8(*Var_FileName));
	if(CallbackHandle == k_uAPICallInvalid)
	{
		OnFailure.Broadcast(static_cast<ESSK_Result>(-1), TEXT(""), FSSK_UGCHandle());
		SetReadyToDestroy();
		MarkAsGarbage();
		return;
	}
	OnFileShareCallResult.Set(CallbackHandle, this, &USSK_FileShare_AsyncFunction::OnFileShare);
#else
	OnFailure.Broadcast(static_cast<ESSK_Result>(-1), TEXT(""), FSSK_UGCHandle());
	SetReadyToDestroy();
	MarkAsGarbage();
#endif
}
