#pragma once
#include "CoreMinimal.h"
class UScreenPassClipSection;
class UScreenPassAsset;
// One validated transaction for both context-menu actions. No actor defaults are changed.
bool EditOverlayClip(UScreenPassClipSection& Clip,UScreenPassAsset* Asset,bool FitDuration,FString& Error);
