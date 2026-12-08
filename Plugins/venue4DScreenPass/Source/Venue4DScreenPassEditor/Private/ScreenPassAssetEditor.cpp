#include "ScreenPassAssetEditor.h"
#include "ScreenPassWorkflowLibrary.h"
#include "ScreenPassAnimation.h"
#include "MovieScene.h"
#include "ISequencerChannelInterface.h"
#include "CurveModel.h"
#include "Channels/MovieSceneChannelProxy.h"
#include "ISequencerModule.h"
#include "ISequencer.h"
#include "SequencerSettings.h"
#include "ScreenPassAsset.h"
#include "ScreenPassActor.h"
#include "ScreenPassLayerDetails.h"
#include "SScreenPass.h"
#include "Engine/Texture2D.h"
#include "AssetTypeActions_Base.h"
#include "Toolkits/AssetEditorToolkit.h"
#include "PreviewScene.h"
#include "Engine/World.h"
#include "Editor.h"
#include "EditorReimportHandler.h"
#include "ScopedTransaction.h"
#include "PropertyEditorModule.h"
#include "IDetailsView.h"
#include "UObject/StrongObjectPtr.h"
#include "Framework/Commands/GenericCommands.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "Widgets/Docking/SDockTab.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSplitter.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Views/SListView.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SSlider.h"
#include "Rendering/DrawElements.h"
#include "Styling/AppStyle.h"

namespace {
class SScreenPassChecker : public SLeafWidget {
public:
 SLATE_BEGIN_ARGS(SScreenPassChecker){} SLATE_END_ARGS()
 void Construct(const FArguments&){}
 virtual FVector2D ComputeDesiredSize(float) const override{return FVector2D(512);}
 virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,int32 Z,const FWidgetStyle&,bool) const override{
  const auto Size=G.GetLocalSize();
  for(int32 Y=0;Y<FMath::CeilToInt(Size.Y/64);++Y)for(int32 X=0;X<FMath::CeilToInt(Size.X/64);++X)
   FSlateDrawElement::MakeBox(Out,Z,G.ToPaintGeometry(FVector2f(FMath::Min(64.,Size.X-X*64),FMath::Min(64.,Size.Y-Y*64)),FSlateLayoutTransform(FVector2f(X*64,Y*64))),FAppStyle::GetBrush("WhiteBrush"),ESlateDrawEffect::None,FLinearColor((X+Y)%2?.08f:.12f,(X+Y)%2?.08f:.12f,(X+Y)%2?.08f:.12f,1));
  return Z;
 }
};
// This widget is constructed only by the asset editor, never by the actor's runtime viewport.
class SScreenPassPreviewImage : public SLeafWidget {
public:
 SLATE_BEGIN_ARGS(SScreenPassPreviewImage){} SLATE_ARGUMENT(AScreenPassActor*,Actor) SLATE_END_ARGS()
 void Construct(const FArguments& A){Actor=A._Actor;SetCanTick(false);}
 virtual FVector2D ComputeDesiredSize(float)const override{return FVector2D(512);}
 virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,int32 Z,const FWidgetStyle&,bool)const override{
  auto* A=Actor.Get();auto* Asset=A?A->Overlay.Get():nullptr;auto* Image=Asset?Asset->PreviewImage.Get():nullptr;
  if(!Image||Image->GetSizeX()<=0||Image->GetSizeY()<=0)return Z;
  const FVector2D Source(Image->GetSizeX(),Image->GetSizeY()),View=G.GetLocalSize();FVector2D Size=View;
  if(Asset->PreviewImageFit!=EScreenPassImageFit::Stretch){const double Scale=Asset->PreviewImageFit==EScreenPassImageFit::Cover?FMath::Max(View.X/Source.X,View.Y/Source.Y):FMath::Min(View.X/Source.X,View.Y/Source.Y);Size=Source*Scale;}
  FSlateBrush Brush;Brush.SetResourceObject(Image);Brush.ImageSize=FVector2f(Source);
  Out.PushClip(FSlateClippingZone(G));FSlateDrawElement::MakeBox(Out,++Z,G.ToPaintGeometry(FVector2f(Size),FSlateLayoutTransform(FVector2f((View-Size)*.5))),&Brush,ESlateDrawEffect::NoGamma);Out.PopClip();
  return Z;
 }
