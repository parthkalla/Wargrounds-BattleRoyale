// Copyright (c) 2026 Asrock Studios. All Rights Reserved.

#include "SSKLicenseManager.h"

#include "Dom/JsonObject.h"
#include "GenericPlatform/GenericPlatformMisc.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/SecureHash.h"
#include "Modules/ModuleManager.h"
#include "Runtime/Launch/Resources/Version.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

#if WITH_EDITOR
#include "Misc/MessageDialog.h"
#endif

DEFINE_LOG_CATEGORY(LogSSKLicense);

FSSKLicenseManager& FSSKLicenseManager::Get()
{
	static FSSKLicenseManager Instance;
	return Instance;
}

void FSSKLicenseManager::Initialize()
{
	if (bInitialized)
	{
		return;
	}

	bInitialized = true;

	if (ShouldBypassLicenseCheck())
	{
		SetLicenseState(ESSKLicenseState::Verified);
		UE_LOG(LogSSKLicense, Log, TEXT("License check bypassed (commandlet / internal build)."));
		return;
	}

	LoadCredentialsFromDisk();

	if (LoadCachedLicense())
	{
		SetLicenseState(ESSKLicenseState::Verified);
		UE_LOG(LogSSKLicense, Log, TEXT("Steam Subsystem Kit license validated from cache."));
		return;
	}

	SetLicenseState(ESSKLicenseState::Invalid);
	ShowEditorActivationPromptIfNeeded();
}

void FSSKLicenseManager::Shutdown()
{
	bInitialized = false;
	bVerifyInFlight = false;
}

bool FSSKLicenseManager::ShouldBypassLicenseCheck() const
{
	// Cooks / packaging must not block on license UI or network.
	if (IsRunningCommandlet())
	{
		return true;
	}

#if WITH_EDITOR
	// Automation / CI only â€” no public cmdline skip flag.
	if (GIsAutomationTesting)
	{
		return true;
	}
#endif

	return false;
}

bool FSSKLicenseManager::IsLicensed() const
{
	if (ShouldBypassLicenseCheck())
	{
		return true;
	}

	return LicenseState == ESSKLicenseState::Verified;
}

bool FSSKLicenseManager::EnsureLicensed(FString* OutError)
{
	Initialize();

	if (IsLicensed())
	{
		return true;
	}

	if (OutError)
	{
		*OutError = GetStatusText().ToString();
	}

	ShowEditorActivationPromptIfNeeded();
	return false;
}

FText FSSKLicenseManager::GetStatusText() const
{
	switch (LicenseState)
	{
	case ESSKLicenseState::Verified:
		return NSLOCTEXT("SSKLicense", "Verified", "Purchase verified.");
	case ESSKLicenseState::Verifying:
		return FText::Format(
			NSLOCTEXT("SSKLicense", "VerifyingFmt", "Verifying license with {0}..."),
			FText::FromString(GetVerifyUrl()));
	case ESSKLicenseState::Expired:
		return NSLOCTEXT("SSKLicense", "Expired", "License expired. Re-verify your purchase email and license key.");
	case ESSKLicenseState::NetworkError:
		return FText::Format(
			NSLOCTEXT("SSKLicense", "NetworkErrorFmt", "Could not reach license server. Is local payment-server running?\n{0}"),
			FText::FromString(GetVerifyUrl()));
	case ESSKLicenseState::Invalid:
	default:
		return NSLOCTEXT("SSKLicense", "Invalid", "Steam Subsystem Kit is locked until your license is verified. Enter your license key and purchase email, then click Verify.");
	}
}

void FSSKLicenseManager::SetCredentials(const FString& InLicenseKey, const FString& InPurchaseEmail)
{
	LicenseKey = InLicenseKey.TrimStartAndEnd();
	PurchaseEmail = InPurchaseEmail.TrimStartAndEnd();
}

FString FSSKLicenseManager::GetVerifyUrl() const
{
	
#if WITH_EDITOR
	return FString(DefaultVerifyUrl);
#else
	return FString(ProductionVerifyUrl);
#endif

}

void FSSKLicenseManager::GetSavedCredentials(FString& OutLicenseKey, FString& OutPurchaseEmail) const
{
	OutLicenseKey = LicenseKey;
	OutPurchaseEmail = PurchaseEmail;
}

void FSSKLicenseManager::SaveCredentialsToDisk() const
{
	TSharedPtr<FJsonObject> JsonObject = MakeShared<FJsonObject>();
	JsonObject->SetStringField(TEXT("license_key"), LicenseKey);
	JsonObject->SetStringField(TEXT("email"), PurchaseEmail);

	FString Output;
	const TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&Output);
	if (!FJsonSerializer::Serialize(JsonObject.ToSharedRef(), Writer))
	{
		return;
	}

	FFileHelper::SaveStringToFile(Output, *GetCredentialsFilePath());
}

