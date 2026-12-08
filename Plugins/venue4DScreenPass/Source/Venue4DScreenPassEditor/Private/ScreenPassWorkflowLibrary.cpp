#include "ScreenPassWorkflowLibrary.h"
#include "ScreenPassBindingValidation.h"
#include "ScreenPassAsset.h"
#include "ScreenPassImportLibrary.h"
#include "ScreenPassActor.h"
#include "ScreenPassAnimation.h"
#include "ScreenPassImageSource.h"
#include "ScreenPassClipTrack.h"
#include "LevelSequence.h"
#include "MovieScene.h"
#include "MovieSceneSequencePlayer.h"
#include "LevelSequenceEditorBlueprintLibrary.h"
#include "Editor.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "ScopedTransaction.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/MessageDialog.h"
#include "HAL/PlatformProcess.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
FString UScreenPassWorkflowLibrary::Validate(UScreenPassAsset* Asset){
 if(!Asset)return TEXT("No overlay selected.");FString Error;auto D=FScreenPassDocument::Parse(Asset->DocumentJson,Error);if(!D)return Error;
 if(!UScreenPassAnimation::ValidateSource(*D,Error))return Error;
 FString Report=FString::Printf(TEXT("Valid document: %d layers, %.2f seconds, %.2f fps."),D->Layers.Num(),D->Duration,D->FrameRate);
 for(auto& L:D->Layers){if(L.IsText&&!Asset->LayerFonts.FindRef(L.Id)&&!Asset->Fonts.FindRef(L.FontName))Report+=TEXT("\nPortable font needed: ")+L.Name+TEXT(" - ")+L.FontName;
  if(L.IsImage&&!Asset->ImportedImages.FindRef(L.Id))Report+=TEXT("\nMissing imported image: ")+L.Name;
 }
 if(!FPaths::FileExists(Asset->GetResolvedSourceFile()))Report+=TEXT("\nSource package is unavailable: ")+Asset->GetResolvedSourceFile();
 TArray<FString> Warnings;const auto Bindings=DescribeScreenPassBindings(Asset,Warnings);for(const auto& Row:Bindings)Report+=TEXT("\nBinding: ")+Row;for(const auto& Warning:Warnings)Report+=TEXT("\nWarning: ")+Warning;
 return Report;
}
FString UScreenPassWorkflowLibrary::DescribeSourceChanges(UScreenPassAsset* Asset){
 if(!Asset)return TEXT("No overlay.");FString Json,Error;if(!FFileHelper::LoadFileToString(Json,*Asset->GetResolvedSourceFile()))return TEXT("Source file is unavailable.");
 auto Next=FScreenPassDocument::Parse(Json,Error);auto Old=Asset->GetDocument();if(!Next)return Error;if(!Old)return TEXT("Existing document is invalid.");
 FString Result=FString::Printf(TEXT("Source: %s\nCanvas: %.0fx%.0f -> %.0fx%.0f\nDuration: %.3f -> %.3f seconds\n"),*Asset->GetResolvedSourceFile(),Old->Size.X,Old->Size.Y,Next->Size.X,Next->Size.Y,Old->Duration,Next->Duration);
 TSet<FString> Before,After;for(auto& L:Old->Layers)Before.Add(L.Id);for(auto& L:Next->Layers){After.Add(L.Id);if(!Before.Contains(L.Id))Result+=TEXT("\nAdded: ")+L.Name;}
 for(auto& L:Old->Layers)if(!After.Contains(L.Id))Result+=TEXT("\nRemoved from artwork (local data retained): ")+L.Name;
 int32 Edited=0;if(Asset->Animation)for(auto* T:Asset->Animation->GetMovieScene()->GetTracks())if(auto* Track=Cast<UScreenPassAnimationTrack>(T))for(auto* S:Track->GetAllSections())if(auto* Section=Cast<UScreenPassAnimationSection>(S);Section&&Section->Imported){auto Channels=Section->Channels();for(int32 I=0;I<Channels.Num();++I)if(Section->ImportBaseline.IsValidIndex(I)&&!FMovieSceneFloatChannel::StaticStruct()->CompareScriptStruct(Channels[I],&Section->ImportBaseline[I],0))++Edited;}
 return Result+FString::Printf(TEXT("\n\n%d locally edited source channels. Keep-local update preserves them. Take-source curves replaces imported tracks; local additive tracks and artwork overrides remain."),Edited);
}
bool UScreenPassWorkflowLibrary::TakeSourceCurves(UScreenPassAsset* Asset,FString& Error){
 const FScopedTransaction Tx(NSLOCTEXT("Venue4DScreenPass","TakeSource","Take source overlay curves"));if(!UpdateFromSource(Asset,Error))return false;
 auto* Animation=Asset->Animation.Get();Animation->Modify();auto* Scene=Animation->GetMovieScene();Scene->Modify();TArray<UMovieSceneTrack*> Remove;
 for(auto* T:Scene->GetTracks())if(auto* Track=Cast<UScreenPassAnimationTrack>(T))for(auto* S:Track->GetAllSections())if(auto* Section=Cast<UScreenPassAnimationSection>(S);Section&&Section->Imported){Remove.Add(Track);break;}
 for(auto* Track:Remove)Scene->RemoveTrack(*Track);Animation->ImportSource(*Asset->GetDocument());Asset->MarkPackageDirty();return true;
}
bool UScreenPassWorkflowLibrary::UpdateFromSource(UScreenPassAsset* Asset,FString& Error){
 Error.Reset();
 if(!Asset){Error=TEXT("No overlay selected.");return false;}FString Json;if(!FFileHelper::LoadFileToString(Json,*Asset->GetResolvedSourceFile())){Error=TEXT("Cannot read source package.");return false;}
 const FScopedTransaction Tx(NSLOCTEXT("Venue4DScreenPass","UpdateSource","Update overlay from source"));if(!Asset->SetDocument(Json,Asset->GetResolvedSourceFile(),Error))return false;
 UScreenPassImportLibrary::AssignFonts(Asset);return true;
}
AScreenPassActor* UScreenPassWorkflowLibrary::AddToScene(UScreenPassAsset* Asset,FString& Error){
 Error.Reset();
 if(!Asset||!Asset->GetDocument()||!GEditor||GEditor->PlayWorld){Error=TEXT("Select a valid overlay in an editable level, outside PIE.");return nullptr;}
 auto* World=GEditor->GetEditorWorldContext().World();if(!World){Error=TEXT("Open a level first.");return nullptr;}
 AScreenPassActor* Found=nullptr;
 for(TActorIterator<AScreenPassActor> It(World);It;++It)if(It->Overlay==Asset){if(Found){Error=TEXT("Multiple actors already use this overlay. Bind the desired actor through Sequencer.");return nullptr;}Found=*It;}
 if(!Found){const FScopedTransaction Tx(NSLOCTEXT("Venue4DScreenPass","AddOverlay","Add overlay to scene"));World->Modify();FActorSpawnParameters Params;Params.ObjectFlags|=RF_Transactional;Found=World->SpawnActor<AScreenPassActor>(Params);if(!Found){Error=TEXT("Could not create overlay actor.");return nullptr;}Found->Modify();Found->Overlay=Asset;Found->SetActorLabel(Asset->GetName());Found->SetFolderPath(TEXT("Overlays"));Found->AutoPlay=false;Found->Time=0;Found->ShowFrameGuides=true;Found->MarkPackageDirty();}
 GEditor->SelectNone(false,true);GEditor->SelectActor(Found,true,true);return Found;
}
bool UScreenPassWorkflowLibrary::AddToSequence(UScreenPassAsset* Asset,ULevelSequence* Sequence,double StartSeconds,FString& Error){
 Error.Reset();
 if(!Sequence||!Sequence->GetMovieScene()||!FMath::IsFinite(StartSeconds)||StartSeconds<0){Error=TEXT("Open a level sequence and use a non-negative playhead time.");return false;}
 if(!Asset||!Asset->GetDocument()){Error=TEXT("Select a valid overlay.");return false;}
 const FScopedTransaction Tx(NSLOCTEXT("Venue4DScreenPass","AddOverlayClip","Add overlay clip"));auto* Actor=AddToScene(Asset,Error);if(!Actor)return false;
 auto* World=GEditor->GetEditorWorldContext().World();auto* Scene=Sequence->GetMovieScene();Sequence->Modify();Scene->Modify();
 auto Id=Sequence->FindPossessableObjectId(*Actor,World);if(!Id.IsValid()){Id=Scene->AddPossessable(Actor->GetActorLabel(),Actor->GetClass());Sequence->BindPossessableObject(Id,*Actor,World);}
 auto* Track=Scene->FindTrack<UScreenPassClipTrack>(Id);if(!Track)Track=Scene->AddTrack<UScreenPassClipTrack>(Id);Track->Modify();const auto Start=(StartSeconds*Scene->GetTickResolution()).RoundToFrame();
 for(auto* Section:Track->GetAllSections())if(auto* Clip=Cast<UScreenPassClipSection>(Section);Clip&&Clip->Overlay==Asset&&Clip->HasStartFrame()&&Clip->GetInclusiveStartFrame()==Start)return true;
 const int32 Duration=FMath::CeilToInt(Asset->GetDocument()->Duration*Scene->GetTickResolution().AsDecimal());
 for(auto* Section:Track->GetAllSections())if(Section->GetRange().Overlaps(TRange<FFrameNumber>(Start,Start+Duration))){Error=TEXT("An overlay clip already occupies this actor at that time. Move the playhead or edit its existing clip.");return false;}
 Track->AddClip(Asset,Start,Scene->GetTickResolution());Actor->Modify();Actor->Visible=false;Actor->AutoPlay=false;Actor->MarkPackageDirty();Sequence->MarkPackageDirty();return true;
}
void AddScreenPassWorkflowActions(FMenuBuilder& Menu,UScreenPassAsset* Asset){
 TWeakObjectPtr<UScreenPassAsset> Weak=Asset;
 auto Entry=[&](const TCHAR* Label,const TCHAR* Tip,TFunction<void(UScreenPassAsset*)> Fn){Menu.AddMenuEntry(FText::FromString(Label),FText::FromString(Tip),FSlateIcon(),FUIAction(FExecuteAction::CreateLambda([Weak,Fn]{if(auto* A=Weak.Get())Fn(A);})));};
 Entry(TEXT("Validate overlay"),TEXT("Check imported content and portable font readiness."),[](auto* A){FMessageDialog::Open(EAppMsgType::Ok,FText::FromString(UScreenPassWorkflowLibrary::Validate(A)));});
 Entry(TEXT("Update from source (keep local edits)"),TEXT("Update untouched source channels; retain local artwork and animation edits."),[](auto* A){FString E;if(!UScreenPassWorkflowLibrary::UpdateFromSource(A,E))FMessageDialog::Open(EAppMsgType::Ok,FText::FromString(E));});
 Entry(TEXT("Review source changes"),TEXT("Compare canvas, duration, layers and locally edited source channels before updating."),[](auto* A){FMessageDialog::Open(EAppMsgType::Ok,FText::FromString(UScreenPassWorkflowLibrary::DescribeSourceChanges(A)));});
 Entry(TEXT("Update and take source curves..."),TEXT("Replace imported curve edits; retain local additive animation and artwork overrides."),[](auto* A){if(FMessageDialog::Open(EAppMsgType::YesNo,FText::FromString(UScreenPassWorkflowLibrary::DescribeSourceChanges(A)+TEXT("\n\nReplace imported curve edits with the source?")))!=EAppReturnType::Yes)return;FString E;if(!UScreenPassWorkflowLibrary::TakeSourceCurves(A,E))FMessageDialog::Open(EAppMsgType::Ok,FText::FromString(E));});
 Entry(TEXT("Open source location"),TEXT("Locate the exported AE package."),[](auto* A){FPlatformProcess::ExploreFolder(*FPaths::GetPath(A->GetResolvedSourceFile()));});
 Entry(TEXT("Add to current level"),TEXT("Create or select the unique actor using this overlay."),[](auto* A){FString E;if(!UScreenPassWorkflowLibrary::AddToScene(A,E))FMessageDialog::Open(EAppMsgType::Ok,FText::FromString(E));});
 Entry(TEXT("Add to open sequence at playhead"),TEXT("Insert one overlay clip without replacing existing scene animation."),[](auto* A){auto* Seq=ULevelSequenceEditorBlueprintLibrary::GetFocusedLevelSequence();FString E;const double Time=Seq?ULevelSequenceEditorBlueprintLibrary::GetLocalPosition().Frame.AsDecimal()/Seq->GetMovieScene()->GetDisplayRate().AsDecimal():0;if(!UScreenPassWorkflowLibrary::AddToSequence(A,Seq,Time,E))FMessageDialog::Open(EAppMsgType::Ok,FText::FromString(E));});
}
