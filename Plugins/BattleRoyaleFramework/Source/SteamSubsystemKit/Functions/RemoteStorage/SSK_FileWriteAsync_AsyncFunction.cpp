// Copyright (c) 2025 Asrock Studios. All Rights Reserved.


#include "SSK_FileWriteAsync_AsyncFunction.h"

#include "Async/Async.h"

USSK_FileWriteAsync_AsyncFunction* USSK_FileWriteAsync_AsyncFunction::FileWriteAsync(const FString& FileName,
                                                                                     const TArray<uint8>& FileData)
{
	USSK_FileWriteAsync_AsyncFunction* Node = NewObject<USSK_FileWriteAsync_AsyncFunction>();
	Node->Var_FileName = FileName;
	Node->Var_FileData = FileData;
	return Node;
}

#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
void USSK_FileWriteAsync_AsyncFunction::OnFileWriteAsyncComplete(RemoteStorageFileWriteAsyncComplete_t* RemoteStorageFileWriteAsyncComplete, bool bIOFailure)
{
	auto Param = *RemoteStorageFileWriteAsyncComplete;
	AsyncTask(ENamedThreads::GameThread, [this, Param, bIOFailure]()
	{
		if (bIOFailure)
		{
			OnFailure.Broadcast(ESSK_Result::ResultFail);
		}
		else
		{
			OnSuccess.Broadcast(static_cast<ESSK_Result>(Param.m_eResult));
		}
	});
	SetReadyToDestroy();
	MarkAsGarbage();
}
#endif

void USSK_FileWriteAsync_AsyncFunction::Activate()
{
	Super::Activate();
#if (WITH_ENGINE_STEAM && ONLINESUBSYSTEMSTEAM_PACKAGE) || (WITH_STEAMKIT && !WITH_ENGINE_STEAM)	
	if(!SteamRemoteStorage() || Var_FileName.IsEmpty() || Var_FileData.Num() == 0)
	{
		UE_LOG(LogTemp, Error, TEXT("File Write Async Invalid Parameters"));
		OnFailure.Broadcast(ESSK_Result::ResultFail);
		SetReadyToDestroy();
		MarkAsGarbage();
		return;
	}
	UE_LOG(LogTemp, Log, TEXT("File Write Async Start with %s"), *Var_FileName);
	UE_LOG(LogTemp, Log, TEXT("File Write Async Start with %d"), Var_FileData.Num());
	CallbackHandle = SteamRemoteStorage()->FileWriteAsync(TCHAR_TO_UTF8(*Var_FileName), Var_FileData.GetData(), Var_FileData.Num());
	if(CallbackHandle == k_uAPICallInvalid)
	{
		UE_LOG(LogTemp, Error, TEXT("File Write Async Invalid Call Handle"));
		OnFailure.Broadcast(ESSK_Result::ResultFail);
		SetReadyToDestroy();
		MarkAsGarbage();
		return;
	}
	OnFileWriteAsyncCallResult.Set(CallbackHandle, this, &USSK_FileWriteAsync_AsyncFunction::OnFileWriteAsyncComplete);
#else
	OnFailure.Broadcast(ESSK_Result::ResultFail);
	SetReadyToDestroy();
	MarkAsGarbage();
#endif
}
