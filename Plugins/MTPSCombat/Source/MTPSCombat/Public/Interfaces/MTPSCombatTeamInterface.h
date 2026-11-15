#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "MTPSCombatTeamInterface.generated.h"

UINTERFACE(BlueprintType)
class MTPSCOMBAT_API UMTPSCombatTeamInterface : public UInterface
{
	GENERATED_BODY()
};

class MTPSCOMBAT_API IMTPSCombatTeamInterface
{
	GENERATED_BODY()

public:
	/** Team identifier used by scoring/win conditions. 0 = "No Team" by convention. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "MTPSCombat|Team")
	uint8 GetMTPSCombatTeamId() const;
};