private:TWeakObjectPtr<AScreenPassActor> Actor;
};
class SScreenPassEditorPanel : public SCompoundWidget {
public:
 SLATE_BEGIN_ARGS(SScreenPassEditorPanel){} SLATE_ARGUMENT(UScreenPassAsset*,Asset) SLATE_END_ARGS()
 void Construct(const FArguments& Args){
  Asset=Args._Asset;Asset->EnsureImportedAnimation();TimelineWidget=SNew(SBox);
  Preview=MakeUnique<FPreviewScene>(FPreviewScene::ConstructionValues().SetCreateDefaultLighting(false).AllowAudioPlayback(false).SetCreatePhysicsScene(false).ShouldSimulatePhysics(false));
  Actor=Preview->GetWorld()->SpawnActor<AScreenPassActor>();Actor->Overlay=Asset.Get();Actor->Time=FMath::Min(2.f,Duration()*.5f);
  Selection.Reset(NewObject<UScreenPassLayerDetails>(GetTransientPackage(),NAME_None,RF_Transactional));
  FDetailsViewArgs DetailsArgs;DetailsArgs.bAllowSearch=true;DetailsArgs.bHideSelectionTip=true;DetailsArgs.NameAreaSettings=FDetailsViewArgs::HideNameArea;
  Details=FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor").CreateDetailView(DetailsArgs);
  ReloadLayers();
  SAssignNew(List,SListView<TSharedPtr<FString>>).ListItemsSource(&Layers).SelectionMode(ESelectionMode::Single)
   .OnGenerateRow_Lambda([this](TSharedPtr<FString> Id,const TSharedRef<STableViewBase>& Owner){
    const auto* L=Layer(*Id);
    const FName Icon=L&&L->IsText?FName("ClassIcon.TextRenderComponent"):
     L&&L->IsImage?FName("ClassIcon.Texture2D"):FName("ClassIcon.BrushComponent");
    const FString Type=!L?TEXT("Missing layer"):
     L->IsText?TEXT("Text"):L->IsImage?TEXT("Image"):TEXT("Shape / solid");
    FString MatteInfo;
    if(L){
     if(!L->MatteId.IsEmpty()){
      const auto* Source=Layer(L->MatteId);
      MatteInfo=FString::Printf(TEXT("%s matte: %s"),L->MatteInverted?TEXT("Inverted alpha"):TEXT("Alpha"),Source?*Source->Name:*L->MatteId);
     }
     if(auto Document=Asset->GetDocument())for(const auto& Target:Document->Layers)if(Target.MatteId==L->Id){
      if(!MatteInfo.IsEmpty())MatteInfo+=TEXT("\n");
      MatteInfo+=FString::Printf(TEXT("Matte source for: %s (%s)"),*Target.Name,Target.MatteInverted?TEXT("inverted alpha"):TEXT("alpha"));
     }
     if(L->MatteOnly){if(!MatteInfo.IsEmpty())MatteInfo+=TEXT("\n");MatteInfo+=TEXT("Matte only; not drawn as visible artwork.");}
    }
    const FString Tip=Type+(MatteInfo.IsEmpty()?FString():TEXT("\n")+MatteInfo);
    return SNew(STableRow<TSharedPtr<FString>>,Owner).Padding(6).ToolTipText(FText::FromString(Tip))[
     SNew(SHorizontalBox)
     +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,6,0)[
      SNew(SBox).WidthOverride(16).HeightOverride(16)[SNew(SImage).Image(FAppStyle::GetBrush(Icon)).ToolTipText(FText::FromString(Type))]]
     +SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)[SNew(STextBlock).Text(FText::FromString(L?L->Name:TEXT("Missing layer")))]
     +SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(6,0,0,0)[
      SNew(SBox).WidthOverride(16).HeightOverride(16).Visibility(MatteInfo.IsEmpty()?EVisibility::Collapsed:EVisibility::Visible)[
       SNew(SImage).Image(FAppStyle::GetBrush("EditorViewport.AlphaChannelMask")).ToolTipText(FText::FromString(MatteInfo))]]
    ];
   }).OnSelectionChanged_Lambda([this](TSharedPtr<FString> Id,ESelectInfo::Type){Selected=Id?*Id:FString();RefreshSelection();});
  ChildSlot[SNew(SVerticalBox)
   +SVerticalBox::Slot().AutoHeight().Padding(8)[SNew(STextBlock).Text_Lambda([this]{auto D=Asset->GetDocument();return FText::FromString(D?FString::Printf(TEXT("%s  |  %.0f x %.0f  |  %.2f fps"),*D->Name,D->Size.X,D->Size.Y,D->FrameRate):TEXT("No valid document"));})]
   +SVerticalBox::Slot().FillHeight(1)[SNew(SBorder).BorderImage(FAppStyle::GetBrush("ToolPanel.GroupBorder")).Padding(12)[
    SNew(SScaleBox).Stretch(EStretch::ScaleToFit)[SNew(SBox)
     .WidthOverride_Lambda([this]{auto D=Asset->GetDocument();return D?D->Size.X:1920.;})
     .HeightOverride_Lambda([this]{auto D=Asset->GetDocument();return D?D->Size.Y:1080.;})[
      SNew(SOverlay)+SOverlay::Slot()[SNew(SScreenPassChecker)]
      +SOverlay::Slot()[SNew(SScreenPassPreviewImage).Actor(Actor)]
      +SOverlay::Slot()[SAssignNew(Canvas,SScreenPass).Actor(Actor).EditorGuides(true).GuideLayer_Lambda([this]{return Selected;})]]]]]
  ];
  if(!Layers.IsEmpty())List->SetSelection(Layers[0]);
 }
 void InitializeSequencer(TSharedPtr<IToolkitHost> Host){
  {
   DraftAnimation.Reset(NewObject<UScreenPassAnimation>(GetTransientPackage(),NAME_None,RF_Transactional));
   auto D=Asset->GetDocument();DraftAnimation->Initialize(Duration(),D?D->FrameRate:60);
  }
  FSequencerInitParams Params;Params.RootSequence=Animation();Params.ToolkitHost=Host;
  Params.ViewParams.UniqueName=TEXT("Venue4DScreenPass");
  auto* Settings=USequencerSettingsContainer::GetOrCreate<USequencerSettings>(TEXT("Venue4DScreenPass"));
  if(FMath::IsNearlyEqual(Settings->GetTreeViewWidth(),250.f))Settings->SetTreeViewWidth(400.f);
  Params.HostCapabilities.bSupportsCurveEditor=Host.IsValid();
  Params.HostCapabilities.bSupportsSimpleView=false;
  Params.HostCapabilities.bSupportsDragAndDrop=false;
  Params.PlaybackContext=Preview->GetWorld();
  Sequencer=FModuleManager::LoadModuleChecked<ISequencerModule>("Sequencer").CreateSequencer(Params);
  Sequencer->OnGlobalTimeChanged().AddSP(this,&SScreenPassEditorPanel::SyncTime);
  Sequencer->GetSelectionChangedTracks().AddSP(this,&SScreenPassEditorPanel::SelectTimelineTracks);
  Sequencer->GetSelectionChangedSections().AddSP(this,&SScreenPassEditorPanel::SelectTimelineSections);
  Sequencer->SetLocalTime(Animation()->GetMovieScene()->GetTickResolution().AsFrameTime(Actor->Time));
  TimelineWidget->SetContent(Sequencer->GetSequencerWidget());Sequencer->RefreshTree();
 }
 TSharedPtr<ISequencer> GetSequencerForValidation() const{return Sequencer;}
 bool ValidateTimelineSelection(){
  for(auto* Base:Animation()->GetMovieScene()->GetTracks())if(auto* Track=Cast<UScreenPassAnimationTrack>(Base)){
   const auto* L=Layer(Track->LayerId);if(!L||!L->IsText||Track->GetAllSections().IsEmpty())continue;
   auto Matches=[&](){auto Items=List->GetSelectedItems();const auto& Objects=Details->GetSelectedObjects();return Selected==L->Id&&Items.Num()==1&&*Items[0]==L->Id&&Objects.Num()==1&&Objects[0].Get()==Selection.Get()&&Selection->LayerName==L->Name;};
   List->SetSelection(Layers[0]);Sequencer->EmptySelection();Sequencer->SelectTrack(Track);
   if(!Matches())return false;
   List->SetSelection(Layers[0]);Sequencer->EmptySelection();Sequencer->SelectSection(Track->GetAllSections()[0]);
   return Matches();
  }
  return false;
 }
 TSharedRef<SWidget> Hierarchy(){return List.ToSharedRef();}
 TSharedRef<SWidget> Properties(){return Details.ToSharedRef();}
 ~SScreenPassEditorPanel(){if(Sequencer){Sequencer->OnGlobalTimeChanged().RemoveAll(this);Sequencer->GetSelectionChangedTracks().RemoveAll(this);Sequencer->GetSelectionChangedSections().RemoveAll(this);Sequencer->Close();}}
 TSharedRef<SWidget> Playback(){
  return SNew(SVerticalBox)
   +SVerticalBox::Slot().FillHeight(1)[TimelineWidget.ToSharedRef()]
   +SVerticalBox::Slot().AutoHeight().Padding(8)[SNew(STextBlock).AutoWrapText(true).Text_Lambda([this]{return FText::FromString(Status);})];
 }
 void KeyLayer(){
  const auto* L=Layer(Selected);if(!L)return;
  Sequencer->SetPlaybackStatus(EMovieScenePlayerStatus::Stopped);
  // The sequence must outlive key transactions: Sequencer processes undo before our next Tick.
  // Creating its root inside this transaction lets undo invalidate the MovieScene it still uses.
  if(!Asset->Animation){
   const FFrameTime PreviousTime=Sequencer->GetLocalTime().Time;
   Asset->EnsureImportedAnimation();
   Sequencer->ResetToNewRootSequence(*Asset->Animation);Sequencer->SetLocalTime(PreviousTime);
  }
  const FScopedTransaction Transaction(FText::FromString("Key overlay layer"));
  Asset->Modify();
  Asset->Animation->Modify();
  auto* Section=Asset->Animation->FindOrAddLayer(L->Id,L->Name);Section->Modify();
  const auto Time=Sequencer->GetLocalTime().Time.RoundToFrame();
  Section->SetRange(TRange<FFrameNumber>::Hull(Section->GetRange(),TRange<FFrameNumber>(Time,Time+1)));
  for(auto* Channel:{&Section->PositionX,&Section->PositionY,&Section->Opacity}){
   float Value=0;Channel->Evaluate(Time,Value);
   FMovieSceneFloatValue Key(Value);Key.InterpMode=RCIM_Cubic;
   Channel->GetData().UpdateOrAddKey(Time,Key);Channel->AutoSetTangents();
  }
  Asset->MarkPackageDirty();
  Sequencer->NotifyMovieSceneDataChanged(EMovieSceneDataChangeType::MovieSceneStructureItemAdded);Sequencer->RefreshTree();
  Status=TEXT("Expand the layer track to edit Position X, Position Y and Opacity keys. Native adjustments combine with the AE animation.");
 }
 void Reimport(){
  Sequencer->SetPlaybackStatus(EMovieScenePlayerStatus::Stopped);const bool Ok=FReimportManager::Instance()->Reimport(Asset.Get(),true,true);
  Status=Ok?TEXT("Reimported. Layer adjustments retained."):TEXT("Reimport failed or canceled. Previous document retained.");
  Sequencer->NotifyMovieSceneDataChanged(EMovieSceneDataChangeType::MovieSceneStructureItemsChanged);Sequencer->RefreshTree();ReloadLayers();List->RequestListRefresh();RefreshSelection();Sequencer->SetLocalTime(Animation()->GetMovieScene()->GetTickResolution().AsFrameTime(FMath::Min(Actor->Time,Duration())));
 }
 bool HasSelection() const{return Layer(Selected)!=nullptr;}
 bool CanKeyLayer() const{return Layer(Selected)!=nullptr;}
 void ResetLayer(){
  if(!HasSelection())return;
  const FScopedTransaction Transaction(FText::FromString("Reset overlay layer"));
  Asset->Modify();Asset->LayerText.Remove(Selected);Asset->LayerTextAlignment.Remove(Selected);Asset->LayerColors.Remove(Selected);Asset->LayerOffsets.Remove(Selected);Asset->LayerTextFit.Remove(Selected);Asset->LayerFonts.Remove(Selected);Asset->LayerImages.Remove(Selected);Asset->LayerImageFit.Remove(Selected);
  Asset->MarkPackageDirty();Asset->PostEditChange();RefreshSelection();
 }
 virtual void Tick(const FGeometry& G,double Now,float Delta) override{
  SCompoundWidget::Tick(G,Now,Delta);
  if(Asset->GetDocument()!=LastDocument){ReloadLayers();List->RequestListRefresh();RefreshSelection();}
  if(!Sequencer)return;
  if(Sequencer->GetRootMovieSceneSequence()!=Animation())Sequencer->ResetToNewRootSequence(*Animation());
  SyncTime();
  Invalidate(EInvalidateWidgetReason::Paint);Canvas->Invalidate(EInvalidateWidgetReason::Paint);
 }
