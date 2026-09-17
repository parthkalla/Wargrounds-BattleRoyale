#include "Framework/MTPSCombatPlayerControllerBase.h"

#include "Components/MTPSCombatRespawnFeedbackComponent.h"
#include "Components/MTPSCombatUIBindingComponent.h"

AMTPSCombatPlayerControllerBase::AMTPSCombatPlayerControllerBase()
{
	UIBindingComponent = CreateDefaultSubobject<UMTPSCombatUIBindingComponent>(TEXT("MTPSCombatUIBinding"));
	RespawnFeedbackComponent = CreateDefaultSubobject<UMTPSCombatRespawnFeedbackComponent>(TEXT("MTPSCombatRespawnFeedback"));
}
