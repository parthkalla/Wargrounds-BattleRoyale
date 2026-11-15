// Copyright (c) 2026 Asrock Studios. All Rights Reserved.

#include "EOKLicenseActivationWindow.h"

#include "EOKLicenseManager.h"
#include "Framework/Application/SlateApplication.h"
#include "Interfaces/IPluginManager.h"
#include "Interfaces/IProjectManager.h"
#include "Misc/MessageDialog.h"
#include "UnrealEdMisc.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSeparator.h"
#include "Widgets/Layout/SUniformGridPanel.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SWindow.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "EOKLicenseActivation"

bool SEOKLicenseActivationWindow::bShownThisSession = false;

void SEOKLicenseActivationWindow::TryShowOnEditorStartup()
{
	if (bShownThisSession)
	{
		return;
	}

	const TSharedPtr<IPlugin> Plugin = IPluginManager::Get().FindPlugin(TEXT("EpicOnlineServices-Kit"));
	if (!Plugin.IsValid() || !Plugin->IsEnabled())
	{
		return;
	}

	FEOKLicenseManager& LicenseManager = FEOKLicenseManager::Get();
	LicenseManager.Initialize();

	if (LicenseManager.ShouldBypassLicenseCheck() || LicenseManager.IsLicensed())
	{
		UE_LOG(LogTemp, Log, TEXT("EOK license panel skipped (already licensed / bypass)."));
		return;
	}

	if (!FSlateApplication::IsInitialized())
	{
		UE_LOG(LogTemp, Warning, TEXT("EOK license panel deferred: Slate not ready."));
		return;
	}

	bShownThisSession = true;

	const TSharedRef<SWindow> Window = SNew(SWindow)
		.Title(LOCTEXT("WindowTitle", "Epic Online Services-Kit — License Verification"))
		.ClientSize(FVector2D(520.f, 380.f))
		.SupportsMaximize(false)
		.SupportsMinimize(false)
		.SizingRule(ESizingRule::FixedSize)
		.IsTopmostWindow(false)
		.FocusWhenFirstShown(true);

	Window->SetContent(SNew(SEOKLicenseActivationWindow, Window));
	FSlateApplication::Get().AddWindow(Window, true);
}

