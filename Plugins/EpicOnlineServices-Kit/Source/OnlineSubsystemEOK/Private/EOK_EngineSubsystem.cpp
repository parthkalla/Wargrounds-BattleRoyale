// Copyright (c) 2026 Asrock Studios. All Rights Reserved.


#include "EOK_EngineSubsystem.h"

#include "Online.h"
#include "OnlineSubsystemModule.h"
#include "OnlineSubsystem.h"
#include "Interfaces/OnlineIdentityInterface.h"

#if WITH_EDITOR
	#include "Editor.h"
#endif

void UEOK_EngineSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
#if WITH_EDITOR
	FEditorDelegates::BeginPIE.AddUObject( this, &UEOK_EngineSubsystem::BeginPIE );
	Super::Initialize(Collection);
#endif
	
}

void UEOK_EngineSubsystem::BeginPIE(const bool bIsSimulating)
{
#if WITH_EDITOR
	static const FName OnlineSubsystemModuleName = TEXT("OnlineSubsystem");
	FOnlineSubsystemModule& OSSModule = FModuleManager::GetModuleChecked<FOnlineSubsystemModule>(OnlineSubsystemModuleName);
	OSSModule.ReloadDefaultSubsystem();
#endif
}
