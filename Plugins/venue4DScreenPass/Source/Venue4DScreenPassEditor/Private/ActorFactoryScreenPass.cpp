#include "ActorFactoryScreenPass.h"
#include "ScreenPassActor.h"
#include "ScreenPassAsset.h"
UActorFactoryScreenPass::UActorFactoryScreenPass(){DisplayName=NSLOCTEXT("Venue4DScreenPass","ActorFactory","venue4D ScreenPass");NewActorClass=AScreenPassActor::StaticClass();}
bool UActorFactoryScreenPass::CanCreateActorFrom(const FAssetData& AssetData,FText& OutErrorMsg){
 if(AssetData.IsValid()&&AssetData.IsInstanceOf(UScreenPassAsset::StaticClass()))return true;
 OutErrorMsg=NSLOCTEXT("Venue4DScreenPass","ActorFactoryNoAsset","A ScreenPass asset is required.");return false;
}
void UActorFactoryScreenPass::PostSpawnActor(UObject* Asset,AActor* NewActor){
 Super::PostSpawnActor(Asset,NewActor);
 auto* Actor=Cast<AScreenPassActor>(NewActor);auto* Overlay=Cast<UScreenPassAsset>(Asset);if(!Actor||!Overlay)return;
 Actor->Overlay=Overlay;Actor->ShowFrameGuides=true;Actor->SetActorLabel(Overlay->GetName());
}
UObject* UActorFactoryScreenPass::GetAssetFromActorInstance(AActor* ActorInstance){auto* Actor=Cast<AScreenPassActor>(ActorInstance);return Actor?Actor->Overlay.Get():nullptr;}
