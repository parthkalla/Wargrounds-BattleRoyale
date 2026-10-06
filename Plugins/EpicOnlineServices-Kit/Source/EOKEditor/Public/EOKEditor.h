// Copyright (c) 2026 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "Misc/InteractiveProcess.h"
#include "Editor/UnrealEd/Public/Editor.h"
#include "Modules/ModuleManager.h"

DECLARE_LOG_CATEGORY_EXTERN(LogEOKEditor, Log, All);

class SEditableTextBox;
class SWindow;
class SNotificationItem;

class FEOKEditorModule : public IModuleInterface
{
public:
    virtual void StartupModule() override;
    virtual void ShutdownModule() override;
    void BuildProcessCompleted(int I, bool bArg);
    void HandleProcessCanceled();
    void HandleProcessOutput(const FString& String);

private:
    void RegisterMenuExtensions();
    void OnPostEngineInitForLicense();
    void OpenDevPortal();
    void OnPackageAndDeploySelected();
    void OpenDevTool();
    void OpenRedistributableInstallerTool();
    TSharedRef<SWidget> GenerateMenuContent();
    TSharedPtr<FInteractiveProcess> InteractiveProcess;
    TSharedPtr<FInteractiveProcess> InteractiveProcessLogin;
    TSharedPtr<SEditableTextBox> SteamGuardTextBox;
    TSharedPtr<SWindow> SteamGuardWindow;
    TSharedPtr<SNotificationItem> NotificationItem;
    FDelegateHandle PostEngineInitHandle;
    FTSTicker::FDelegateHandle LicensePanelTickerHandle;
};
