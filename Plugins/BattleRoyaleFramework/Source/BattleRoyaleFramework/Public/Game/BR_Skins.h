#pragma once

#include "CoreMinimal.h"

class AActor;
class USkeletalMeshComponent;

/**
 * Character skins worn over the gameplay mannequin. Index 0 is the bare mannequin; the rest are separate meshes
 * that follow the mannequin's pose (retargeted when their skeleton differs).
 */
namespace BRSkins
{
	BATTLEROYALEFRAMEWORK_API int32 Num();
	BATTLEROYALEFRAMEWORK_API FString DisplayName(int32 Index);

	/** Replaces Mesh/Extra on Owner with the given skin, attached to Body, and hides Body from the image when a skin is shown. */
	BATTLEROYALEFRAMEWORK_API void Apply(AActor* Owner, USkeletalMeshComponent* Body, int32 Index,
		TObjectPtr<USkeletalMeshComponent>& Mesh, TObjectPtr<USkeletalMeshComponent>& Extra);

	/** Skin chosen in the lobby; kept in the BR.PlayerSkin console variable and saved to GameUserSettings.ini. */
	BATTLEROYALEFRAMEWORK_API int32 GetPlayerSkin();
	BATTLEROYALEFRAMEWORK_API void SetPlayerSkin(int32 Index);
	BATTLEROYALEFRAMEWORK_API void LoadSavedPlayerSkin();
}
