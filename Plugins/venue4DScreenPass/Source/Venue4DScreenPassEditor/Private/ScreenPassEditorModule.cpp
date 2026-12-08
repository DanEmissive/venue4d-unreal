#include "LevelEditorViewport.h"
#include "Camera/CameraComponent.h"
#include "SceneView.h"
#include "ILevelEditor.h"
#include "SLevelViewport.h"
#include "EditorViewportClient.h"
#include "UnrealClient.h"
#include "ScreenPassClipTrackEditor.h"
#include "ScreenPassAnimationTrackEditor.h"
#include "ISequencerModule.h"
#include "ScreenPassAssetEditor.h"
#include "AssetToolsModule.h"
#include "IAssetTypeActions.h"
#include "Modules/ModuleManager.h"
#include "ScreenPassActor.h"
#include "SScreenPass.h"
#include "LevelEditor.h"
#include "IAssetViewport.h"
#include "Editor.h"
#include "EngineUtils.h"
#include "Containers/Ticker.h"
#include "ScreenPassAutoImport.h"
#include "ScreenPassImportDialog.h"
#include "ToolMenus.h"
void RegisterOverlayOriginalCurveEditor(ISequencerModule& Module);
void RegisterScreenPassBindingDetails();
void UnregisterScreenPassBindingDetails();
class FScreenPassEditorModule : public IModuleInterface {
 FDelegateHandle AnimationTrackHandle,ClipTrackHandle;
 TSharedPtr<IAssetTypeActions> AssetActions;
 FTSTicker::FDelegateHandle Ticker;
 FScreenPassAutoImport AutoImport;
 struct FViewportOverlay {
  TWeakPtr<IAssetViewport> Viewport;
  TArray<TSharedPtr<SWidget>> Widgets;
 };
 TArray<FViewportOverlay> Viewports;
 TArray<TWeakObjectPtr<AScreenPassActor>> Actors;
 void Clear(){for(auto& Entry:Viewports)if(auto V=Entry.Viewport.Pin())for(auto W:Entry.Widgets)V->RemoveOverlayWidget(W.ToSharedRef());Viewports.Reset();Actors.Reset();}
 static TOptional<FSlateRect> CameraFrame(TWeakPtr<IAssetViewport> Weak){
  auto V=Weak.Pin();if(!V)return {};auto* VP=V->GetActiveViewport();auto Widget=V->GetViewportWidget().Pin();if(!VP||!Widget)return {};
  const auto Size=VP->GetSizeXY();if(Size.X<=0||Size.Y<=0)return {};
  auto& Client=V->GetAssetViewportClient();
  FSceneViewFamilyContext Family(FSceneViewFamily::ConstructionValues(VP,Client.GetScene(),Client.EngineShowFlags));
  const auto* SceneView=Client.CalcSceneView(&Family);if(!SceneView)return {};
  const auto R=SceneView->UnscaledViewRect;FSlateRect Rect(R.Min.X,R.Min.Y,R.Max.X,R.Max.Y);
  // Motion Design can render beyond a constrained camera gate and pan/zoom the view.
  // Project the camera's own gate through the current view so overlays follow that framing.
  auto* Camera=static_cast<FLevelEditorViewportClient&>(Client).GetCameraComponentForView();
  if(Camera&&Camera->bConstrainAspectRatio&&Camera->AspectRatio>0){
   const double Depth=1000.;const double HalfWidth=Camera->ProjectionMode==ECameraProjectionMode::Orthographic?Camera->OrthoWidth*.5:Depth*FMath::Tan(FMath::DegreesToRadians(Camera->FieldOfView*.5));
   const FVector Center=Camera->GetComponentLocation()+Camera->GetForwardVector()*Depth;
   const FVector Right=Camera->GetRightVector()*HalfWidth,Up=Camera->GetUpVector()*(HalfWidth/Camera->AspectRatio);
   FVector2D Min,Max;if(SceneView->WorldToPixel(Center-Right+Up,Min)&&SceneView->WorldToPixel(Center+Right-Up,Max)&&Max.X>Min.X&&Max.Y>Min.Y)Rect=FSlateRect(Min.X,Min.Y,Max.X,Max.Y);
  }
  const auto& G=Widget->GetCachedGeometry();const auto Local=G.GetLocalSize();
  const auto Min=G.LocalToAbsolute(FVector2D(Rect.Left*Local.X/Size.X,Rect.Top*Local.Y/Size.Y));
  const auto Max=G.LocalToAbsolute(FVector2D(Rect.Right*Local.X/Size.X,Rect.Bottom*Local.Y/Size.Y));
  return FSlateRect(Min.X,Min.Y,Max.X,Max.Y);
 }
 bool Update(float){
  if(!GEditor||!FModuleManager::Get().IsModuleLoaded("LevelEditor"))return true;
  auto& Module=FModuleManager::GetModuleChecked<FLevelEditorModule>("LevelEditor");
  TArray<TSharedPtr<IAssetViewport>> Next;
  if(auto Editor=Module.GetLevelEditorInstance().Pin())for(auto V:Editor->GetViewports())if(V&&!V->HasPlayInEditorViewport())Next.Add(V);
  TArray<TWeakObjectPtr<AScreenPassActor>> Found;
  UWorld* World=GEditor->GetEditorWorldContext().World();
  if(World&&!GEditor->PlayWorld)for(TActorIterator<AScreenPassActor> It(World);It;++It)if(It->UsesScreenSpace())Found.Add(*It);
  bool Changed=Found!=Actors||Next.Num()!=Viewports.Num();
  if(!Changed)for(int32 I=0;I<Next.Num();++I)Changed|=Next[I]!=Viewports[I].Viewport.Pin();
  if(Changed){
   Clear();Actors=Found;
   for(auto V:Next){auto& Entry=Viewports.AddDefaulted_GetRef();Entry.Viewport=V;
    for(auto A:Actors){TSharedRef<SWidget> W=SNew(SScreenPass).Actor(A).EditorGuides(true).ViewportFrame_Lambda([Weak=Entry.Viewport]{return CameraFrame(Weak);});V->AddOverlayWidget(W,100);Entry.Widgets.Add(W);}
   }
  }
  for(auto A:Actors)if(A.IsValid())A->UpdateOutput();
  for(auto& Entry:Viewports)for(auto W:Entry.Widgets)W->Invalidate(EInvalidateWidgetReason::Paint);
  return true;
 }

