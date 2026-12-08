#include "ScreenPassActor.h"
#include "ScreenPassAsset.h"
#include "ScreenPassDataProvider.h"
#include "ScreenPassRuntimeSettings.h"
#include "ScreenPassImageSource.h"
#include "ScreenPassImageCache.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"

void AScreenPassActor::UpdateOutput(){RefreshBindings();UpdateGradedOutput();}

bool AScreenPassActor::RefreshBindings(){
 auto D=Overlay?Overlay->GetDocument():nullptr;
 const bool Live=GetWorld()&&GetWorld()->IsGameWorld();
 if(!D||(!Live&&!PreviewData)){if(DataOverlay||!HiddenBoundLayers.IsEmpty()||!BoundImageFallbacks.IsEmpty())++BindingRevision;ResolvedData=FScreenPassContent();DataOverlay=nullptr;HiddenBoundLayers.Reset();BoundImageFallbacks.Reset();BindingIssues.Reset();return true;}
 const auto* Settings=GetDefault<UScreenPassRuntimeSettings>();
 UObject* Provider=DataProvider;
 if(!Provider){if(!DefaultDataProvider){auto* Class=Settings->DataProviderClass.LoadSynchronous();if(Class&&Class->ImplementsInterface(UScreenPassDataProvider::StaticClass()))DefaultDataProvider=NewObject<UObject>(this,Class);}Provider=DefaultDataProvider;}
 const bool HasProvider=Provider&&Provider->GetClass()->ImplementsInterface(UScreenPassDataProvider::StaticClass());
 if(!BindingColors)BindingColors=Settings->TeamColors.LoadSynchronous();
 auto* MPC=GetWorld()&&BindingColors?GetWorld()->GetParameterCollectionInstance(BindingColors):nullptr;
 FScreenPassContent Next;TSet<FString> Hidden;TMap<FString,TObjectPtr<UTexture2D>> Fallbacks;TArray<FString> Issues;
 auto Issue=[&](const FScreenPassLayer& L,const FString& Path,const FString& Why){Issues.Add(L.Name+TEXT(" | ")+Path+TEXT(": ")+Why);};
 auto EffectivePath=[&](const FScreenPassLayer& L){FString P=L.DataPath;const auto& AssetMap=L.IsText?Overlay->TextBindings:Overlay->ImageBindings;const auto& ActorMap=L.IsText?TextBindingOverrides:ImageBindingOverrides;if(const auto* V=AssetMap.Find(L.Id))P=*V;if(const auto* V=ActorMap.Find(L.Id))P=*V;return P;};
 TMap<FString,FString> SharedPaths;TSet<FString> ConflictingGroups;
 for(const auto& L:D->Layers)if(!L.ImageBinding.IsEmpty()){const FString P=EffectivePath(L);if(!P.IsEmpty()){if(const auto* Old=SharedPaths.Find(L.ImageBinding);Old&&*Old!=P)ConflictingGroups.Add(L.ImageBinding);else SharedPaths.Add(L.ImageBinding,P);}}
 for(const auto& L:D->Layers){
  FString Path=L.DataPath;
  const auto& AssetPaths=L.IsText?Overlay->TextBindings:Overlay->ImageBindings;
  const auto& InstancePaths=L.IsText?TextBindingOverrides:ImageBindingOverrides;
  if(const auto* P=AssetPaths.Find(L.Id))Path=*P;if(const auto* P=InstancePaths.Find(L.Id))Path=*P;
  if(!Path.IsEmpty()&&(L.IsText||L.IsImage)){
   if(ConflictingGroups.Contains(L.ImageBinding)){Issue(L,Path,TEXT("Conflicting paths use the same shared logo; select one source for the group."));if(Live)Hidden.Add(L.Id);}
   else if(!HasProvider)Issue(L,Path,TEXT("No data provider configured; authored value retained."));
   else if(L.IsText){
    FString Value;if(!IScreenPassDataProvider::Execute_ResolveText(Provider,this,Path,Value))Issue(L,Path,TEXT("Text unavailable; authored value retained."));
    else{bool Valid=Value.Len()<=512;for(TCHAR C:Value)Valid&=C>=32&&C<=126;
     if(Valid)Next.Text.Add(L.Id,Value);else Issue(L,Path,TEXT("Text exceeds supported single-line ASCII profile."));}
   }else{
    UTexture2D* Value=nullptr;
    if(!IScreenPassDataProvider::Execute_ResolveImage(Provider,this,Path,Value)||!Value){Issue(L,Path,TEXT("Image unavailable."));if(Live)Hidden.Add(L.Id);}
    else if(L.ImageBinding.IsEmpty())Next.Images.Add(L.Id,Value);
    else{
     // Plain-image fallback is explicit: never keep the previous team's prepared source.
     FString Status;auto* Cache=GEngine?GEngine->GetEngineSubsystem<UScreenPassImageCache>():nullptr;
     auto* Prepared=Cache?Cache->Request(Value,Status):nullptr;
     FString Error;
     if(Prepared&&Overlay->ValidateImageSource(L.ImageBinding,Prepared,Error))Next.SharedImages.Add(L.ImageBinding,Prepared);
     else{Fallbacks.Add(L.ImageBinding,Value);Issue(L,Path,Error.IsEmpty()?Status:Error);}
    }
   }
  }
  FName Parameter(*L.ColorParameter);if(const auto* P=Overlay->ColorBindings.Find(L.Id))Parameter=*P;if(const auto* P=ColorBindingOverrides.Find(L.Id))Parameter=*P;
  if(!Parameter.IsNone()){
   FLinearColor Linear;
   if(MPC&&MPC->GetVectorParameterValue(Parameter,Linear)){
    const FColor C=Linear.ToFColorSRGB();Next.Colors.Add(L.Id,FLinearColor(C.R/255.f,C.G/255.f,C.B/255.f,Linear.A));
   }else Issue(L,Parameter.ToString(),TEXT("Color parameter unavailable; authored value retained."));
  }
 }
 // A missing shared source must hide all its representations, including dependent matte artwork.
 TSet<FString> MissingGroups;for(const auto& L:D->Layers)if(Hidden.Contains(L.Id)&&!L.ImageBinding.IsEmpty())MissingGroups.Add(L.ImageBinding);
 for(const auto& L:D->Layers)if(MissingGroups.Contains(L.ImageBinding))Hidden.Add(L.Id);
 for(const auto& L:D->Layers)if(Hidden.Contains(L.Id)){
  if(ImageOverrides.FindRef(L.Id)||ImageOverrides.FindRef(L.Name)||SharedImageOverrides.FindRef(L.ImageBinding))Hidden.Remove(L.Id);
 }
 for(const auto& L:D->Layers)if(Hidden.Contains(L.MatteId))Hidden.Add(L.Id);
 for(const FString& I:Issues)if(!BindingIssues.Contains(I))UE_LOG(LogTemp,Warning,TEXT("ScreenPass %s: %s"),*GetName(),*I);
 const bool Changed=DataOverlay!=Overlay||!ResolvedData.Text.OrderIndependentCompareEqual(Next.Text)||!ResolvedData.Colors.OrderIndependentCompareEqual(Next.Colors)||!ResolvedData.Images.OrderIndependentCompareEqual(Next.Images)||!ResolvedData.SharedImages.OrderIndependentCompareEqual(Next.SharedImages)||!BoundImageFallbacks.OrderIndependentCompareEqual(Fallbacks)||HiddenBoundLayers.Difference(Hidden).Num()!=0||Hidden.Difference(HiddenBoundLayers).Num()!=0;
 if(Changed){ResolvedData=MoveTemp(Next);DataOverlay=Overlay;HiddenBoundLayers=MoveTemp(Hidden);BoundImageFallbacks=MoveTemp(Fallbacks);++BindingRevision;}
 BindingIssues=MoveTemp(Issues);return BindingIssues.IsEmpty();
}
