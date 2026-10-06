// Copyright (c) 2026 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/EngineSubsystem.h"
#include "EOK_EngineSubsystem.generated.h"

/**
 * 
 */
UCLASS()
class OnlineSubsystemEOK_API UEOK_EngineSubsystem : public UEngineSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize( FSubsystemCollectionBase& Collection ) override;

	void BeginPIE( const bool bIsSimulating );
	
};
