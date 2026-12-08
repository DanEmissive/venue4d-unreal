#include "ScreenPassActor.h"
#include "ScreenPassAsset.h"
#include "SScreenPass.h"
#include "Components/PostProcessComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Slate/WidgetRenderer.h"
#include "Framework/Application/SlateApplication.h"
#include "RenderDeferredCleanup.h"
#include "RHI.h"
bool AScreenPassActor::UsesScreenSpace() const {return !Overlay||!Overlay->Graded;}
void AScreenPassActor::UpdateGradedOutput(){
 if(RuntimeWidget)RuntimeWidget->SetVisibility(UsesScreenSpace()?EVisibility::HitTestInvisible:EVisibility::Collapsed);
 if(!GradedComposite)return;
 const bool Enabled=!IsTextureOutput()&&Overlay&&Overlay->Graded&&Visible;
 GradedComposite->BlendWeight=Enabled?1:0;
 if(!Enabled||IsTemplate()||GUsingNullRHI||!FSlateApplication::IsInitialized())return;
 auto D=Overlay->GetDocument();if(!D){GradedComposite->BlendWeight=0;return;}
 if(!GradedMID){auto* Base=GradedMaterial.LoadSynchronous();if(!Base){GradedComposite->BlendWeight=0;return;}GradedMID=UMaterialInstanceDynamic::Create(Base,this);GradedComposite->AddOrUpdateBlendable(GradedMID,1);}
 if(!GradedTarget){GradedTarget=NewObject<UTextureRenderTarget2D>(this);GradedTarget->ClearColor=FLinearColor::Transparent;GradedTarget->AddressX=TA_Clamp;GradedTarget->AddressY=TA_Clamp;}
 const int32 W=FMath::Clamp(int32(D->Size.X),64,4096),H=FMath::Clamp(int32(D->Size.Y),64,4096);
 if(GradedTarget->SizeX!=W||GradedTarget->SizeY!=H){GradedTarget->InitCustomFormat(W,H,PF_B8G8R8A8,true);GradedTarget->UpdateResourceImmediate(true);}
 if(!GradedRenderer){GradedRenderer=new FWidgetRenderer(false,true);GradedRenderer->SetApplyColorDeficiencyCorrection(false);GradedWidget=SNew(SScreenPass).Actor(this);}
 if(LastGradedFrame!=GFrameCounter||LastGradedTime!=Time||LastGradedRevision!=BindingRevision||LastGradedUppercase!=ForceUppercase){GradedRenderer->DrawWidget(GradedTarget,GradedWidget.ToSharedRef(),FVector2D(W,H),0);LastGradedFrame=GFrameCounter;LastGradedTime=Time;LastGradedRevision=BindingRevision;LastGradedUppercase=ForceUppercase;}
 GradedMID->SetTextureParameterValue(TEXT("OverlayTexture"),GradedTarget);GradedMID->SetScalarParameterValue(TEXT("OverlayAspect"),float(W)/H);GradedMID->SetScalarParameterValue(TEXT("Cover"),Fit==EScreenPassFit::Cover?1:0);
}
void AScreenPassActor::BeginDestroy(){GradedWidget.Reset();if(GradedRenderer){BeginCleanup(GradedRenderer);GradedRenderer=nullptr;}Super::BeginDestroy();}
