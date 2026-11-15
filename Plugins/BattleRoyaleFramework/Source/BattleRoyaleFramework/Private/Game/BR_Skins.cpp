#include "Game/BR_Skins.h"

#include "Animations/BR_RetargetAnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "HAL/IConsoleManager.h"
#include "Misc/ConfigCacheIni.h"
#include "Retargeter/IKRetargeter.h"

static TAutoConsoleVariable<int32> CVarBRPlayerSkin(TEXT("BR.PlayerSkin"), 1, TEXT("Player character: 0 mannequin, 1 TwinBlast, 2 Echo, 3 Quinn, 4 Manny, 5 Soldier, 6 Carbide"));

namespace BRSkins
{
	struct FSkin
	{
		const TCHAR* Name;
		const TCHAR* Mesh;
		/** Empty when the mesh uses mannequin bone names and proportions, so it can simply follow the mannequin's pose. */
		const TCHAR* Retargeter;
		const TCHAR* Extra;
	};

	static const FSkin Skins[] = {
		{ TEXT("TWINBLAST"), TEXT("/Game/Characters/Paragon/Heroes/TwinBlast/Meshes/SKM_TwinBlast_ActionHero.SKM_TwinBlast_ActionHero"), TEXT("/Game/Characters/Paragon/Heroes/TwinBlast/Rigs/RTG_UEFN_to_TwinBlast.RTG_UEFN_to_TwinBlast"), nullptr },
		{ TEXT("ECHO"), TEXT("/Game/Characters/Echo/Meshes/SKM_Echo.SKM_Echo"), TEXT("/Game/Characters/Echo/Rigs/RTG_UEFN_to_Echo.RTG_UEFN_to_Echo"), TEXT("/Game/Characters/Echo/Meshes/SKM_Echo_Hair.SKM_Echo_Hair") },
		{ TEXT("QUINN"), TEXT("/Game/Characters/UE5_Mannequins/Meshes/SKM_Quinn.SKM_Quinn"), TEXT("/Game/Characters/UE5_Mannequins/Rigs/RTG_UEFN_to_UE5_Mannequin.RTG_UEFN_to_UE5_Mannequin"), nullptr },
		{ TEXT("MANNY"), TEXT("/Game/Characters/UE5_Mannequins/Meshes/SKM_Manny.SKM_Manny"), TEXT("/Game/Characters/UE5_Mannequins/Rigs/RTG_UEFN_to_UE5_Mannequin.RTG_UEFN_to_UE5_Mannequin"), nullptr },
		{ TEXT("SOLDIER"), TEXT("/Game/Characters/Player/Male/Medium/Bodies/M_Med_Soldier_04/Meshes/SK_M_Med_Soldier_04.SK_M_Med_Soldier_04"), nullptr, TEXT("/Game/Characters/Player/Male/Medium/Heads/M_MED_HIS_Diego_Head_01/Meshes/M_MED_HIS_Diego_Head_01.M_MED_HIS_Diego_Head_01") },
		{ TEXT("CARBIDE"), TEXT("/Game/Characters/Player/Male/Medium/Bodies/M_MED_Carbide_01/Meshes/SK_M_MED_Carbide_Body_Export.SK_M_MED_Carbide_Body_Export"), nullptr, TEXT("/Game/Characters/Player/Male/Medium/Heads/M_MED_CAU_Jonesy_Head_01/Meshes/M_MED_CAU_Jonesy_Head_01.M_MED_CAU_Jonesy_Head_01") },
	};

	static const TCHAR* Section = TEXT("BattleRoyale.Lobby");

	static float RefBoneZ(const USkeletalMesh* Mesh, FName Bone)
	{
		const FReferenceSkeleton& Ref = Mesh->GetRefSkeleton();
		FTransform T = FTransform::Identity;
		for (int32 i = Ref.FindBoneIndex(Bone); i != INDEX_NONE; i = Ref.GetParentIndex(i))
		{
			T = T * Ref.GetRefBonePose()[i];
		}
		return static_cast<float>(T.GetLocation().Z);
	}

