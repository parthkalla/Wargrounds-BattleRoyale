// Copyright (c) 2026 Asrock Studios. All Rights Reserved.

#include "SSKLicenseActivationWindow.h"

#include "SSKLicenseManager.h"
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

#define LOCTEXT_NAMESPACE "SSKLicenseActivation"

bool SSSKLicenseActivationWindow::bShownThisSession = false;

void SSSKLicenseActivationWindow::TryShowOnEditorStartup()
{
	if (bShownThisSession)
	{
		return;
	}

	const TSharedPtr<IPlugin> Plugin = IPluginManager::Get().FindPlugin(TEXT("SteamSubsystemKit"));
	if (!Plugin.IsValid() || !Plugin->IsEnabled())
	{
		return;
	}

	FSSKLicenseManager& LicenseManager = FSSKLicenseManager::Get();
	LicenseManager.Initialize();

	if (LicenseManager.ShouldBypassLicenseCheck() || LicenseManager.IsLicensed())
	{
		UE_LOG(LogTemp, Log, TEXT(" SSK license panel skipped (already licensed / bypass)."));
		return;
	}

	if (!FSlateApplication::IsInitialized())
	{
		UE_LOG(LogTemp, Warning, TEXT(" SSK license panel deferred: Slate not ready."));
		return;
	}

	bShownThisSession = true;

	const TSharedRef<SWindow> Window = SNew(SWindow)
		.Title(LOCTEXT("WindowTitle", "Steam Subsystem Kit â€” License Verification"))
		.ClientSize(FVector2D(520.f, 380.f))
		.SupportsMaximize(false)
		.SupportsMinimize(false)
		.SizingRule(ESizingRule::FixedSize)
		.IsTopmostWindow(false)
		.FocusWhenFirstShown(true);

	Window->SetContent(SNew(SSSKLicenseActivationWindow, Window));
	FSlateApplication::Get().AddWindow(Window, true);
}

void SSSKLicenseActivationWindow::Construct(const FArguments& InArgs, TSharedRef<SWindow> InOwnerWindow)
{
	OwnerWindow = InOwnerWindow;
	bHandledCloseAction = false;

	FString InitialKey;
	FString InitialEmail;
	FSSKLicenseManager::Get().GetSavedCredentials(InitialKey, InitialEmail);

	LicenseStateHandle = FSSKLicenseManager::Get().OnLicenseStateChanged().AddSP(
		this, &SSSKLicenseActivationWindow::OnLicenseStateChanged);

	InOwnerWindow->SetOnWindowClosed(FOnWindowClosed::CreateSP(
		this, &SSSKLicenseActivationWindow::OnOwnerWindowClosed));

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
				.Text(LOCTEXT("Heading", "Activate Steam Subsystem Kit"))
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
				.HintText(LOCTEXT("LicenseKeyHint", "SSK-XXXX-XXXX-XXXX"))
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
				.Text(FSSKLicenseManager::Get().GetStatusText())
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
					.OnClicked(this, &SSSKLicenseActivationWindow::OnVerifyClicked)
				]

				+ SUniformGridPanel::Slot(1, 0)
				[
					SNew(SButton)
					.HAlign(HAlign_Center)
					.VAlign(VAlign_Center)
					.Text(LOCTEXT("DisableBtn", "Disable plugin and continue"))
					.OnClicked(this, &SSSKLicenseActivationWindow::OnDisablePluginClicked)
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
					"Support: https://asrockstudios.in/support  Â·  X closes the editor. Use Disable plugin to keep working without SSK."))
			]
		]
	];

	RefreshStatus();
}

FReply SSSKLicenseActivationWindow::OnVerifyClicked()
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
			FText::FromString(FSSKLicenseManager::Get().GetVerifyUrl())));
		StatusText->SetColorAndOpacity(FSlateColor(FLinearColor(0.75f, 0.85f, 1.f)));
	}

	SaveCredentialsToSettings();
	FSSKLicenseManager::Get().SetCredentials(Key, Email);
	FSSKLicenseManager::Get().RequestVerification(true);
	return FReply::Handled();
}

