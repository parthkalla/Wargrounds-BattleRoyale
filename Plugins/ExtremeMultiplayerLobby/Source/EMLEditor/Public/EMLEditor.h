// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

DECLARE_LOG_CATEGORY_EXTERN(LogEMLEditor, Log, All);

class FEMLEditorModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

private:
	void RegisterMenuExtensions();
	void ConfigureWithSteam();
	void ConfigureWithEOS();
	TSharedRef<SWidget> GenerateMenuContent();
	
	// Configuration helper functions
	bool ConfigureDefaultEngineIniForSteam();
	bool ConfigureDefaultEngineIniForEOS();
	FString GetDefaultEngineIniPath();
};

