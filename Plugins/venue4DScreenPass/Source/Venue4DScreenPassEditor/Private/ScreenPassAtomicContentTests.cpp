#include "Misc/AutomationTest.h"
#include "ScreenPassTestPaths.h"
#include "ScreenPassContent.h"
#include "ScreenPassAnimation.h"
#include "ScreenPassWorkflowLibrary.h"
#include "ScreenPassActor.h"
#include "ScreenPassAsset.h"
#include "Editor.h"
#include "Engine/World.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "MovieScene.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScreenPassAtomicContentTest,"Venue4DScreenPass.AtomicContent",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FScreenPassAtomicContentTest::RunTest(const FString&){
 FString Json,Error;const auto Path=ScreenPassFixtureDir()/TEXT("AE/Exports/T00001_TitleSlam_MASTER_2048x2048_5994_v001.v4do");FFileHelper::LoadFileToString(Json,*Path);auto* Asset=NewObject<UScreenPassAsset>();if(!TestTrue(TEXT("Load ScreenPass"),Asset->SetDocument(Json,Path,Error))){AddError(Error);return false;}
 const FScreenPassLayer* Text=nullptr;const FScreenPassLayer* Shape=nullptr;for(auto& L:Asset->GetDocument()->Layers){if(L.IsText&&!Text)Text=&L;if(!L.Paths.IsEmpty()&&!Shape)Shape=&L;}if(!Text||!Shape)return false;
 const FScreenPassLayer TextLayer=*Text,ShapeLayer=*Shape;
 auto* Actor=GEditor->GetEditorWorldContext().World()->SpawnActor<AScreenPassActor>();Actor->Overlay=Asset;Actor->Time=3.25f;
 FScreenPassContent Good;Good.Text.Add(TextLayer.Id,TEXT("LOCAL"));TestTrue(TEXT("Complete update accepted"),Actor->ApplyContent(Good,Error));const auto Revision=Actor->ContentRevision;
 auto Bad=Good;Bad.Text.Add(TEXT("missing-layer"),TEXT("BAD"));TestFalse(TEXT("Invalid batch rejected"),Actor->ApplyContent(Bad,Error));TestEqual(TEXT("Failed update retains all fields"),Actor->TextOverrides.Num(),1);TestEqual(TEXT("Failed update retains revision"),Actor->ContentRevision,Revision);TestEqual(TEXT("Content update retains time"),Actor->Time,3.25f);
 Actor->ResolvedData.Text.Add(TextLayer.Id,TEXT("ALPHA"));Actor->ResolvedData.Colors.Add(ShapeLayer.Id,FLinearColor::Red);Actor->DataOverlay=Asset;
 TestEqual(TEXT("Explicit actor text survives bound data"),Actor->TextOverrides.FindRef(TextLayer.Id),FString(TEXT("LOCAL")));
 TestEqual(TEXT("Bound palette applies"),Actor->ResolveLayerColor(ShapeLayer.Id,ShapeLayer.Name,FLinearColor::White),FLinearColor::Red);
 Actor->ColorOverrides.Add(ShapeLayer.Id,FLinearColor::Blue);TestEqual(TEXT("Explicit color outranks bound data"),Actor->ResolveLayerColor(ShapeLayer.Id,ShapeLayer.Name,FLinearColor::White),FLinearColor::Blue);
 auto* Section=Asset->Animation->FindOrAddLayer(TextLayer.Id,TextLayer.Name,true);Section->Channels()[0]->SetDefault(888.f);Asset->LayerText.Add(TextLayer.Id,TEXT("KEEP"));
 TestTrue(TEXT("Keep-local reimport"),UScreenPassWorkflowLibrary::UpdateFromSource(Asset,Error));TestEqual(TEXT("Local curve retained"),Section->Channels()[0]->GetDefault().GetValue(),888.f);
 TestTrue(TEXT("Take-source curves"),UScreenPassWorkflowLibrary::TakeSourceCurves(Asset,Error));Section=Asset->Animation->FindOrAddLayer(TextLayer.Id,TextLayer.Name,true);TestTrue(TEXT("Source default restored"),Section->Channels()[0]->GetDefault().GetValue()!=888.f);TestEqual(TEXT("Take source preserves artwork override"),Asset->LayerText.FindRef(TextLayer.Id),FString(TEXT("KEEP")));
 const FString Guid=Asset->GetDocument()->TemplateGuid;TestFalse(TEXT("Different template cannot overwrite asset"),Asset->SetDocument(Json.Replace(*Guid,TEXT("00000000-0000-4000-8000-000000000001")),Path,Error));TestEqual(TEXT("Identity remains intact"),Asset->GetDocument()->TemplateGuid,Guid);
 FScreenPassDocument Longer=*Asset->GetDocument();Longer.Duration+=1;Asset->Animation->ImportSource(Longer);const auto ExpectedEnd=FFrameNumber(int32(FMath::CeilToInt(Longer.Duration*Asset->Animation->GetMovieScene()->GetTickResolution().AsDecimal())));
 TestEqual(TEXT("Duration update extends playback range"),Asset->Animation->GetMovieScene()->GetPlaybackRange().GetUpperBoundValue(),ExpectedEnd);TestEqual(TEXT("Full source section follows new duration"),Section->GetRange().GetUpperBoundValue(),ExpectedEnd);
 const TRange<FFrameNumber> Custom(FFrameNumber(10),FFrameNumber(20));Section->SetRange(Custom);Longer.Duration+=1;Asset->Animation->ImportSource(Longer);TestTrue(TEXT("Custom source section range survives duration update"),Section->GetRange()==Custom);
 Actor->ColorOverrides.Reset();auto* Other=NewObject<UScreenPassAsset>();Actor->Overlay=Other;TestEqual(TEXT("Bound data does not leak into a different overlay"),Actor->ResolveLayerColor(ShapeLayer.Id,ShapeLayer.Name,FLinearColor::White),FLinearColor::White);Actor->Overlay=Asset;TestEqual(TEXT("Returning to bound overlay restores value"),Actor->ResolveLayerColor(ShapeLayer.Id,ShapeLayer.Name,FLinearColor::White),FLinearColor::Red);
 Actor->Destroy();return !HasAnyErrors();
}
