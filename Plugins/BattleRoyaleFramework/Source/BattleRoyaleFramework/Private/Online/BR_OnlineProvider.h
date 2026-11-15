#pragma once

#include "CoreMinimal.h"

class IOnlineSubsystem;

/** Internal provider resolver used by all Battle Royale online systems. */
class FBROnlineProvider
{
public:
	static IOnlineSubsystem* GetActive();
	static IOnlineSubsystem* Get(FName ProviderName);
	static FName GetActiveName();
};
