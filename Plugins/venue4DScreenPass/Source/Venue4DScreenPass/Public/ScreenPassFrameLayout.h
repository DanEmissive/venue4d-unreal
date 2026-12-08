#pragma once
#include "CoreMinimal.h"
#include "Layout/SlateRect.h"
// Shared mapping for editor preview, runtime, and guide geometry. All inputs are local Slate units.
struct VENUE4DSCREENPASS_API FScreenPassFrameLayout {
 FSlateRect Frame,Content,TitleSafe;
 FVector2D Offset=FVector2D::ZeroVector;
 double Scale=1;
 static FScreenPassFrameLayout Make(const FSlateRect& Frame,FVector2D Source,FVector2D Safe,bool Cover);
};
