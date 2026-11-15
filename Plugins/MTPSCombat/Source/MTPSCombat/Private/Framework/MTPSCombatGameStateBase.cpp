#include "Framework/MTPSCombatGameStateBase.h"

#include "Components/MTPSCombatMatchComponent.h"
#include "Components/MTPSCombatScoringComponent.h"

AMTPSCombatGameStateBase::AMTPSCombatGameStateBase()
{
	// Match/timer UI reads replicated components; keep GameState net cadence reasonable for clients.
	SetNetUpdateFrequency(10.0f);
	SetMinNetUpdateFrequency(5.0f);

	ScoringComponent = CreateDefaultSubobject<UMTPSCombatScoringComponent>(TEXT("MTPSCombatScoring"));
	MatchComponent = CreateDefaultSubobject<UMTPSCombatMatchComponent>(TEXT("MTPSCombatMatch"));
}
