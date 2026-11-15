#pragma once

#include "CoreMinimal.h"

/**
 * Full-screen loading screen: shown by the movie player while a map loads, then kept as a viewport
 * overlay until textures, shaders and gameplay assets have finished streaming in.
 */
namespace BRLoadingScreen
{
	BATTLEROYALEFRAMEWORK_API void Startup();
	BATTLEROYALEFRAMEWORK_API void Shutdown();
	/** Seamless travel never broadcasts PreLoadMap, so call this when starting one to cover the transition. */
	BATTLEROYALEFRAMEWORK_API void ShowNow();
}
