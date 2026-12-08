#include "ScreenPassActor.h"
#include "ScreenPassMaterialPreparation.h"
#include "Materials/MaterialInterface.h"
#if WITH_EDITOR
#include "Materials/Material.h"
#include "MaterialShared.h"
#endif
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/GameModeBase.h"
#include "SceneView.h"
#include "Widgets/SViewport.h"
#include "ScreenPassAsset.h"
#include "ScreenPassImageSource.h"
#include "SScreenPass.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Components/PostProcessComponent.h"
AScreenPassActor::AScreenPassActor(){
 PrimaryActorTick.bCanEverTick=true;
 Root=CreateDefaultSubobject<USceneComponent>(TEXT("Root"));SetRootComponent(Root);
 GradedComposite=CreateDefaultSubobject<UPostProcessComponent>(TEXT("ScreenPassComposite"));GradedComposite->SetupAttachment(Root);GradedComposite->bUnbound=true;GradedComposite->BlendWeight=0;
 GradedMaterial=TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(TEXT("/venue4DScreenPass/Materials/M_ScreenPassSceneComposite.M_ScreenPassSceneComposite")));
 static ConstructorHelpers::FObjectFinder<UMaterialInterface> Matte(TEXT("/venue4DScreenPass/Materials/M_ScreenPassAlphaMatte.M_ScreenPassAlphaMatte"));MatteMaterial=Matte.Object;
 static ConstructorHelpers::FObjectFinder<UMaterialInterface> ImageFX(TEXT("/venue4DScreenPass/Materials/M_ScreenPassImageEffect.M_ScreenPassImageEffect"));ImageEffectMaterial=ImageFX.Object;
}
void AScreenPassActor::PostRegisterAllComponents(){Super::PostRegisterAllComponents();UpdateOutput();}
void AScreenPassActor::BeginPlay(){
 Super::BeginPlay();RefreshBindings();
 if(!IsTextureOutput()&&GetWorld()&&GetWorld()->GetGameViewport()){
  RuntimeWidget=SNew(SScreenPass).Actor(this).ViewportFrame_Lambda([this]()->TOptional<FSlateRect>{
   auto* World=GetWorld();auto* GV=World?World->GetGameViewport():nullptr;
   // MRQ paints the game layer into its output-sized target, independently of the PIE window.
   const auto* MovieMode=FindObject<UClass>(nullptr,TEXT("/Script/MovieRenderPipelineCore.MoviePipelineGameMode"));
   if(World&&MovieMode&&World->GetAuthGameMode()&&World->GetAuthGameMode()->IsA(MovieMode))return {};
   auto* PC=World?World->GetFirstPlayerController():nullptr;auto* LP=PC?PC->GetLocalPlayer():nullptr;
   if(!GV||!GV->Viewport||!LP)return {};
   auto Widget=GV->GetGameViewportWidget();if(!Widget)return {};
   FSceneViewProjectionData Data;if(!LP->GetProjectionData(GV->Viewport,Data))return {};
   const auto Size=GV->Viewport->GetSizeXY();if(Size.X<=0||Size.Y<=0)return {};
   const auto& G=Widget->GetCachedGeometry();const auto Local=G.GetLocalSize();const auto Rect=Data.GetConstrainedViewRect();
   const auto Min=G.LocalToAbsolute(FVector2D(Rect.Min.X*Local.X/Size.X,Rect.Min.Y*Local.Y/Size.Y));
   const auto Max=G.LocalToAbsolute(FVector2D(Rect.Max.X*Local.X/Size.X,Rect.Max.Y*Local.Y/Size.Y));
   return FSlateRect(Min.X,Min.Y,Max.X,Max.Y);
  });
  // Reserve distinct game-layer slots for overlay instances; engine layers use the low range.
  static int32 NextOverlaySlot=10000;
  GetWorld()->GetGameViewport()->AddGameLayerWidget(RuntimeWidget.ToSharedRef(),NextOverlaySlot++);
 }
 if(AutoPlay)Time=0;UpdateOutput();
}
void AScreenPassActor::EndPlay(const EEndPlayReason::Type Reason){
 if(RuntimeWidget&&GetWorld()&&GetWorld()->GetGameViewport())GetWorld()->GetGameViewport()->RemoveGameLayerWidget(RuntimeWidget.ToSharedRef());
 RuntimeWidget.Reset();Super::EndPlay(Reason);
}
void AScreenPassActor::Tick(float DeltaSeconds){
 Super::Tick(DeltaSeconds);
 if(RuntimeWidget){RuntimeWidget->SetVisibility(UsesScreenSpace()?EVisibility::HitTestInvisible:EVisibility::Collapsed);RuntimeWidget->Invalidate(EInvalidateWidgetReason::Paint);}
 if(!AutoPlay||!Overlay){UpdateOutput();return;}
 auto D=Overlay->GetDocument();if(!D)return;
 Time+=DeltaSeconds;
 Time=Loop?FMath::Fmod(Time,D->Duration):FMath::Min<double>(Time,D->Duration);
 UpdateOutput();
}


void AScreenPassActor::ExposeTextFields(){if(!Overlay)return;auto D=Overlay->GetDocument();if(!D)return;Modify();for(const auto& L:D->Layers)if(L.IsText&&!TextOverrides.Contains(L.Name))TextOverrides.Add(L.Name,L.Text);MarkPackageDirty();}

void AScreenPassActor::ExposeImageAndFontFields(){if(!Overlay)return;auto D=Overlay->GetDocument();if(!D)return;Modify();for(const auto& L:D->Layers){if(L.IsText&&!FontOverrides.Contains(L.Id))FontOverrides.Add(L.Id,nullptr);if(!L.ImageBinding.IsEmpty()){if(!SharedImageOverrides.Contains(L.ImageBinding))SharedImageOverrides.Add(L.ImageBinding,nullptr);}else if(L.IsImage&&!ImageOverrides.Contains(L.Id))ImageOverrides.Add(L.Id,nullptr);}MarkPackageDirty();}

