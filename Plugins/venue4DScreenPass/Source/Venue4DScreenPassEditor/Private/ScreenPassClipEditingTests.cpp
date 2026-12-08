#include "Misc/AutomationTest.h"
#include "ScreenPassTestPaths.h"
#include "ScreenPassClipEditing.h"
#include "ScreenPassClipTrack.h"
#include "ScreenPassAsset.h"
#include "LevelSequence.h"
#include "MovieScene.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScreenPassClipEditingTest,"Venue4DScreenPass.ClipEditing",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FScreenPassClipEditingTest::RunTest(const FString&){
 FString Json,Error;FFileHelper::LoadFileToString(Json,*(ScreenPassFixtureDir()/TEXT("OriginalKeys/screenpass.v4do")));
 auto* A=NewObject<UScreenPassAsset>();auto* B=NewObject<UScreenPassAsset>();
 if(!TestTrue(TEXT("First source"),A->SetDocument(Json,TEXT("clip editing fixture"),Error))||!TestTrue(TEXT("Replacement source"),B->SetDocument(Json,TEXT("clip editing fixture"),Error)))return false;
 auto* Sequence=NewObject<ULevelSequence>();Sequence->Initialize();auto* Scene=Sequence->GetMovieScene();Scene->SetTickResolutionDirectly(FFrameRate(24000,1));
 auto* Track=Scene->AddTrack<UScreenPassClipTrack>();auto* Clip=Track->AddClip(A,FFrameNumber(48000),Scene->GetTickResolution());
 Clip->SourceOffset=1;Clip->PlayRate=2;auto Before=Clip->GetRange();
 TestTrue(TEXT("Replace keeping timing"),EditOverlayClip(*Clip,B,false,Error));TestTrue(TEXT("New asset selected"),Clip->Overlay==B);TestTrue(TEXT("Range unchanged"),Clip->GetRange()==Before);
 TestEqual(TEXT("Offset unchanged"),Clip->SourceOffset,1.);TestEqual(TEXT("Rate unchanged"),Clip->PlayRate,2.);
 TestTrue(TEXT("Fit source"),EditOverlayClip(*Clip,B,true,Error));
 TestEqual(TEXT("Start preserved"),Clip->GetInclusiveStartFrame().Value,48000);
 TestEqual(TEXT("Remaining source and speed set end"),Clip->GetExclusiveEndFrame().Value,int32(48000+FMath::CeilToInt((B->GetDocument()->Duration-1)/2*24000)));
 auto* Neighbor=Track->AddClip(A,Clip->GetExclusiveEndFrame(),Scene->GetTickResolution());const auto NeighborRange=Neighbor->GetRange();
 TestTrue(TEXT("Touching exclusive boundary accepted"),EditOverlayClip(*Clip,B,true,Error));
 Clip->PlayRate=.5;Before=Clip->GetRange();TestFalse(TEXT("Overlap rejected"),EditOverlayClip(*Clip,A,true,Error));TestTrue(TEXT("Failed replacement retains asset"),Clip->Overlay==B);TestTrue(TEXT("Failed fit retains range"),Clip->GetRange()==Before);TestTrue(TEXT("Neighbor untouched"),Neighbor->GetRange()==NeighborRange);
 Clip->SourceOffset=B->GetDocument()->Duration;TestFalse(TEXT("Offset at end rejected"),EditOverlayClip(*Clip,B,true,Error));
 Clip->SetIsLocked(true);TestFalse(TEXT("Locked clip rejects replacement"),EditOverlayClip(*Clip,A,false,Error));
 return !HasAnyErrors();
}
