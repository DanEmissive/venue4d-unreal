#pragma once
#include "CoreMinimal.h"
class UFont;
struct FTypefaceEntry;
// After Effects exports the PostScript name of the face each text layer uses ("ProgramNarOT-Black"). An Unreal Font
// asset may hold a whole family, so text and strokes draw the typeface whose font face asset or font file carries
// that name. Comparison ignores case and punctuation: "BarlowCondensed-Black" matches BarlowCondensed_Black.
namespace ScreenPassFonts {
 VENUE4DSCREENPASS_API FString Normalize(const FString& Name);
 VENUE4DSCREENPASS_API const FTypefaceEntry* FindTypeface(const UFont* Font,const FString& PostScriptName);
}
