// Copyright (c) 2026 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "EOKLicenseManager.h"
#include "Widgets/SCompoundWidget.h"

class SEditableTextBox;
class STextBlock;
class SButton;
class SWindow;

/** Editor launch panel: enter license key / email, verify, or disable the plugin. */
class SEOKLicenseActivationWindow : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SEOKLicenseActivationWindow) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, TSharedRef<SWindow> InOwnerWindow);

	/** Opens the activation window once per session if EOK is enabled and not licensed. */
	static void TryShowOnEditorStartup();

private:
	FReply OnVerifyClicked();
	FReply OnDisablePluginClicked();
	void OnLicenseStateChanged(EEOKLicenseState NewState);
	void OnOwnerWindowClosed(const TSharedRef<SWindow>& Window);
	void RefreshStatus();
	void CloseWindow(bool bExitEditor);
	void SaveCredentialsToSettings();

	TWeakPtr<SWindow> OwnerWindow;
	TSharedPtr<SEditableTextBox> LicenseKeyBox;
	TSharedPtr<SEditableTextBox> PurchaseEmailBox;
	TSharedPtr<STextBlock> StatusText;
	TSharedPtr<SButton> VerifyButton;
	FDelegateHandle LicenseStateHandle;
	bool bVerifyInProgress = false;
	bool bHandledCloseAction = false;

	static bool bShownThisSession;
};
