#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "BRI_TeamMember.generated.h"

UINTERFACE(MinimalAPI, Blueprintable)
class UBRI_TeamMember : public UInterface
{
	GENERATED_BODY()
};

class BATTLEROYALEFRAMEWORK_API IBRI_TeamMember
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "BattleRoyale|Interfaces")
	int32 GetBRTeamId() const;
};