void SEOKLicenseActivationWindow::Construct(const FArguments& InArgs, TSharedRef<SWindow> InOwnerWindow)
{
	OwnerWindow = InOwnerWindow;
	bHandledCloseAction = false;

	FString InitialKey;
	FString InitialEmail;
	FEOKLicenseManager::Get().GetSavedCredentials(InitialKey, InitialEmail);

	LicenseStateHandle = FEOKLicenseManager::Get().OnLicenseStateChanged().AddSP(
		this, &SEOKLicenseActivationWindow::OnLicenseStateChanged);

	InOwnerWindow->SetOnWindowClosed(FOnWindowClosed::CreateSP(
		this, &SEOKLicenseActivationWindow::OnOwnerWindowClosed));

	ChildSlot
	[
		SNew(SBorder)
		.Padding(20.f)
		.BorderImage(FCoreStyle::Get().GetBrush("ToolPanel.GroupBorder"))
		[
			SNew(SVerticalBox)

			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.f, 0.f, 0.f, 12.f)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("Heading", "Activate Epic Online Services-Kit"))
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 16))
			]

			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.f, 0.f, 0.f, 16.f)
			[
				SNew(STextBlock)
				.AutoWrapText(true)
				.Text(LOCTEXT(
					"Body",
					"Enter the license key and purchase email from your Fab / asrockstudios.in receipt. "
					"Closing this window (X) will quit the editor. After a successful verify, this panel will not appear again until the license expires."))
			]

			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.f, 0.f, 0.f, 4.f)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("LicenseKeyLabel", "License Key"))
			]

			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.f, 0.f, 0.f, 12.f)
			[
				SAssignNew(LicenseKeyBox, SEditableTextBox)
				.Text(FText::FromString(InitialKey))
				.HintText(LOCTEXT("LicenseKeyHint", "EOK-XXXX-XXXX-XXXX"))
			]

			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.f, 0.f, 0.f, 4.f)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("EmailLabel", "Purchase Email"))
			]

			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.f, 0.f, 0.f, 12.f)
			[
				SAssignNew(PurchaseEmailBox, SEditableTextBox)
				.Text(FText::FromString(InitialEmail))
				.HintText(LOCTEXT("EmailHint", "you@studio.com"))
			]

			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.f, 0.f, 0.f, 16.f)
			[
				SAssignNew(StatusText, STextBlock)
				.AutoWrapText(true)
				.Text(FEOKLicenseManager::Get().GetStatusText())
				.ColorAndOpacity(FSlateColor(FLinearColor(0.85f, 0.85f, 0.85f)))
			]

			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.f, 0.f, 0.f, 12.f)
			[
				SNew(SUniformGridPanel)
				.SlotPadding(FMargin(0.f, 0.f, 8.f, 0.f))

				+ SUniformGridPanel::Slot(0, 0)
				[
					SAssignNew(VerifyButton, SButton)
					.HAlign(HAlign_Center)
					.VAlign(VAlign_Center)
					.Text(LOCTEXT("VerifyBtn", "Verify"))
					.OnClicked(this, &SEOKLicenseActivationWindow::OnVerifyClicked)
				]

				+ SUniformGridPanel::Slot(1, 0)
				[
					SNew(SButton)
					.HAlign(HAlign_Center)
					.VAlign(VAlign_Center)
					.Text(LOCTEXT("DisableBtn", "Disable plugin and continue"))
					.OnClicked(this, &SEOKLicenseActivationWindow::OnDisablePluginClicked)
				]
			]

			+ SVerticalBox::Slot()
			.AutoHeight()
			[
				SNew(SSeparator)
			]

			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.f, 12.f, 0.f, 0.f)
			[
				SNew(STextBlock)
				.AutoWrapText(true)
				.ColorAndOpacity(FSlateColor(FLinearColor(0.55f, 0.55f, 0.55f)))
				.Text(LOCTEXT(
					"Footer",
					"Support: https://asrockstudios.in/support  ·  X closes the editor. Use Disable plugin to keep working without EOK."))
			]
		]
	];

	RefreshStatus();
}

FReply SEOKLicenseActivationWindow::OnVerifyClicked()
{
	if (bVerifyInProgress)
	{
		return FReply::Handled();
	}

	const FString Key = LicenseKeyBox.IsValid() ? LicenseKeyBox->GetText().ToString().TrimStartAndEnd() : FString();
	const FString Email = PurchaseEmailBox.IsValid() ? PurchaseEmailBox->GetText().ToString().TrimStartAndEnd() : FString();

	if (Key.IsEmpty() || Email.IsEmpty())
	{
		if (StatusText.IsValid())
		{
			StatusText->SetText(LOCTEXT("MissingFields", "Enter both license key and purchase email."));
			StatusText->SetColorAndOpacity(FSlateColor(FLinearColor(0.95f, 0.35f, 0.3f)));
		}
		return FReply::Handled();
	}

	bVerifyInProgress = true;
	if (VerifyButton.IsValid())
	{
		VerifyButton->SetEnabled(false);
	}
	if (StatusText.IsValid())
	{
		StatusText->SetText(FText::Format(
			LOCTEXT("VerifyingFmt", "Verifying with {0}..."),
			FText::FromString(FEOKLicenseManager::Get().GetVerifyUrl())));
		StatusText->SetColorAndOpacity(FSlateColor(FLinearColor(0.75f, 0.85f, 1.f)));
	}

	SaveCredentialsToSettings();
	FEOKLicenseManager::Get().SetCredentials(Key, Email);
	FEOKLicenseManager::Get().RequestVerification(true);
	return FReply::Handled();
}

FReply SEOKLicenseActivationWindow::OnDisablePluginClicked()
{
	const EAppReturnType::Type Confirm = FMessageDialog::Open(
		EAppMsgType::YesNo,
		LOCTEXT(
			"DisableConfirm",
			"Disable Epic Online Services-Kit for this project and restart the editor?\n\n"
			"You can re-enable it later from Edit > Plugins."),
		LOCTEXT("DisableConfirmTitle", "Disable plugin and continue"));

	if (Confirm != EAppReturnType::Yes)
	{
		return FReply::Handled();
	}

	FText FailReason;
	if (!IProjectManager::Get().SetPluginEnabled(TEXT("EpicOnlineServices-Kit"), false, FailReason))
	{
		FMessageDialog::Open(
			EAppMsgType::Ok,
			FText::Format(
				LOCTEXT("DisableFailed", "Could not disable the plugin:\n{0}"),
				FailReason));
		return FReply::Handled();
	}

	CloseWindow(false);
	FUnrealEdMisc::Get().RestartEditor(true);
	return FReply::Handled();
}

