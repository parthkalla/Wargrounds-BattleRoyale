// Copyright (c) 2026 Asrock Studios. All Rights Reserved.


#include "EOK_SharedFunctionFile.h"

FString UEOK_SharedFunctionFile::ConvertOculusUserIdAndNonceToEosFormat(FString OculusUserId, FString OculusNonce)
{
	return OculusUserId + TEXT("|") + OculusNonce;
}
DEFINE_LOG_CATEGORY(LogEOK);