private:
 TWeakObjectPtr<UScreenPassAsset> Asset;
 TStrongObjectPtr<UScreenPassLayerDetails> Selection;
 TStrongObjectPtr<UScreenPassAnimation> DraftAnimation;
 UScreenPassAnimation* Animation() const{return Asset->Animation?Asset->Animation.Get():DraftAnimation.Get();}
 TUniquePtr<FPreviewScene> Preview;
 AScreenPassActor* Actor=nullptr;
 TArray<TSharedPtr<FString>> Layers;
 TSharedPtr<SListView<TSharedPtr<FString>>> List;
 TSharedPtr<IDetailsView> Details;
 TSharedPtr<ISequencer> Sequencer;
 TSharedPtr<SBox> TimelineWidget;
 TSharedPtr<SScreenPass> Canvas;
 TSharedPtr<const FScreenPassDocument> LastDocument;
 FString Selected,Status=TEXT("Expand an [AE] track to edit imported keys. Key layer adds a separate position/opacity adjustment track.");
 void SelectTimelineTracks(TArray<UMovieSceneTrack*> Tracks){
  FString Id;
  for(auto* Track:Tracks)if(auto* ScreenPassTrack=Cast<UScreenPassAnimationTrack>(Track)){
   if(!Id.IsEmpty()&&Id!=ScreenPassTrack->LayerId)return;
   Id=ScreenPassTrack->LayerId;
  }
  const auto* Item=Layers.FindByPredicate([&](const TSharedPtr<FString>& Candidate){return *Candidate==Id;});
  if(Item){List->SetSelection(*Item,ESelectInfo::Direct);List->RequestScrollIntoView(*Item);}
 }
 void SelectTimelineSections(TArray<UMovieSceneSection*> Sections){
  TArray<UMovieSceneTrack*> Tracks;
  for(auto* Section:Sections)if(Section)if(auto* Track=Section->GetTypedOuter<UScreenPassAnimationTrack>())Tracks.AddUnique(Track);
  SelectTimelineTracks(Tracks);
 }
 void SyncTime(){if(Sequencer&&Actor){Actor->Time=Sequencer->GetLocalTime().AsSeconds();if(Canvas)Canvas->Invalidate(EInvalidateWidgetReason::Paint);}}
 float Duration() const{auto D=Asset->GetDocument();return D?FMath::Max(.001f,(float)D->Duration):1.f;}
 const FScreenPassLayer* Layer(const FString& Id) const{auto D=Asset->GetDocument();if(D)for(const auto& L:D->Layers)if(L.Id==Id)return &L;return nullptr;}
 void RefreshSelection(){
  if(Canvas)Canvas->Invalidate(EInvalidateWidgetReason::Paint);
  if(HasSelection()){Selection->SetLayer(Asset.Get(),Selected);Details->SetObject(Selection.Get(),true);}
  else Details->SetObject(nullptr);
 }
 void ReloadLayers(){
  auto Previous=MoveTemp(Layers);Layers.Reset();LastDocument=Asset->GetDocument();
  if(LastDocument)for(int32 I=LastDocument->Layers.Num()-1;I>=0;--I){
   const auto& L=LastDocument->Layers[I];
   const auto* Existing=Previous.FindByPredicate([&](const TSharedPtr<FString>& Id){return *Id==L.Id;});
   Layers.Add(Existing?*Existing:MakeShared<FString>(L.Id));
  }
 }
};
class FScreenPassToolkit : public FAssetEditorToolkit {
 UScreenPassAsset* Asset=nullptr;
 TSharedPtr<SScreenPassEditorPanel> Panel;
public:
 void Open(UScreenPassAsset* InAsset,TSharedPtr<IToolkitHost> Host){
  Asset=InAsset;Asset->SetFlags(RF_Transactional);Panel=SNew(SScreenPassEditorPanel).Asset(Asset);
  auto Layout=FTabManager::NewLayout("ScreenPassEditor_v4")->AddArea(FTabManager::NewPrimaryArea()->SetOrientation(Orient_Horizontal)
   ->Split(FTabManager::NewStack()->SetSizeCoefficient(.2f)->AddTab("ScreenPassLayers",ETabState::OpenedTab))
   ->Split(FTabManager::NewSplitter()->SetOrientation(Orient_Vertical)->SetSizeCoefficient(.55f)
    ->Split(FTabManager::NewStack()->SetSizeCoefficient(.66f)->AddTab("ScreenPassCanvas",ETabState::OpenedTab))
    ->Split(FTabManager::NewStack()->SetSizeCoefficient(.34f)->AddTab("ScreenPassPlayback",ETabState::OpenedTab)->AddTab("SequencerGraphEditor",ETabState::ClosedTab)))
   ->Split(FTabManager::NewStack()->SetSizeCoefficient(.25f)->AddTab("ScreenPassDetails",ETabState::OpenedTab)->AddTab("ScreenPassSettings",ETabState::ClosedTab)));
  InitAssetEditor(Host.IsValid()?EToolkitMode::WorldCentric:EToolkitMode::Standalone,Host,"Venue4DScreenPassEditor",Layout,true,true,Asset);
  Panel->InitializeSequencer(GetToolkitHost());
  GetToolkitCommands()->MapAction(FGenericCommands::Get().Undo,FExecuteAction::CreateLambda([]{if(GEditor)GEditor->UndoTransaction();}));
  GetToolkitCommands()->MapAction(FGenericCommands::Get().Redo,FExecuteAction::CreateLambda([]{if(GEditor)GEditor->RedoTransaction();}));
  auto Extender=MakeShared<FExtender>();
  Extender->AddToolBarExtension("Asset",EExtensionHook::After,GetToolkitCommands(),FToolBarExtensionDelegate::CreateLambda([this](FToolBarBuilder& Builder){
   Builder.AddToolBarButton(FUIAction(FExecuteAction::CreateLambda([this]{GetToolkitHost()->GetTabManager()->TryInvokeTab(FName("ScreenPassSettings"));})),NAME_None,FText::FromString("Grade / Preview"),FText::FromString("Edit the composition grade, Affect Foreground toggle and editor-only preview image."),FSlateIcon(FAppStyle::GetAppStyleSetName(),"LevelEditor.Tabs.Details"));
   Builder.AddToolBarButton(FUIAction(FExecuteAction::CreateSP(Panel.ToSharedRef(),&SScreenPassEditorPanel::KeyLayer),FCanExecuteAction::CreateSP(Panel.ToSharedRef(),&SScreenPassEditorPanel::CanKeyLayer)),NAME_None,FText::FromString("Key layer"),FText::FromString("Add position and opacity keys at the playhead."),FSlateIcon(FAppStyle::GetAppStyleSetName(),"Sequencer.AddKey"));
   Builder.AddToolBarButton(FUIAction(FExecuteAction::CreateSP(Panel.ToSharedRef(),&SScreenPassEditorPanel::Reimport)),NAME_None,FText::FromString("Reimport"),FText::FromString("Reimport the AE export and retain layer adjustments."),FSlateIcon(FAppStyle::GetAppStyleSetName(),"Icons.Import"));
   Builder.AddToolBarButton(FUIAction(FExecuteAction::CreateSP(Panel.ToSharedRef(),&SScreenPassEditorPanel::ResetLayer),FCanExecuteAction::CreateSP(Panel.ToSharedRef(),&SScreenPassEditorPanel::CanKeyLayer)),NAME_None,FText::FromString("Reset layer"),FText::FromString("Remove local adjustments from the selected layer."),FSlateIcon(FAppStyle::GetAppStyleSetName(),"GenericCommands.Undo"));
  }));
  AddToolbarExtender(Extender);RegenerateMenusAndToolbars();
 }
 bool ValidateCurveTab(){
   auto S=Panel->GetSequencerForValidation();S->SetShowCurveEditor(true);
   auto Tab=GetToolkitHost()->GetTabManager()->FindExistingLiveTab(FName("SequencerGraphEditor"));
   const bool Open=Tab.IsValid()&&S->GetCurveEditorIsVisible()&&Tab->GetContent()!=SNullWidget::NullWidget;
   S->SetShowCurveEditor(false);
   return Open&&!S->GetCurveEditorIsVisible();
  }
 virtual FName GetToolkitFName() const override{return "Venue4DScreenPassEditor";}
 virtual FText GetBaseToolkitName() const override{return FText::FromString("Overlay Editor");}
 virtual FString GetWorldCentricTabPrefix() const override{return TEXT("Overlay");}
 virtual FLinearColor GetWorldCentricTabColorScale() const override{return FLinearColor(.1f,.65f,.8f);}
 virtual void RegisterTabSpawners(const TSharedRef<FTabManager>& Manager) override{
  FAssetEditorToolkit::RegisterTabSpawners(Manager);
  auto Group=Manager->AddLocalWorkspaceMenuCategory(FText::FromString("Overlay Editor"));
  // Sequencer populates this host-owned tab when its Curve Editor command is invoked.
  Manager->RegisterTabSpawner("SequencerGraphEditor",FOnSpawnTab::CreateLambda([](const FSpawnTabArgs&){return SNew(SDockTab);}))
   .SetDisplayName(FText::FromString("Curve Editor")).SetGroup(Group);
  Manager->RegisterTabSpawner("ScreenPassCanvas",FOnSpawnTab::CreateLambda([this](const FSpawnTabArgs&){return SNew(SDockTab)[Panel.ToSharedRef()];})).SetDisplayName(FText::FromString("Canvas")).SetGroup(Group);
  Manager->RegisterTabSpawner("ScreenPassLayers",FOnSpawnTab::CreateLambda([this](const FSpawnTabArgs&){return SNew(SDockTab)[Panel->Hierarchy()];})).SetDisplayName(FText::FromString("Layers")).SetGroup(Group);
  Manager->RegisterTabSpawner("ScreenPassDetails",FOnSpawnTab::CreateLambda([this](const FSpawnTabArgs&){return SNew(SDockTab)[Panel->Properties()];})).SetDisplayName(FText::FromString("Details")).SetGroup(Group);
  Manager->RegisterTabSpawner("ScreenPassPlayback",FOnSpawnTab::CreateLambda([this](const FSpawnTabArgs&){return SNew(SDockTab)[Panel->Playback()];})).SetDisplayName(FText::FromString("Animation")).SetGroup(Group);
  Manager->RegisterTabSpawner("ScreenPassSettings",FOnSpawnTab::CreateLambda([this](const FSpawnTabArgs&){
   FDetailsViewArgs Args;auto View=FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor").CreateDetailView(Args);View->SetObject(Asset);return SNew(SDockTab)[View];
  })).SetDisplayName(FText::FromString("Asset settings")).SetGroup(Group);
 }
 virtual void UnregisterTabSpawners(const TSharedRef<FTabManager>& Manager) override{
  for(FName Id:{"SequencerGraphEditor","ScreenPassCanvas","ScreenPassLayers","ScreenPassDetails","ScreenPassPlayback","ScreenPassSettings"})Manager->UnregisterTabSpawner(Id);
  FAssetEditorToolkit::UnregisterTabSpawners(Manager);
 }
};
class FScreenPassActions : public FAssetTypeActions_Base {
public:
 virtual FText GetName() const override{return FText::FromString("venue4D ScreenPass");}
 virtual FColor GetTypeColor() const override{return FColor(30,180,210);}
 virtual UClass* GetSupportedClass() const override{return UScreenPassAsset::StaticClass();}
 virtual uint32 GetCategories() override{return EAssetTypeCategories::UI;}
 virtual bool HasActions(const TArray<UObject*>&) const override{return true;}
 virtual void GetActions(const TArray<UObject*>& Objects,FMenuBuilder& Menu) override{if(Objects.Num()==1)if(auto* A=Cast<UScreenPassAsset>(Objects[0]))AddScreenPassWorkflowActions(Menu,A);}
 virtual void OpenAssetEditor(const TArray<UObject*>& Objects,TSharedPtr<IToolkitHost> Host) override{for(auto* Object:Objects)if(auto* Asset=Cast<UScreenPassAsset>(Object))MakeShared<FScreenPassToolkit>()->Open(Asset,Host);}
};
}
TSharedRef<IAssetTypeActions> MakeScreenPassAssetActions(){return MakeShared<FScreenPassActions>();}
TSharedRef<SWidget> MakeScreenPassEditorPanel(UScreenPassAsset* Asset){
 auto Panel=SNew(SScreenPassEditorPanel).Asset(Asset);Panel->InitializeSequencer(nullptr);
 return SNew(SVerticalBox)+SVerticalBox::Slot().FillHeight(1)[SNew(SSplitter)
  +SSplitter::Slot().Value(.2f)[Panel->Hierarchy()]
  +SSplitter::Slot().Value(.55f)[Panel]
  +SSplitter::Slot().Value(.25f)[Panel->Properties()]]
  +SVerticalBox::Slot().FillHeight(.5f)[Panel->Playback()];
}








