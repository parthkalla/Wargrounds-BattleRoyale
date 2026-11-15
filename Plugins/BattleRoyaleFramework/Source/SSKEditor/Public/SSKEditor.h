// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"
#include "Containers/Ticker.h"

DECLARE_LOG_CATEGORY_EXTERN(LogSSKEditor, Log, All);

class FSSKEditorModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

private:
	void RegisterMenuExtensions();
	void OnPostEngineInitForLicense();
	void OpenSteamAdminPanel();
	void OnPackageAndDeploySelected();
	void OnLoginToSteamCMD();
	void OnCreateResetPackagingProfile();
	void OpenProjectSettings();
	void OnStagingCompleted(const FString& StageName, double StageTime);
	void OnPackagingCompleted(bool bSuccess, double ExecutionTime, int32 ReturnCode);
	void CopySteamFilesToExecutableDirectory(const FString& StagingDirectory, const FString& ProjectName);
	TSharedRef<SWidget> GenerateMenuContent();

	FDelegateHandle LicensePostEngineInitHandle;
	FTSTicker::FDelegateHandle LicensePanelTickerHandle;
};
