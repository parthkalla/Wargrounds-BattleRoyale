#include "Blueprint/BR_UILibrary.h"

FText UBR_UILibrary::FormatTimer(float SecondsRemaining)
{
	const int32 Total = FMath::Max(0, FMath::FloorToInt(SecondsRemaining));
	const int32 Minutes = Total / 60;
	const int32 Seconds = Total % 60;
	return FText::FromString(FString::Printf(TEXT("%02d:%02d"), Minutes, Seconds));
}

FText UBR_UILibrary::FormatPlacement(int32 Placement)
{
	return FText::FromString(FString::Printf(TEXT("#%d"), Placement));
}
