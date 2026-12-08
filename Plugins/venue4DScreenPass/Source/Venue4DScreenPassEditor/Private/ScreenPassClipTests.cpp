#include "Misc/AutomationTest.h"
#include "ScreenPassTestPaths.h"
#include "ScreenPassClipTrack.h"
#include "ScreenPassAsset.h"
#include "ScreenPassActor.h"
#include "Components/PostProcessComponent.h"
#include "LevelSequence.h"
#include "LevelSequencePlayer.h"
#include "LevelSequenceActor.h"
#include "MovieScene.h"
#include "Editor.h"
#include "Engine/World.h"
#include "Evaluation/MovieSceneEvaluationTemplateInstance.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScreenPassClipTest,"Venue4DScreenPass.LevelSequenceClip",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FScreenPassClipTest::RunTest(const FString&){
 FString Json,Error;FFileHelper::LoadFileToString(Json,*(ScreenPassFixtureDir()/TEXT("OriginalKeys/screenpass.v4do")));
 auto* Asset=NewObject<UScreenPassAsset>();if(!TestTrue(TEXT("Load overlay fixture"),Asset->SetDocument(Json,TEXT("Transient clip test"),Error)))return false;
 auto* World=GEditor->GetEditorWorldContext().World();auto* Actor=World->SpawnActor<AScreenPassActor>();
 Actor->Overlay=Asset;Actor->Time=7;Actor->Visible=false;Actor->AutoPlay=true;
 Actor->TextOverrides.Add(TEXT("TITLE | SCREEN"),TEXT("KEEP DATA"));
 auto* Sequence=NewObject<ULevelSequence>(GetTransientPackage(),NAME_None,RF_Transactional);Sequence->Initialize();
 auto* Scene=Sequence->GetMovieScene();Scene->SetTickResolutionDirectly(FFrameRate(24000,1));Scene->SetDisplayRate(FFrameRate(60,1));Scene->SetPlaybackRange(0,24000*30);
 const auto Id=Scene->AddPossessable(TEXT("Overlay"),Actor->GetClass());Sequence->BindPossessableObject(Id,*Actor,World);
 auto* Track=Scene->AddTrack<UScreenPassClipTrack>(Id);auto* Clip=Track->AddClip(Asset,FFrameNumber(24000*2),Scene->GetTickResolution());
 ALevelSequenceActor* PlaybackActor=nullptr;FMovieSceneSequencePlaybackSettings Settings;Settings.FinishCompletionStateOverride=EMovieSceneCompletionModeOverride::ForceRestoreState;
 auto* Player=ULevelSequencePlayer::CreateLevelSequencePlayer(World,Sequence,Settings,PlaybackActor);
 if(!TestNotNull(TEXT("Real Level Sequence player"),Player)){Actor->Destroy();return false;}
 auto Seek=[&](float Seconds){Player->SetPlaybackPosition(FMovieSceneSequencePlaybackParams(Seconds,EUpdatePositionMethod::Jump));};
 Seek(1);TestFalse(TEXT("Hidden before clip"),Actor->Visible);
 Seek(3.25f);TestTrue(TEXT("Visible during clip"),Actor->Visible);TestEqual(TEXT("Clip local time"),Actor->Time,1.25f);TestFalse(TEXT("Sequencer owns playback"),Actor->AutoPlay);
 Actor->Tick(.5f);TestEqual(TEXT("Actor tick cannot advance sequenced time"),Actor->Time,1.25f);
 Seek(2.5f);TestEqual(TEXT("Backward scrub is deterministic"),Actor->Time,.5f);
 Seek(20);TestFalse(TEXT("Hidden after clip"),Actor->Visible);TestEqual(TEXT("Original time restored"),Actor->Time,7.f);TestTrue(TEXT("Autoplay restored"),Actor->AutoPlay);
 Clip->MoveSection(FFrameNumber(24000*3));Clip->MarkAsChanged();Scene->MarkAsChanged();
 Seek(3);TestFalse(TEXT("Old location now empty"),Actor->Visible);Seek(6);TestEqual(TEXT("Moved clip maintains relative time"),Actor->Time,1.f);
 Clip->TrimSection(FQualifiedFrameTime(FFrameTime(24000*6),Scene->GetTickResolution()),true,false);Clip->MarkAsChanged();
 Seek(6.5f);TestEqual(TEXT("Left trim preserves source timing"),Actor->Time,1.5f);
 TestEqual(TEXT("Hot data is untouched"),Actor->TextOverrides.FindRef(TEXT("TITLE | SCREEN")),FString(TEXT("KEEP DATA")));
 Player->Stop();Player->RestoreState();TestFalse(TEXT("Stopping restores hidden state"),Actor->Visible);TestTrue(TEXT("Stopping restores autoplay"),Actor->AutoPlay);
 if(PlaybackActor)PlaybackActor->Destroy();Actor->Destroy();return !HasAnyErrors();
}