	int32 Num()
	{
		return UE_ARRAY_COUNT(Skins) + 1;
	}

	FString DisplayName(int32 Index)
	{
		return Index > 0 && Index < Num() ? FString(Skins[Index - 1].Name) : FString(TEXT("RECRUIT"));
	}

	void Apply(AActor* Owner, USkeletalMeshComponent* Body, int32 Index, TObjectPtr<USkeletalMeshComponent>& Mesh, TObjectPtr<USkeletalMeshComponent>& Extra)
	{
		if (!Owner || !Body)
		{
			return;
		}
		for (USkeletalMeshComponent* Old : { Extra.Get(), Mesh.Get() })
		{
			if (Old)
			{
				Old->DestroyComponent();
			}
		}
		Mesh = nullptr;
		Extra = nullptr;
		const FSkin* Skin = Index > 0 && Index < Num() ? &Skins[Index - 1] : nullptr;
		USkeletalMesh* SkinAsset = Skin ? LoadObject<USkeletalMesh>(nullptr, Skin->Mesh) : nullptr;
		if (SkinAsset && Body->GetSkeletalMeshAsset())
		{
			Mesh = NewObject<USkeletalMeshComponent>(Owner);
			Mesh->SetSkeletalMesh(SkinAsset);
			Mesh->SetupAttachment(Body);
			Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Mesh->SetGenerateOverlapEvents(false);
			Mesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
			Mesh->AddTickPrerequisiteComponent(Body);
			if (Skin->Retargeter)
			{
				// Matching head heights keeps held guns and worn gear in the hands and on the head.
				const float SkinHead = RefBoneZ(SkinAsset, TEXT("head"));
				const float BodyHead = RefBoneZ(Body->GetSkeletalMeshAsset(), TEXT("head"));
				Mesh->SetRelativeScale3D(FVector(SkinHead > 50.f && BodyHead > 50.f ? BodyHead / SkinHead : 1.f));
				UBR_RetargetAnimInstance::PendingRetargeter = TSoftObjectPtr<UIKRetargeter>(FSoftObjectPath(Skin->Retargeter));
				Mesh->SetAnimInstanceClass(UBR_RetargetAnimInstance::StaticClass());
			}
			else
			{
				Mesh->SetLeaderPoseComponent(Body);
			}
			Mesh->RegisterComponent();
			if (USkeletalMesh* ExtraMesh = Skin->Extra ? LoadObject<USkeletalMesh>(nullptr, Skin->Extra) : nullptr)
			{
				Extra = NewObject<USkeletalMeshComponent>(Owner);
				Extra->SetSkeletalMesh(ExtraMesh);
				Extra->SetupAttachment(Mesh);
				Extra->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
				Extra->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				Extra->SetLeaderPoseComponent(Skin->Retargeter ? Mesh.Get() : Body);
				Extra->RegisterComponent();
			}
		}
		const bool bShowSkin = Mesh != nullptr;
		if (bShowSkin)
		{
			// The mannequin must keep posing (weapons and gear hang off its bones), so it is only kept out of the image.
			Body->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
		}
		Body->SetRenderInMainPass(!bShowSkin);
		Body->SetRenderInDepthPass(!bShowSkin);
		Body->SetCastShadow(!bShowSkin);
	}

	int32 GetPlayerSkin()
	{
		const int32 Index = CVarBRPlayerSkin.GetValueOnGameThread();
		return Index >= 0 && Index < Num() ? Index : 0;
	}

	void SetPlayerSkin(int32 Index)
	{
		Index = ((Index % Num()) + Num()) % Num();
		CVarBRPlayerSkin->Set(Index, ECVF_SetByConsole);
		GConfig->SetInt(Section, TEXT("Skin"), Index, GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}

	void LoadSavedPlayerSkin()
	{
		int32 Index = 0;
		if (GConfig->GetInt(Section, TEXT("Skin"), Index, GGameUserSettingsIni) && Index >= 0 && Index < Num())
		{
			CVarBRPlayerSkin->Set(Index, ECVF_SetByConsole);
		}
	}
}