 void RegisterMenus(){FToolMenuOwnerScoped Owner(this);auto* Menu=UToolMenus::Get()->ExtendMenu("LevelEditor.MainMenu.Tools");Menu->FindOrAddSection("ScreenPass").AddMenuEntry("ScreenPassImport",FText::FromString("ScreenPass: Import / Update Templates..."),FText::FromString("Choose exported templates to create or update."),FSlateIcon(),FUIAction(FExecuteAction::CreateStatic(&OpenScreenPassImportDialog)));}
public:
 virtual void StartupModule() override{if(IsRunningCommandlet())return;RegisterScreenPassBindingDetails();RegisterOverlayOriginalCurveEditor(FModuleManager::LoadModuleChecked<ISequencerModule>("Sequencer"));AnimationTrackHandle=FModuleManager::LoadModuleChecked<ISequencerModule>("Sequencer").RegisterTrackEditor(FOnCreateTrackEditor::CreateStatic(&FScreenPassAnimationTrackEditor::Create));ClipTrackHandle=FModuleManager::LoadModuleChecked<ISequencerModule>("Sequencer").RegisterTrackEditor(FOnCreateTrackEditor::CreateStatic(&FScreenPassClipTrackEditor::Create));AssetActions=MakeScreenPassAssetActions();FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools").Get().RegisterAssetTypeActions(AssetActions.ToSharedRef());Ticker=FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateRaw(this,&FScreenPassEditorModule::Update),0.033f);AutoImport.Start();UToolMenus::RegisterStartupCallback(FSimpleMulticastDelegate::FDelegate::CreateRaw(this,&FScreenPassEditorModule::RegisterMenus));}
 virtual void ShutdownModule() override{UnregisterScreenPassBindingDetails();UToolMenus::UnRegisterStartupCallback(this);UToolMenus::UnregisterOwner(this);AutoImport.Stop();if(FModuleManager::Get().IsModuleLoaded("Sequencer"))FModuleManager::GetModuleChecked<ISequencerModule>("Sequencer").UnRegisterTrackEditor(ClipTrackHandle);if(FModuleManager::Get().IsModuleLoaded("Sequencer"))FModuleManager::GetModuleChecked<ISequencerModule>("Sequencer").UnRegisterTrackEditor(AnimationTrackHandle);if(AssetActions&&FModuleManager::Get().IsModuleLoaded("AssetTools"))FModuleManager::GetModuleChecked<FAssetToolsModule>("AssetTools").Get().UnregisterAssetTypeActions(AssetActions.ToSharedRef());AssetActions.Reset();FTSTicker::GetCoreTicker().RemoveTicker(Ticker);Clear();}
};
IMPLEMENT_MODULE(FScreenPassEditorModule,Venue4DScreenPassEditor)



