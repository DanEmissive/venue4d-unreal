#include "Misc/AutomationTest.h"
#include "ScreenPassTestPaths.h"
#include "ScreenPassWorkflowLibrary.h"
#include "ScreenPassAsset.h"
#include "ScreenPassActor.h"
#include "ScreenPassClipTrack.h"
#include "LevelSequence.h"
#include "MovieScene.h"
#include "Editor.h"
#include "Engine/World.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScreenPassWorkflowTest,"Venue4DScreenPass.ArtistWorkflow",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FScreenPassWorkflowTest::RunTest(const FString&){
 FString Json,Error;auto* Asset=NewObject<UScreenPassAsset>();FFileHelper::LoadFileToString(Json,*(ScreenPassFixtureDir()/TEXT("Mattes/alpha.v4do")));if(!TestTrue(TEXT("Fixture"),Asset->SetDocument(Json,TEXT("workflow test"),Error)))return false;
 auto* Actor=UScreenPassWorkflowLibrary::AddToScene(Asset,Error);if(!TestNotNull(TEXT("Artist action creates actor"),Actor))return false;
 TestEqual(TEXT("Repeated action reuses actor"),UScreenPassWorkflowLibrary::AddToScene(Asset,Error),Actor);
 auto* Sequence=NewObject<ULevelSequence>(GetTransientPackage(),NAME_None,RF_Transactional);Sequence->Initialize();auto* Scene=Sequence->GetMovieScene();Scene->SetTickResolutionDirectly(FFrameRate(24000,1));Scene->SetDisplayRate(FFrameRate(60,1));Scene->SetPlaybackRange(0,24000*20);
 TestTrue(TEXT("Add at requested time"),UScreenPassWorkflowLibrary::AddToSequence(Asset,Sequence,3,Error));
 auto Id=Sequence->FindPossessableObjectId(*Actor,GEditor->GetEditorWorldContext().World());auto* Track=Scene->FindTrack<UScreenPassClipTrack>(Id);
 if(TestNotNull(TEXT("Actor binding has clip track"),Track)){TestEqual(TEXT("One clip"),Track->GetAllSections().Num(),1);TestTrue(TEXT("Duplicate action is idempotent"),UScreenPassWorkflowLibrary::AddToSequence(Asset,Sequence,3,Error));TestEqual(TEXT("Still one clip"),Track->GetAllSections().Num(),1);TestFalse(TEXT("Overlap rejected"),UScreenPassWorkflowLibrary::AddToSequence(Asset,Sequence,4,Error));TestEqual(TEXT("Overlap preserves existing clip"),Track->GetAllSections().Num(),1);TestTrue(TEXT("Second non-overlapping clip"),UScreenPassWorkflowLibrary::AddToSequence(Asset,Sequence,7,Error));TestEqual(TEXT("Two deliberate clips"),Track->GetAllSections().Num(),2);}
 TestFalse(TEXT("Actor hidden outside sequence"),Actor->Visible);TestFalse(TEXT("No autoplay conflict"),Actor->AutoPlay);Actor->Destroy();return !HasAnyErrors();
}
