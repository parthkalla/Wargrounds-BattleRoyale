#pragma once

#include "Kismet/BlueprintFunctionLibrary.h"
#include "BR_OnlineBlueprintLibrary.generated.h"

UENUM(BlueprintType)
enum class EBR_OnlineProvider : uint8
{
	None,
	EOS,
	Steam,
	Other
};

/** Blueprint-safe diagnostics and provider discovery for the Battle Royale online layer. */
UCLASS()
class BATTLEROYALEFRAMEWORK_API UBR_OnlineBlueprintLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Battle Royale|Online")
	static EBR_OnlineProvider GetActiveProvider();

	UFUNCTION(BlueprintPure, Category = "Battle Royale|Online")
	static FString GetActiveSubsystemName();

	UFUNCTION(BlueprintPure, Category = "Battle Royale|Online")
	static bool IsOnlineSubsystemAvailable(FName SubsystemName);

	UFUNCTION(BlueprintPure, Category = "Battle Royale|Online")
	static bool IsEOSAvailable();

	UFUNCTION(BlueprintPure, Category = "Battle Royale|Online")
	static bool IsSteamAvailable();

	UFUNCTION(BlueprintPure, Category = "Battle Royale|Online")
	static bool IsLocalUserLoggedIn(int32 LocalUserNum = 0);

	UFUNCTION(BlueprintPure, Category = "Battle Royale|Online")
	static FString GetLocalUserId(int32 LocalUserNum = 0);
};