bool ExerciseOverlayKeyUndo(UScreenPassAsset* Asset,bool Legacy){
 auto Panel=SNew(SScreenPassEditorPanel).Asset(Asset);
 if(Legacy)Asset->Animation=nullptr;
 Panel->InitializeSequencer(nullptr);
 const int32 SourceTracks=Asset->GetDocument()->Layers.Num();
 Panel->KeyLayer();
 UScreenPassAnimation* Root=Asset->Animation;
 if(!Root||Root->GetMovieScene()->GetTracks().Num()!=SourceTracks+1)return false;
 for(int32 I=0;I<3;++I){
  GEditor->UndoTransaction();
  if(Asset->Animation!=Root||Root->GetMovieScene()->GetTracks().Num()!=SourceTracks)return false;
  GEditor->RedoTransaction();
  if(Asset->Animation!=Root||Root->GetMovieScene()->GetTracks().Num()!=SourceTracks+1)return false;
 }
 return true;
}

bool ValidateOverlayOriginalCurveEditor(UScreenPassAsset* Asset){
 auto Panel=SNew(SScreenPassEditorPanel).Asset(Asset);Panel->InitializeSequencer(nullptr);
 auto& Module=FModuleManager::LoadModuleChecked<ISequencerModule>("Sequencer");
 auto* Interface=Module.FindChannelEditorInterface(FScreenPassFloatChannel::StaticStruct()->GetFName());if(!Interface)return false;
 for(const auto& L:Asset->GetDocument()->Layers){
  auto* Section=Asset->Animation->FindOrAddLayer(L.Id,L.Name,true);
  for(int32 C=0;C<L.Curves.Num();++C){
   auto Handle=Section->GetChannelProxy().MakeHandle<FScreenPassFloatChannel>(C);
   UE::Sequencer::FCreateCurveEditorModelParams Params{Section,Section,Panel->GetSequencerForValidation().ToSharedRef()};
   auto Model=Interface->CreateCurveEditorModel_Raw(Handle,Params);if(!Model||Model->GetNumKeys()!=L.Curves[C].Keys.Num())return false;
   for(auto Ref:L.Curves[C].Checks){double Actual=0;if(!Model->Evaluate(Ref.X,Actual)||FMath::Abs(Actual-Ref.Y)>.02)return false;}
  }
 }
 return true;
}

bool ValidateOverlayCurveTab(UScreenPassAsset* Asset){
 auto Toolkit=MakeShared<FScreenPassToolkit>();Toolkit->Open(Asset,nullptr);
 const bool Result=Toolkit->ValidateCurveTab();Toolkit->CloseWindow(EAssetEditorCloseReason::AssetEditorHostClosed);return Result;
}

bool ValidateOverlayTimelineSelection(UScreenPassAsset* Asset){auto Panel=SNew(SScreenPassEditorPanel).Asset(Asset);Panel->InitializeSequencer(nullptr);return Panel->ValidateTimelineSelection();}
