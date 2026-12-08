#include "ScreenPassActor.h"
#include "ScreenPassAsset.h"
#include "ScreenPassImageSource.h"
UScreenPassImageSource* AScreenPassActor::ResolveSharedImage(const FString& Binding) const {
 if(!Overlay)return nullptr;
 auto* Source=SharedImageOverrides.FindRef(Binding).Get();if(Source&&Source->IsReady())return Source;
 Source=DataOverlay==Overlay?ResolvedData.SharedImages.FindRef(Binding).Get():nullptr;if(Source&&Source->IsReady())return Source;
 Source=Overlay->ImageSourceOverrides.FindRef(Binding).Get();if(Source&&Source->IsReady())return Source;
 Source=Overlay->ImportedImageSources.FindRef(Binding).Get();return Source&&Source->IsReady()?Source:nullptr;
}
bool AScreenPassActor::SetSharedImage(FString Binding,UScreenPassImageSource* Source){
 auto D=Overlay?Overlay->GetDocument():nullptr;if(!D||!D->Layers.ContainsByPredicate([&](const auto& L){return L.ImageBinding==Binding;}))return false;
 FString Error;if(Source&&!Overlay->ValidateImageSource(Binding,Source,Error))return false;
 Modify();if(Source)SharedImageOverrides.Add(Binding,Source);else SharedImageOverrides.Remove(Binding);return true;
}

bool UScreenPassAsset::ValidateImageSource(const FString& Binding,const UScreenPassImageSource* Source,FString& Error) const {
 auto D=GetDocument();auto* Authored=ImportedImageSources.FindRef(Binding).Get();
 if(!D||!Source||!Source->IsReady()||!Authored){Error=TEXT("Unknown binding or image preparation incomplete.");return false;}
 const FVector2D Target(Authored->AlphaMax-Authored->AlphaMin),Visible(Source->AlphaMax-Source->AlphaMin);
 if(Visible.X<=0||Visible.Y<=0){Error=TEXT("Prepared image has no visible alpha.");return false;}
 const double Registration=FMath::Min(Target.X/Visible.X,Target.Y/Visible.Y);
 for(const auto& L:D->Layers)if(L.ImageBinding==Binding&&L.ImageMode==TEXT("outline")){
  double Minimum=DBL_MAX;for(auto S:L.Scale)Minimum=FMath::Min(Minimum,S.X);
  if(L.Curves.Num()==9)for(auto Ref:L.Curves[5].Checks)Minimum=FMath::Min(Minimum,Ref.Y);
  if(Minimum<=0||L.OutlineWidth/(Registration*Minimum/100.)>126){Error=L.Name+TEXT(": replacement would exceed outline padding at the authored scale.");return false;}
 }
 Error.Reset();return true;
}