bool FSSKLicenseManager::LoadCredentialsFromDisk()
{
	FString Text;
	if (!FFileHelper::LoadFileToString(Text, *GetCredentialsFilePath()))
	{
		return false;
	}

	TSharedPtr<FJsonObject> JsonObject;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Text);
	if (!FJsonSerializer::Deserialize(Reader, JsonObject) || !JsonObject.IsValid())
	{
		return false;
	}

	JsonObject->TryGetStringField(TEXT("license_key"), LicenseKey);
	JsonObject->TryGetStringField(TEXT("email"), PurchaseEmail);
	LicenseKey.TrimStartAndEndInline();
	PurchaseEmail.TrimStartAndEndInline();
	return !LicenseKey.IsEmpty() || !PurchaseEmail.IsEmpty();
}

void FSSKLicenseManager::RequestVerification(bool bForceRefresh)
{
	if (ShouldBypassLicenseCheck())
	{
		SetLicenseState(ESSKLicenseState::Verified);
		return;
	}

	if (LicenseKey.IsEmpty() || PurchaseEmail.IsEmpty())
	{
		SetLicenseState(ESSKLicenseState::Invalid);
		return;
	}

	if (bVerifyInFlight)
	{
		return;
	}

	if (!bForceRefresh && LoadCachedLicense())
	{
		SetLicenseState(ESSKLicenseState::Verified);
		return;
	}

	bVerifyInFlight = true;
	SetLicenseState(ESSKLicenseState::Verifying);

	const FString Url = GetVerifyUrl();
	UE_LOG(LogSSKLicense, Log, TEXT("Verifying license against %s"), *Url);

	FModuleManager::LoadModuleChecked<FHttpModule>(TEXT("HTTP"));
	TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = FHttpModule::Get().CreateRequest();
	Request->SetURL(Url);
	Request->SetVerb(TEXT("POST"));
	Request->SetHeader(TEXT("Content-Type"), TEXT("application/json"));
	Request->SetHeader(TEXT("User-Agent"), TEXT("Steam Subsystem Kit/1.0"));

	TSharedPtr<FJsonObject> Payload = MakeShared<FJsonObject>();
	Payload->SetStringField(TEXT("product"), ProductSlug);
	Payload->SetStringField(TEXT("license_key"), LicenseKey);
	Payload->SetStringField(TEXT("email"), PurchaseEmail);
	Payload->SetStringField(TEXT("machine_id"), GetMachineId());
	Payload->SetStringField(TEXT("engine_version"), FString::Printf(TEXT("%d.%d"), ENGINE_MAJOR_VERSION, ENGINE_MINOR_VERSION));

	FString Body;
	const TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&Body);
	FJsonSerializer::Serialize(Payload.ToSharedRef(), Writer);
	Request->SetContentAsString(Body);

	Request->OnProcessRequestComplete().BindLambda(
		[this](FHttpRequestPtr, FHttpResponsePtr Response, bool bConnectedSuccessfully)
		{
			bVerifyInFlight = false;

			const int32 ResponseCode = Response.IsValid() ? Response->GetResponseCode() : 0;
			const FString ResponseBody = Response.IsValid() ? Response->GetContentAsString() : FString();
			HandleVerifyResponse(ResponseCode, ResponseBody, bConnectedSuccessfully);
		});

	if (!Request->ProcessRequest())
	{
		bVerifyInFlight = false;
		SetLicenseState(ESSKLicenseState::NetworkError);
	}
}

FString FSSKLicenseManager::GetMachineId() const
{
	FString RawId = FPlatformMisc::GetLoginId();
	if (RawId.IsEmpty())
	{
		RawId = FPlatformProcess::ComputerName();
	}

	return FMD5::HashAnsiString(*RawId);
}

FString FSSKLicenseManager::GetCacheDir() const
{
	const FString CacheDir = FPaths::Combine(FPlatformProcess::UserSettingsDir(), TEXT("ASRockStudios"), TEXT("SSK"));
	IFileManager::Get().MakeDirectory(*CacheDir, true);
	return CacheDir;
}

FString FSSKLicenseManager::GetCacheFilePath() const
{
	return FPaths::Combine(GetCacheDir(), TEXT("license.cache"));
}

FString FSSKLicenseManager::GetCredentialsFilePath() const
{
	return FPaths::Combine(GetCacheDir(), TEXT("credentials.json"));
}

