// Copyright (c) 2025 Asrock Studios. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameFramework/Character.h"
#include "Animation/AnimMontage.h"
#include "EML_CharacterConfig.generated.h"

USTRUCT(BlueprintType)
struct FEML_AvailableCharacterConfig
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Extreme Multiplayer Lobby|Character Config")
	FString CharacterName;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Extreme Multiplayer Lobby|Character Config")
	TSubclassOf<ACharacter> CharacterClass;

	FEML_AvailableCharacterConfig()
		: CharacterClass(nullptr)
	{
	}
};

USTRUCT(BlueprintType)
struct FEML_AvailableEmoteConfig
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Extreme Multiplayer Lobby|Character Config")
	FString EmoteName;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Extreme Multiplayer Lobby|Character Config")
	UAnimMontage* EmoteMontage;

	FEML_AvailableEmoteConfig()
		: EmoteMontage(nullptr)
	{
	}
};


UCLASS()
class EXTREMEMULTIPLAYERLOBBY_API UEML_CharacterConfig : public UDataAsset
{
	GENERATED_BODY()

public:

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Extreme Multiplayer Lobby|Character Config")
	TArray<FEML_AvailableCharacterConfig> AvailableCharacters;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Extreme Multiplayer Lobby|Character Config")
	TArray<FEML_AvailableEmoteConfig> AvailableEmotes;
};

