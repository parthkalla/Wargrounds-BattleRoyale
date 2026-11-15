// Copyright (c) 2026 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Delegates/DelegateCombinations.h"

DECLARE_LOG_CATEGORY_EXTERN(LogEOKLicense, Log, All);

enum class EEOKLicenseState : uint8
{
	Unknown,
	Verifying,
	Verified,
	Invalid,
	Expired,
	NetworkError
};

DECLARE_MULTICAST_DELEGATE_OneParam(FOnEOKLicenseStateChanged, EEOKLicenseState);

/** Verifies Fab purchase with asrockstudios.in before the plugin can initialize EOS. */
class EpicOnlineServicesKitV2_API FEOKLicenseManager
{
public:
	static FEOKLicenseManager& Get();

	void Initialize();
	void Shutdown();

	bool IsLicensed() const;
	/** Initialize if needed, then return whether play/API use is allowed. Optionally fills OutError. */
	bool EnsureLicensed(FString* OutError = nullptr);
	bool ShouldBypassLicenseCheck() const;
	EEOKLicenseState GetLicenseState() const { return LicenseState; }
	FText GetStatusText() const;

	void SetCredentials(const FString& InLicenseKey, const FString& InPurchaseEmail);
	void RequestVerification(bool bForceRefresh = false);
	FString GetVerifyUrl() const;

	/** Last key/email entered in the activation window (not Project Settings). */
	void GetSavedCredentials(FString& OutLicenseKey, FString& OutPurchaseEmail) const;
	void SaveCredentialsToDisk() const;

	FOnEOKLicenseStateChanged& OnLicenseStateChanged() { return LicenseStateChanged; }

private:
	FEOKLicenseManager() = default;

	FString GetMachineId() const;
	FString GetCacheDir() const;
	FString GetCacheFilePath() const;
	FString GetCredentialsFilePath() const;
	bool LoadCachedLicense();
	bool LoadCredentialsFromDisk();
	bool SaveCachedLicense(const FString& Token, int64 ExpiresAtUnix) const;
	void ClearCachedLicense() const;
	void SetLicenseState(EEOKLicenseState NewState);
	void HandleVerifyResponse(int32 ResponseCode, const FString& ResponseBody, bool bWasRequestSuccessful);
	void ShowEditorActivationPromptIfNeeded();

	static constexpr const TCHAR* ProductSlug = TEXT("eos");
	/** TEMP: local verify only until production /api/v1/plugin/verify is deployed. */
	static constexpr const TCHAR* DefaultVerifyUrl = TEXT("http://127.0.0.1:23439/api/v1/plugin/verify");
	static constexpr const TCHAR* ProductionVerifyUrl = TEXT("https://asrockstudios.in/api/v1/plugin/verify");

	FString LicenseKey;
	FString PurchaseEmail;
	FString CachedToken;
	int64 CachedExpiresAtUnix = 0;
	EEOKLicenseState LicenseState = EEOKLicenseState::Unknown;
	bool bInitialized = false;
	bool bVerifyInFlight = false;
	FOnEOKLicenseStateChanged LicenseStateChanged;
};
