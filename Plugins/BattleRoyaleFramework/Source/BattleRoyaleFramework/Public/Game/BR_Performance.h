#pragma once

#include "CoreMinimal.h"

class UWorld;

namespace BRPerf
{
	/** Client only: first-run hardware benchmark -> scalability, plus draw-distance culling for small props. */
	BATTLEROYALEFRAMEWORK_API void ApplyClientPerf(UWorld* World);

	/** Streams gun, item and throwable assets in the background so first use does not hitch. */
	BATTLEROYALEFRAMEWORK_API void PreloadGameplayAssets();

	/** 0..1 progress of PreloadGameplayAssets (1 when not started or finished). */
	BATTLEROYALEFRAMEWORK_API float GetPreloadProgress();
}
