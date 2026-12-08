#include "ScreenPassContent.h"
#include "ScreenPassActor.h"
#include "ScreenPassAsset.h"
#include "ScreenPassImageSource.h"
#include "Engine/Texture2D.h"
#include "Engine/Font.h"
bool AScreenPassActor::ValidateContent(const FScreenPassContent& Content,FString& Error) const{
 Error.Reset();auto D=Overlay?Overlay->GetDocument():nullptr;if(!D){Error=TEXT("Assign a valid overlay first.");return false;}
 auto Layer=[&](const FString& Key)->const FScreenPassLayer*{const FScreenPassLayer* Found=nullptr;for(auto& L:D->Layers)if(L.Id==Key)return &L;for(auto& L:D->Layers)if(L.Name==Key){if(Found)return nullptr;Found=&L;}return Found;};
 for(auto& P:Content.Text){auto* L=Layer(P.Key);if(!L||!L->IsText||P.Value.Len()>512){Error=TEXT("Unknown/ambiguous text field or text exceeds 512 characters: ")+P.Key;return false;}for(auto C:P.Value)if(C<32||C>126){Error=TEXT("Text currently requires single-line ASCII: ")+P.Key;return false;}}
 for(auto& P:Content.Colors){auto* L=Layer(P.Key);if(!L||!FMath::IsFinite(P.Value.R)||!FMath::IsFinite(P.Value.G)||!FMath::IsFinite(P.Value.B)||!FMath::IsFinite(P.Value.A)){Error=TEXT("Invalid color field: ")+P.Key;return false;}}
 for(auto& P:Content.Fonts){auto* L=Layer(P.Key);if(!L||!L->IsText||!P.Value||!P.Value->GetCompositeFont()){Error=TEXT("Invalid font field: ")+P.Key;return false;}}
 for(auto& P:Content.Images){auto* L=Layer(P.Key);if(!L||!L->IsImage||!L->ImageBinding.IsEmpty()||!P.Value||P.Value->GetSizeX()<=0||P.Value->GetSizeY()<=0){Error=TEXT("Invalid unbound image field: ")+P.Key;return false;}}
 for(auto& P:Content.SharedImages){if(!P.Value){Error=TEXT("Missing shared image: ")+P.Key;return false;}if(!Overlay->ValidateImageSource(P.Key,P.Value,Error))return false;}
 return true;
}
bool AScreenPassActor::ApplyContent(const FScreenPassContent& Content,FString& Error){
 if(!ValidateContent(Content,Error))return false;
 // Commit all fields together only after every resource and value passes validation.
 Modify();TextOverrides=Content.Text;ColorOverrides=Content.Colors;FontOverrides=Content.Fonts;ImageOverrides=Content.Images;SharedImageOverrides=Content.SharedImages;++ContentRevision;RefreshBindings();return true;
}
FLinearColor AScreenPassActor::ResolveLayerColor(const FString& Id,const FString& Name,FLinearColor Fallback) const{
 if(auto* C=ColorOverrides.Find(Name))return *C;if(auto* C=ColorOverrides.Find(Id))return *C;
 if(DataOverlay==Overlay)if(auto* C=ResolvedData.Colors.Find(Id))return *C;
 if(Overlay)if(auto* C=Overlay->LayerColors.Find(Id))return *C;return Fallback;
}

FString AScreenPassActor::ResolveLayerText(const FString& Id,const FString& Name,const FString& Fallback) const{
 const FString* Value=TextOverrides.Find(Name);
 if(!Value)Value=TextOverrides.Find(Id);
 if(!Value&&DataOverlay==Overlay)Value=ResolvedData.Text.Find(Id);
 if(!Value&&Overlay)Value=Overlay->LayerText.Find(Id);
 const FString& Text=Value?*Value:Fallback;
 return ForceUppercase?Text.ToUpper():Text;
}
