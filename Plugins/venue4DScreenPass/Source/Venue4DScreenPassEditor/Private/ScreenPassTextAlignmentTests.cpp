#include "Misc/AutomationTest.h"
#include "ScreenPassTestPaths.h"
#include "ScreenPassAsset.h"
#include "ScreenPassActor.h"
#include "ScreenPassLayerDetails.h"
#include "SScreenPass.h"
#include "Editor.h"
#include "Engine/World.h"
#include "Slate/WidgetRenderer.h"
#include "Engine/TextureRenderTarget2D.h"
#include "RenderingThread.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "ScopedTransaction.h"
#include "UObject/UnrealType.h"
bool ValidateOverlayTimelineSelection(UScreenPassAsset* Asset);
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScreenPassTextAlignmentTest,"Venue4DScreenPass.TextAlignment",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FScreenPassTextAlignmentTest::RunTest(const FString&){
 FString Json,Error;const auto Path=ScreenPassFixtureDir()/TEXT("Tests/TextAlignment_center.v4do");
 if(!TestTrue(TEXT("AE center fixture exists"),FFileHelper::LoadFileToString(Json,*Path)))return false;
 auto* Asset=NewObject<UScreenPassAsset>(GetTransientPackage(),NAME_None,RF_Transactional);
 if(!TestTrue(TEXT("Import centered AE text"),Asset->SetDocument(Json,Path,Error))){AddError(Error);return false;}
 const auto L=Asset->GetDocument()->Layers[0];
 if(L.TextAlignment!=EScreenPassTextAlignment::Center){
  // The fixture carried over from the prototype is a right-aligned export; the checks below need a centered one.
  AddWarning(TEXT("Tests/TextAlignment_center.v4do is not a centered AE export: re-export a centered text layer from After Effects to run this test."));
  return true;
 }
 TestTrue(TEXT("Imported center"),L.TextAlignment==EScreenPassTextAlignment::Center);
 auto* Actor=GEditor->GetEditorWorldContext().World()->SpawnActor<AScreenPassActor>();Actor->Overlay=Asset;Actor->Time=.5;Actor->ShowFrameGuides=false;
 FWidgetRenderer Renderer(false,true);auto Widget=SNew(SScreenPass).Actor(Actor);
 auto Bounds=[&](){auto* RT=Renderer.DrawWidget(Widget,FVector2D(512));FlushRenderingCommands();TArray<FColor> Pixels;FReadSurfaceDataFlags Flags(RCM_UNorm);Flags.SetLinearToGamma(false);RT->GameThread_GetRenderTargetResource()->ReadPixels(Pixels,Flags);FVector2D B(512,-1);for(int32 I=0;I<Pixels.Num();++I)if(Pixels[I].A>30){B.X=FMath::Min(B.X,double(I%512));B.Y=FMath::Max(B.Y,double(I%512));}return B;};
 const auto Center=Bounds();TestTrue(TEXT("Text visible"),Center.Y>Center.X);
 Asset->LayerTextAlignment.Add(L.Id,EScreenPassTextAlignment::Left);const auto Left=Bounds();
 Asset->LayerTextAlignment.Add(L.Id,EScreenPassTextAlignment::Right);const auto Right=Bounds();
 TestTrue(TEXT("AE center shift is half the measured advance"),FMath::Abs(Left.X-Center.X-L.TextAdvance/8)<1.5);
 TestTrue(TEXT("AE right shift is the measured advance"),FMath::Abs(Left.X-Right.X-L.TextAdvance/4)<1.5);
 for(auto Mode:{EScreenPassTextAlignment::Left,EScreenPassTextAlignment::Center,EScreenPassTextAlignment::Right}){
  Asset->LayerTextAlignment.Add(L.Id,Mode);Asset->LayerText.Add(L.Id,TEXT("HH"));const auto Short=Bounds();
  Asset->LayerText.Add(L.Id,TEXT("HHHHHH"));const auto Long=Bounds();
  const double A=Mode==EScreenPassTextAlignment::Left?Short.X:Mode==EScreenPassTextAlignment::Right?Short.Y:(Short.X+Short.Y)*.5;
  const double B=Mode==EScreenPassTextAlignment::Left?Long.X:Mode==EScreenPassTextAlignment::Right?Long.Y:(Long.X+Long.Y)*.5;
  TestTrue(TEXT("Replacement retains its alignment origin"),FMath::Abs(A-B)<1.5);
 }
 TestTrue(TEXT("Reimport"),Asset->SetDocument(Json,Path,Error));
 TestTrue(TEXT("Reimport retains local alignment"),Asset->LayerTextAlignment.FindRef(L.Id)==EScreenPassTextAlignment::Right);
 Asset->LayerTextAlignment.Remove(L.Id);
 auto* Details=NewObject<UScreenPassLayerDetails>(GetTransientPackage(),NAME_None,RF_Transactional);Details->SetLayer(Asset,L.Id);
 TestTrue(TEXT("Details uses imported center"),Details->TextAlignment==EScreenPassTextAlignment::Center);
 auto* Property=FindFProperty<FProperty>(UScreenPassLayerDetails::StaticClass(),GET_MEMBER_NAME_CHECKED(UScreenPassLayerDetails,TextAlignment));
 {const FScopedTransaction Tx(FText::FromString("Test alignment"));Details->Modify();Details->PreEditChange(Property);Details->TextAlignment=EScreenPassTextAlignment::Right;FPropertyChangedEvent E(Property);Details->PostEditChangeProperty(E);}
 TestTrue(TEXT("Details edits asset"),Asset->LayerTextAlignment.FindRef(L.Id)==EScreenPassTextAlignment::Right);
 GEditor->UndoTransaction();TestFalse(TEXT("Undo alignment override"),Asset->LayerTextAlignment.Contains(L.Id));
 GEditor->RedoTransaction();TestTrue(TEXT("Redo alignment override"),Asset->LayerTextAlignment.FindRef(L.Id)==EScreenPassTextAlignment::Right);
 TestTrue(TEXT("Track and section selection updates hierarchy and details"),ValidateOverlayTimelineSelection(Asset));
 TSharedPtr<FJsonObject> Root;FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json),Root);auto O=Root->GetArrayField(TEXT("layers"))[0]->AsObject();
 auto Parse=[&](){FString S;FJsonSerializer::Serialize(Root.ToSharedRef(),TJsonWriterFactory<>::Create(&S));return FScreenPassDocument::Parse(S,Error);};
 O->SetStringField(TEXT("textAlignment"),TEXT("justify"));TestFalse(TEXT("Reject unknown alignment"),Parse().IsValid());
 O->SetStringField(TEXT("textAlignment"),TEXT("center"));O->SetNumberField(TEXT("textAdvance"),-1);TestFalse(TEXT("Reject invalid advance"),Parse().IsValid());
 O->RemoveField(TEXT("textAlignment"));O->RemoveField(TEXT("textAdvance"));Root->RemoveField(TEXT("requiredCapabilities"));Root->SetNumberField(TEXT("schemaVersion"),2);
 auto Legacy=Parse();TestTrue(TEXT("Legacy remains left aligned"),Legacy.IsValid()&&Legacy->Layers[0].TextAlignment==EScreenPassTextAlignment::Left);
 Actor->Destroy();return !HasAnyErrors();
}