FReply SSSKLicenseActivationWindow::OnDisablePluginClicked()
{
	const EAppReturnType::Type Confirm = FMessageDialog::Open(
		EAppMsgType::YesNo,
		LOCTEXT(
			"DisableConfirm",
			"Disable Steam Subsystem Kit for this project and restart the editor?\n\n"
			"You can re-enable it later from Edit > Plugins."),
		LOCTEXT("DisableConfirmTitle", "Disable plugin and continue"));

	if (Confirm != EAppReturnType::Yes)
	{
		return FReply::Handled();
	}

	FText FailReason;
	if (!IProjectManager::Get().SetPluginEnabled(TEXT("SteamSubsystemKit"), false, FailReason))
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

void SSSKLicenseActivationWindow::OnLicenseStateChanged(ESSKLicenseState NewState)
{
	bVerifyInProgress = (NewState == ESSKLicenseState::Verifying);
	if (VerifyButton.IsValid())
	{
		VerifyButton->SetEnabled(!bVerifyInProgress);
	}

	RefreshStatus();

	if (NewState == ESSKLicenseState::Verified)
	{
		SaveCredentialsToSettings();

		FMessageDialog::Open(
			EAppMsgType::Ok,
			LOCTEXT(
				"VerifiedMsg",
				"License verified. The editor will restart so Steam Subsystem Kit can finish loading."),
			LOCTEXT("VerifiedTitle", "License verified"));

		CloseWindow(false);
		FUnrealEdMisc::Get().RestartEditor(true);
	}
}

void SSSKLicenseActivationWindow::OnOwnerWindowClosed(const TSharedRef<SWindow>&)
{
	if (LicenseStateHandle.IsValid())
	{
		FSSKLicenseManager::Get().OnLicenseStateChanged().Remove(LicenseStateHandle);
		LicenseStateHandle.Reset();
	}

	if (bHandledCloseAction)
	{
		return;
	}

	// User hit the window X â€” quit the editor.
	FPlatformMisc::RequestExit(false);
}

void SSSKLicenseActivationWindow::RefreshStatus()
{
	if (!StatusText.IsValid())
	{
		return;
	}

	const ESSKLicenseState State = FSSKLicenseManager::Get().GetLicenseState();
	const FString VerifyUrl = FSSKLicenseManager::Get().GetVerifyUrl();
	StatusText->SetText(FText::Format(
		LOCTEXT("StatusWithUrl", "{0}\nServer: {1}"),
		FSSKLicenseManager::Get().GetStatusText(),
		FText::FromString(VerifyUrl)));

	switch (State)
	{
	case ESSKLicenseState::Verified:
		StatusText->SetColorAndOpacity(FSlateColor(FLinearColor(0.35f, 0.85f, 0.45f)));
		break;
	case ESSKLicenseState::Verifying:
		StatusText->SetColorAndOpacity(FSlateColor(FLinearColor(0.75f, 0.85f, 1.f)));
		break;
	case ESSKLicenseState::NetworkError:
	case ESSKLicenseState::Invalid:
	case ESSKLicenseState::Expired:
		StatusText->SetColorAndOpacity(FSlateColor(FLinearColor(0.95f, 0.35f, 0.3f)));
		break;
	default:
		StatusText->SetColorAndOpacity(FSlateColor(FLinearColor(0.85f, 0.85f, 0.85f)));
		break;
	}
}

void SSSKLicenseActivationWindow::SaveCredentialsToSettings()
{
	if (!LicenseKeyBox.IsValid() || !PurchaseEmailBox.IsValid())
	{
		return;
	}

	FSSKLicenseManager::Get().SetCredentials(
		LicenseKeyBox->GetText().ToString().TrimStartAndEnd(),
		PurchaseEmailBox->GetText().ToString().TrimStartAndEnd());
	FSSKLicenseManager::Get().SaveCredentialsToDisk();
}

void SSSKLicenseActivationWindow::CloseWindow(bool bExitEditor)
{
	bHandledCloseAction = !bExitEditor;

	if (LicenseStateHandle.IsValid())
	{
		FSSKLicenseManager::Get().OnLicenseStateChanged().Remove(LicenseStateHandle);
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