void SEOKLicenseActivationWindow::OnLicenseStateChanged(EEOKLicenseState NewState)
{
	bVerifyInProgress = (NewState == EEOKLicenseState::Verifying);
	if (VerifyButton.IsValid())
	{
		VerifyButton->SetEnabled(!bVerifyInProgress);
	}

	RefreshStatus();

	if (NewState == EEOKLicenseState::Verified)
	{
		SaveCredentialsToSettings();

		FMessageDialog::Open(
			EAppMsgType::Ok,
			LOCTEXT(
				"VerifiedMsg",
				"License verified. The editor will restart so Epic Online Services-Kit can finish loading."),
			LOCTEXT("VerifiedTitle", "License verified"));

		CloseWindow(false);
		FUnrealEdMisc::Get().RestartEditor(true);
	}
}

void SEOKLicenseActivationWindow::OnOwnerWindowClosed(const TSharedRef<SWindow>&)
{
	if (LicenseStateHandle.IsValid())
	{
		FEOKLicenseManager::Get().OnLicenseStateChanged().Remove(LicenseStateHandle);
		LicenseStateHandle.Reset();
	}

	if (bHandledCloseAction)
	{
		return;
	}

	// User hit the window X — quit the editor.
	FPlatformMisc::RequestExit(false);
}

void SEOKLicenseActivationWindow::RefreshStatus()
{
	if (!StatusText.IsValid())
	{
		return;
	}

	const EEOKLicenseState State = FEOKLicenseManager::Get().GetLicenseState();
	const FString VerifyUrl = FEOKLicenseManager::Get().GetVerifyUrl();
	StatusText->SetText(FText::Format(
		LOCTEXT("StatusWithUrl", "{0}\nServer: {1}"),
		FEOKLicenseManager::Get().GetStatusText(),
		FText::FromString(VerifyUrl)));

	switch (State)
	{
	case EEOKLicenseState::Verified:
		StatusText->SetColorAndOpacity(FSlateColor(FLinearColor(0.35f, 0.85f, 0.45f)));
		break;
	case EEOKLicenseState::Verifying:
		StatusText->SetColorAndOpacity(FSlateColor(FLinearColor(0.75f, 0.85f, 1.f)));
		break;
	case EEOKLicenseState::NetworkError:
	case EEOKLicenseState::Invalid:
	case EEOKLicenseState::Expired:
		StatusText->SetColorAndOpacity(FSlateColor(FLinearColor(0.95f, 0.35f, 0.3f)));
		break;
	default:
		StatusText->SetColorAndOpacity(FSlateColor(FLinearColor(0.85f, 0.85f, 0.85f)));
		break;
	}
}

void SEOKLicenseActivationWindow::SaveCredentialsToSettings()
{
	if (!LicenseKeyBox.IsValid() || !PurchaseEmailBox.IsValid())
	{
		return;
	}

	FEOKLicenseManager::Get().SetCredentials(
		LicenseKeyBox->GetText().ToString().TrimStartAndEnd(),
		PurchaseEmailBox->GetText().ToString().TrimStartAndEnd());
	FEOKLicenseManager::Get().SaveCredentialsToDisk();
}

void SEOKLicenseActivationWindow::CloseWindow(bool bExitEditor)
{
	bHandledCloseAction = !bExitEditor;

	if (LicenseStateHandle.IsValid())
	{
		FEOKLicenseManager::Get().OnLicenseStateChanged().Remove(LicenseStateHandle);
		LicenseStateHandle.Reset();
	}

	if (const TSharedPtr<SWindow> Window = OwnerWindow.Pin())
	{
		Window->RequestDestroyWindow();
	}

	if (bExitEditor)
	{
		FPlatformMisc::RequestExit(false);
	}
}

#undef LOCTEXT_NAMESPACE
