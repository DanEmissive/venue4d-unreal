#include "ScreenPassAssetEditingLibrary.h"
#include "ScreenPassAsset.h"
bool UScreenPassAssetEditingLibrary::CopyPresentationOverrides(UScreenPassAsset* Source,UScreenPassAsset* Destination){
 if(!Source||!Destination)return false;
 const auto From=Source->GetDocument(),To=Destination->GetDocument();if(!From||!To)return false;
 TMap<FString,FString> Names,Ids;TSet<FString> SourceNames;
 for(const auto& Layer:To->Layers){if(Names.Contains(Layer.Name))return false;Names.Add(Layer.Name,Layer.Id);}
 for(const auto& Layer:From->Layers){if(SourceNames.Contains(Layer.Name))return false;SourceNames.Add(Layer.Name);if(const auto* Id=Names.Find(Layer.Name))Ids.Add(Layer.Id,*Id);}
 Destination->Modify();Destination->Fonts=Source->Fonts;
 auto Copy=[&](const auto& Input,auto& Output){for(const auto& Entry:Input)if(const auto* Id=Ids.Find(Entry.Key))Output.Add(*Id,Entry.Value);};
 Copy(Source->LayerText,Destination->LayerText);Copy(Source->LayerColors,Destination->LayerColors);Copy(Source->LayerOffsets,Destination->LayerOffsets);
 Copy(Source->LayerFonts,Destination->LayerFonts);Copy(Source->LayerTextFit,Destination->LayerTextFit);Copy(Source->LayerImages,Destination->LayerImages);Copy(Source->LayerImageFit,Destination->LayerImageFit);
 Destination->MarkPackageDirty();return true;
}
