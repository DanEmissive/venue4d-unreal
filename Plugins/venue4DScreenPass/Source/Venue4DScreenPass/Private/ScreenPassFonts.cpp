#include "ScreenPassFonts.h"
#include "Engine/Font.h"
#include "Engine/FontFace.h"
#include "Fonts/CompositeFont.h"
#include "Misc/Paths.h"
FString ScreenPassFonts::Normalize(const FString& Name){FString Out;for(const TCHAR C:Name)if(FChar::IsAlnum(C))Out.AppendChar(FChar::ToLower(C));return Out;}
const FTypefaceEntry* ScreenPassFonts::FindTypeface(const UFont* Font,const FString& PostScriptName){
 const FCompositeFont* Composite=Font?Font->GetCompositeFont():nullptr;const FString Wanted=Normalize(PostScriptName);
 if(!Composite||Wanted.IsEmpty())return nullptr;
 for(const FTypefaceEntry& Entry:Composite->DefaultTypeface.Fonts){
  const UObject* Face=Entry.Font.GetFontFaceAsset();
  const auto* Embedded=Cast<UFontFace>(Face);if(!Embedded)continue;
#if WITH_EDITORONLY_DATA
  // Validate embedded source bytes in editor. Cooked lazy/streamed faces load their .ufont on demand.
  if(!Embedded->GetFontFaceData()->HasData())continue;
#endif
  if(Normalize(Entry.Name.ToString())==Wanted)return &Entry;
  if(Face&&Normalize(Face->GetName())==Wanted)return &Entry;
  if(!Entry.Font.GetFontFilename().IsEmpty()&&Normalize(FPaths::GetBaseFilename(Entry.Font.GetFontFilename()))==Wanted)return &Entry;
#if WITH_EDITORONLY_DATA
  if(const auto* FontFace=Cast<UFontFace>(Face);FontFace&&!FontFace->SourceFilename.IsEmpty()&&Normalize(FPaths::GetBaseFilename(FontFace->SourceFilename))==Wanted)return &Entry;
#endif
 }
 return nullptr;
}
