// Copyright (c) 2026 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Delegates/DelegateCombinations.h"

DECLARE_LOG_CATEGORY_EXTERN(LogSSKLicense, Log, All);

enum class ESSKLicenseState : uint8
{
	Unknown,
	Verifying,
	Verified,
	Invalid,
	Expired,
	NetworkError
};

DECLARE_MULTICAST_DELEGATE_OneParam(FOnSSKLicenseStateChanged, ESSKLicenseState);

/** Verifies purchase with asrockstudios.in / local payment-server before the plugin can run. */
class STEAMSUBSYSTEMKIT_API FSSKLicenseManager
{
public:
	static FSSKLicenseManager& Get();

	void Initialize();
	void Shutdown();

	bool IsLicensed() const;
	bool EnsureLicensed(FString* OutError = nullptr);
	bool ShouldBypassLicenseCheck() const;
	ESSKLicenseState GetLicenseState() const { return LicenseState; }
	FText GetStatusText() const;

	void SetCredentials(const FString& InLicenseKey, const FString& InPurchaseEmail);
	void RequestVerification(bool bForceRefresh = false);
	FString GetVerifyUrl() const;

	void GetSavedCredentials(FString& OutLicenseKey, FString& OutPurchaseEmail) const;
	void SaveCredentialsToDisk() const;

	FOnSSKLicenseStateChanged& OnLicenseStateChanged() { return LicenseStateChanged; }

private:
	FSSKLicenseManager() = default;

	FString GetMachineId() const;
	FString GetCacheDir() const;
	FString GetCacheFilePath() const;
	FString GetCredentialsFilePath() const;
	bool LoadCachedLicense();
	bool LoadCredentialsFromDisk();
	bool SaveCachedLicense(const FString& Token, int64 ExpiresAtUnix) const;
	void ClearCachedLicense() const;
	void SetLicenseState(ESSKLicenseState NewState);
	void HandleVerifyResponse(int32 ResponseCode, const FString& ResponseBody, bool bWasRequestSuccessful);
	void ShowEditorActivationPromptIfNeeded();

	static constexpr const TCHAR* ProductSlug = TEXT("steam");
	/** Local verify while developing; switch GetVerifyUrl() to ProductionVerifyUrl for shipping builds. */
	static constexpr const TCHAR* DefaultVerifyUrl = TEXT("http://127.0.0.1:23439/api/v1/plugin/verify");
	static constexpr const TCHAR* ProductionVerifyUrl = TEXT("https://asrockstudios.in/api/v1/plugin/verify");

	FString LicenseKey;
	FString PurchaseEmail;
	FString CachedToken;
	int64 CachedExpiresAtUnix = 0;
	ESSKLicenseState LicenseState = ESSKLicenseState::Unknown;
	bool bInitialized = false;
	bool bVerifyInFlight = false;
	FOnSSKLicenseStateChanged LicenseStateChanged;
};