bool FSSKLicenseManager::LoadCachedLicense()
{
	FString CacheText;
	if (!FFileHelper::LoadFileToString(CacheText, *GetCacheFilePath()))
	{
		return false;
	}

	TSharedPtr<FJsonObject> JsonObject;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(CacheText);
	if (!FJsonSerializer::Deserialize(Reader, JsonObject) || !JsonObject.IsValid())
	{
		return false;
	}

	FString CachedMachineId;
	FString CachedEmail;
	if (!JsonObject->TryGetStringField(TEXT("machine_id"), CachedMachineId)
		|| !JsonObject->TryGetStringField(TEXT("email"), CachedEmail)
		|| !JsonObject->TryGetStringField(TEXT("token"), CachedToken))
	{
		return false;
	}

	CachedExpiresAtUnix = static_cast<int64>(JsonObject->GetNumberField(TEXT("expires_at")));

	if (!CachedMachineId.Equals(GetMachineId(), ESearchCase::CaseSensitive))
	{
		return false;
	}

	const int64 NowUnix = FDateTime::UtcNow().ToUnixTimestamp();
	if (CachedExpiresAtUnix <= NowUnix)
	{
		SetLicenseState(ESSKLicenseState::Expired);
		return false;
	}

	PurchaseEmail = CachedEmail;
	return !CachedToken.IsEmpty();
}

bool FSSKLicenseManager::SaveCachedLicense(const FString& Token, int64 ExpiresAtUnix) const
{
	TSharedPtr<FJsonObject> JsonObject = MakeShared<FJsonObject>();
	JsonObject->SetStringField(TEXT("token"), Token);
	JsonObject->SetNumberField(TEXT("expires_at"), static_cast<double>(ExpiresAtUnix));
	JsonObject->SetStringField(TEXT("machine_id"), GetMachineId());
	JsonObject->SetStringField(TEXT("email"), PurchaseEmail);
	JsonObject->SetStringField(TEXT("product"), ProductSlug);

	FString Output;
	const TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&Output);
	if (!FJsonSerializer::Serialize(JsonObject.ToSharedRef(), Writer))
	{
		return false;
	}

	return FFileHelper::SaveStringToFile(Output, *GetCacheFilePath());
}

void FSSKLicenseManager::ClearCachedLicense() const
{
	IFileManager::Get().Delete(*GetCacheFilePath(), false, true, true);
}

void FSSKLicenseManager::SetLicenseState(ESSKLicenseState NewState)
{
	if (LicenseState == NewState)
	{
		return;
	}

	LicenseState = NewState;
	LicenseStateChanged.Broadcast(NewState);

	if (NewState == ESSKLicenseState::Invalid)
	{
		ShowEditorActivationPromptIfNeeded();
	}
}

void FSSKLicenseManager::HandleVerifyResponse(int32 ResponseCode, const FString& ResponseBody, bool bWasRequestSuccessful)
{
	if (!bWasRequestSuccessful || ResponseCode < 200 || ResponseCode >= 300)
	{
		if (LoadCachedLicense())
		{
			UE_LOG(LogSSKLicense, Warning, TEXT("Online verification failed; using cached license."));
			SetLicenseState(ESSKLicenseState::Verified);
			return;
		}

		SetLicenseState(ResponseCode == 0 ? ESSKLicenseState::NetworkError : ESSKLicenseState::Invalid);
		UE_LOG(LogSSKLicense, Error, TEXT("License verification failed. HTTP %d Body: %s"), ResponseCode, *ResponseBody);
		return;
	}

	TSharedPtr<FJsonObject> JsonObject;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(ResponseBody);
	if (!FJsonSerializer::Deserialize(Reader, JsonObject) || !JsonObject.IsValid())
	{
		SetLicenseState(ESSKLicenseState::Invalid);
		return;
	}

	bool bVerified = false;
	JsonObject->TryGetBoolField(TEXT("verified"), bVerified);
	if (!bVerified)
	{
		ClearCachedLicense();
		SetLicenseState(ESSKLicenseState::Invalid);
		return;
	}

	FString Token;
	if (!JsonObject->TryGetStringField(TEXT("token"), Token) || Token.IsEmpty())
	{
		SetLicenseState(ESSKLicenseState::Invalid);
		return;
	}

	int64 ExpiresAtUnix = FDateTime::UtcNow().ToUnixTimestamp() + (7 * 24 * 60 * 60);
	double ExpiresField = 0.0;
	if (JsonObject->TryGetNumberField(TEXT("expires_at"), ExpiresField))
	{
		ExpiresAtUnix = static_cast<int64>(ExpiresField);
	}

	CachedToken = Token;
	CachedExpiresAtUnix = ExpiresAtUnix;
	SaveCachedLicense(Token, ExpiresAtUnix);
	SaveCredentialsToDisk();
	SetLicenseState(ESSKLicenseState::Verified);
	UE_LOG(LogSSKLicense, Log, TEXT("Steam Subsystem Kit purchase verified successfully."));
}

void FSSKLicenseManager::ShowEditorActivationPromptIfNeeded()
{
	// Activation UI is owned by EOKEditor (SEOKLicenseActivationWindow) on editor startup.
}

