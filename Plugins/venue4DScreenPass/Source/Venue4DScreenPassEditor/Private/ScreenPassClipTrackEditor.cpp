#include "ScreenPassClipTrackEditor.h"
#include "ScreenPassClipTrack.h"
#include "ScreenPassActor.h"
#include "ScreenPassAsset.h"
#include "LevelSequence.h"
#include "ISequencer.h"
#include "ISequencerSection.h"
#include "MovieScene.h"
#include "ScopedTransaction.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "ScreenPassClipEditing.h"
#include "PropertyCustomizationHelpers.h"
#include "Widgets/Layout/SBox.h"
#include "Framework/Application/SlateApplication.h"
#include "Misc/MessageDialog.h"
bool FScreenPassClipTrackEditor::SupportsType(TSubclassOf<UMovieSceneTrack> C) const{return C==UScreenPassClipTrack::StaticClass();}
bool FScreenPassClipTrackEditor::SupportsSequence(UMovieSceneSequence* S) const{return S&&S->IsA<ULevelSequence>();}
void FScreenPassClipTrackEditor::BuildObjectBindingTrackMenu(FMenuBuilder& Menu,const TArray<FGuid>& Bindings,const UClass* C){
 if(C&&C->IsChildOf(AScreenPassActor::StaticClass()))Menu.AddMenuEntry(FText::FromString("ScreenPass Clip"),FText::FromString("Add an overlay animation clip at the playhead. The actor is hidden outside its clips."),FSlateIcon(),FUIAction(FExecuteAction::CreateSP(this,&FScreenPassClipTrackEditor::AddClips,Bindings)));
}
void FScreenPassClipTrackEditor::AddClips(TArray<FGuid> Bindings){
 auto S=GetSequencer();if(!S||S->IsReadOnly())return;auto* Scene=S->GetFocusedMovieSceneSequence()->GetMovieScene();
 const FScopedTransaction Transaction(FText::FromString("Add overlay clip"));
 for(auto Id:Bindings)if(auto* A=Cast<AScreenPassActor>(S->FindSpawnedObjectOrTemplate(Id))){
  if(!A->Overlay)continue;Scene->Modify();A->Modify();A->Visible=false;A->AutoPlay=false;
  auto* T=Scene->FindTrack<UScreenPassClipTrack>(Id);if(!T)T=Scene->AddTrack<UScreenPassClipTrack>(Id);
  T->SetDisplayName(FText::FromString("Overlay"));T->AddClip(A->Overlay,S->GetLocalTime().Time.FrameNumber,Scene->GetTickResolution());
 }
 S->NotifyMovieSceneDataChanged(EMovieSceneDataChangeType::MovieSceneStructureItemAdded);
}
class FScreenPassClipUI : public FSequencerSection, public TSharedFromThis<FScreenPassClipUI> {
 TWeakObjectPtr<UScreenPassClipSection> Clip;
 TWeakPtr<ISequencer> Sequencer;
 void Apply(UScreenPassAsset* Asset,bool Fit){
  auto S=Sequencer.Pin();if(!S||S->IsReadOnly()||!Clip.IsValid())return;
  FString Error;
  if(!EditOverlayClip(*Clip,Asset,Fit,Error)){FMessageDialog::Open(EAppMsgType::Ok,FText::FromString(Error));return;}
  S->NotifyMovieSceneDataChanged(EMovieSceneDataChangeType::TrackValueChanged);
  S->ForceEvaluate();
 }
 void Picker(FMenuBuilder& Menu,bool Fit){
  TWeakPtr<FScreenPassClipUI> Weak=StaticCastSharedRef<FScreenPassClipUI>(AsShared());
  Menu.AddWidget(SNew(SBox).WidthOverride(350)[SNew(SObjectPropertyEntryBox)
   .AllowedClass(UScreenPassAsset::StaticClass()).AllowClear(false).DisplayUseSelected(true)
   .OnObjectChanged_Lambda([Weak,Fit](const FAssetData& Data){
    auto* Asset=Cast<UScreenPassAsset>(Data.GetAsset());
    FSlateApplication::Get().DismissAllMenus();
    if(auto UI=Weak.Pin())if(Asset)UI->Apply(Asset,Fit);
   })],FText::FromString("Overlay asset"),true);
 }
public:
 FScreenPassClipUI(UScreenPassClipSection& S,TSharedPtr<ISequencer> InSequencer):FSequencerSection(S),Clip(&S),Sequencer(InSequencer){}
 virtual void BuildSectionContextMenu(FMenuBuilder& Menu,const FGuid&) override{
  auto S=Sequencer.Pin();if(!S||S->IsReadOnly()||!Clip.IsValid()||Clip->IsLocked())return;
  Menu.AddSubMenu(FText::FromString("Replace Overlay..."),FText::FromString("Replace this clip's graphic, preserving its start time."),FNewMenuDelegate::CreateSP(this,&FScreenPassClipUI::ReplacementMenu));
  Menu.AddMenuEntry(FText::FromString("Fit Clip to Source Duration"),FText::FromString("Set the end to the remaining source duration at the current playback speed. Other clips are never moved."),FSlateIcon(),FUIAction(FExecuteAction::CreateSP(this,&FScreenPassClipUI::FitCurrent)));
 }
 void ReplacementMenu(FMenuBuilder& Menu){
  Menu.AddSubMenu(FText::FromString("Use New Source Duration"),FText::FromString("Keep start, source offset and play rate; fit the end to the new source."),FNewMenuDelegate::CreateSP(this,&FScreenPassClipUI::Picker,true));
  Menu.AddSubMenu(FText::FromString("Keep Existing Clip Timing"),FText::FromString("Replace only the asset; preserve start, end, offset and play rate."),FNewMenuDelegate::CreateSP(this,&FScreenPassClipUI::Picker,false));
 }
 void FitCurrent(){if(Clip.IsValid())Apply(Clip->Overlay,true);}
 virtual FText GetSectionTitle() const override{return FText::FromString(Clip.IsValid()&&Clip->Overlay?Clip->Overlay->GetName():TEXT("Overlay"));}
};
TSharedRef<ISequencerSection> FScreenPassClipTrackEditor::MakeSectionInterface(UMovieSceneSection& S,UMovieSceneTrack&,FGuid){return MakeShared<FScreenPassClipUI>(*CastChecked<UScreenPassClipSection>(&S),GetSequencer());}
