#include "Framework/MTPSCombatGameModeBase.h"

#include "Framework/MTPSCombatGameStateBase.h"
#include "Framework/MTPSCombatPlayerControllerBase.h"
#include "Teams/MTPSCombatPlayerStateBase.h"

AMTPSCombatGameModeBase::AMTPSCombatGameModeBase()
{
	GameStateClass = AMTPSCombatGameStateBase::StaticClass();
	PlayerControllerClass = AMTPSCombatPlayerControllerBase::StaticClass();
	PlayerStateClass = AMTPSCombatPlayerStateBase::StaticClass();
}
