#include "ScreenPassTextureActor.h"
#include "ScreenPassAsset.h"
#include "ScreenPassMaterialPreparation.h"
#include "SScreenPass.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Slate/WidgetRenderer.h"
#include "Framework/Application/SlateApplication.h"
#include "RenderDeferredCleanup.h"
#include "RHI.h"
#include "UObject/ObjectSaveContext.h"
AScreenPassTextureActor::AScreenPassTextureActor(){PrimaryActorTick.TickGroup=TG_PostUpdateWork;}
void AScreenPassTextureActor::UpdateOutput(){Super::UpdateOutput();DrawTexture(false);}
void AScreenPassTextureActor::RefreshTexture(){RefreshBindings();DrawTexture(true);}
void AScreenPassTextureActor::DrawTexture(bool Force){
 if(IsTemplate()||!FSlateApplication::IsInitialized()||GUsingNullRHI)return;
 if(!Force&&LastFrame==GFrameCounter&&LastTime==Time&&LastVisible==Visible&&LastOverlay==Overlay&&LastBindingRevision==BindingRevision&&LastForceUppercase==ForceUppercase)return;

 const FIntPoint Size(FMath::Clamp(Resolution.X,64,4096),FMath::Clamp(Resolution.Y,64,4096));
 auto* Desired=RenderTarget.Get();
 if(!Desired){if(!OutputTexture||OutputTexture->GetOuter()!=this)OutputTexture=NewObject<UTextureRenderTarget2D>(this,NAME_None,RF_Transient);Desired=OutputTexture;}
 OutputTexture=Desired;Desired->ClearColor=FLinearColor::Transparent;
 if(Desired->SizeX!=Size.X||Desired->SizeY!=Size.Y||Desired->GetFormat()!=PF_B8G8R8A8){
  Desired->ClearColor=FLinearColor::Transparent;Desired->Filter=TF_Bilinear;Desired->AddressX=TA_Clamp;Desired->AddressY=TA_Clamp;
  Desired->InitCustomFormat(Size.X,Size.Y,PF_B8G8R8A8,true);Desired->UpdateResourceImmediate(true);
 }
 if(!TextureRenderer){TextureRenderer=new FWidgetRenderer(false,true);TextureRenderer->SetApplyColorDeficiencyCorrection(false);}
 if(!TextureWidget)TextureWidget=SNew(SScreenPass).Actor(this);
 TextureRenderer->DrawWidget(Desired,TextureWidget.ToSharedRef(),FVector2D(Size),0.f);
 ApplyTargetTexture();LastBindingRevision=BindingRevision;LastForceUppercase=ForceUppercase;
 LastFrame=GFrameCounter;LastTime=Time;LastVisible=Visible;LastOverlay=Overlay;
}
void AScreenPassTextureActor::BeginDestroy(){
 TextureWidget.Reset();if(TextureRenderer){BeginCleanup(TextureRenderer);TextureRenderer=nullptr;}Super::BeginDestroy();
}
void AScreenPassTextureActor::Destroyed(){RestoreMaterials();Super::Destroyed();}
#if WITH_EDITOR
void AScreenPassTextureActor::PreSaveFromRoot(FObjectPreSaveRootContext Context){RestoreMaterials();Super::PreSaveFromRoot(Context);}
void AScreenPassTextureActor::PostSaveFromRoot(FObjectPostSaveRootContext Context){Super::PostSaveFromRoot(Context);LastLevelCount=-1;}
void AScreenPassTextureActor::PostEditChangeProperty(FPropertyChangedEvent& Event){Super::PostEditChangeProperty(Event);RebindMaterials();RefreshTexture();}
#endif

#include "Components/MeshComponent.h"
#include "Materials/MaterialInstance.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/World.h"
#include "UObject/UObjectIterator.h"
void AScreenPassTextureActor::RestoreMaterials(){
 for(auto& Entry:AppliedTargets)if(auto* Component=Entry.Component.Get())if(Component->GetMaterial(Entry.Slot)==Entry.Dynamic)Component->SetMaterial(Entry.Slot,Entry.Original);
 AppliedTargets.Reset();
}
void AScreenPassTextureActor::RebindMaterials(){
 RestoreMaterials();TargetIssues.Reset();TargetSignature=0;LastLevelCount=GetWorld()?GetWorld()->GetNumLevels():0;
 for(const auto& Target:MaterialTargets){
  TargetSignature=HashCombine(TargetSignature,HashCombine(GetTypeHash(Target.Material.ToSoftObjectPath()),GetTypeHash(Target.TextureParameter)));
  auto* Material=Target.Material.LoadSynchronous();if(!Material||Target.TextureParameter.IsNone()){TargetIssues.Add(TEXT("Select a material instance and texture parameter."));continue;}
  UTexture* Existing=nullptr;if(!Material->GetTextureParameterValue(FMaterialParameterInfo(Target.TextureParameter),Existing)){TargetIssues.Add(Material->GetName()+TEXT(": missing texture parameter ")+Target.TextureParameter.ToString());continue;}
  for(TObjectIterator<UMeshComponent> It;It;++It){auto* Component=*It;if(Component->IsTemplate()||Component->GetWorld()!=GetWorld())continue;
   for(int32 Slot=0;Slot<Component->GetNumMaterials();++Slot){
    bool Reused=false;
    const int32 ExistingCount=AppliedTargets.Num();
    for(int32 Index=0;Index<ExistingCount;++Index){const auto Previous=AppliedTargets[Index];if(Previous.Component==Component&&Previous.Slot==Slot&&Previous.Original==Material){
     auto Entry=Previous;Entry.Parameter=Target.TextureParameter;AppliedTargets.Add(Entry);Reused=true;break;
    }}
    if(Reused)continue;
    if(Component->GetMaterial(Slot)!=Material)continue;
    auto* Dynamic=UMaterialInstanceDynamic::Create(Material,this);if(!Dynamic)continue;
    auto& Entry=AppliedTargets.AddDefaulted_GetRef();Entry.Component=Component;Entry.Slot=Slot;Entry.Original=Material;Entry.Dynamic=Dynamic;Entry.Parameter=Target.TextureParameter;
    Component->SetMaterial(Slot,Dynamic);
   }
  }
 }
}
void AScreenPassTextureActor::ApplyTargetTexture(){
 uint32 Signature=0;for(const auto& T:MaterialTargets)Signature=HashCombine(Signature,HashCombine(GetTypeHash(T.Material.ToSoftObjectPath()),GetTypeHash(T.TextureParameter)));
 if(Signature!=TargetSignature||(GetWorld()&&LastLevelCount!=GetWorld()->GetNumLevels()))RebindMaterials();
 for(auto& Entry:AppliedTargets)if(Entry.Dynamic)Entry.Dynamic->SetTextureParameterValue(Entry.Parameter,OutputTexture);
}
void AScreenPassTextureActor::EndPlay(const EEndPlayReason::Type Reason){RestoreMaterials();Super::EndPlay(Reason);}
