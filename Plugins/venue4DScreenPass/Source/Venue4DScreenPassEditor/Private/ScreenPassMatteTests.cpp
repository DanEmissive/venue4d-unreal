#include "Misc/AutomationTest.h"
#include "ScreenPassTestPaths.h"
#include "ScreenPassDocument.h"
#include "ScreenPassAsset.h"
#include "ScreenPassActor.h"
#include "SScreenPass.h"
#include "Tests/AutomationEditorCommon.h"
#include "Engine/World.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Slate/WidgetRenderer.h"
#include "RenderingThread.h"
#include "AssetCompilingManager.h"
#include "ShaderCompiler.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "ImageUtils.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScreenPassMatteTest,"Venue4DScreenPass.AlphaMattes",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FScreenPassMatteTest::RunTest(const FString&){
 const FString Dir=ScreenPassFixtureDir()/TEXT("Mattes");FString Json,Error;
 FFileHelper::LoadFileToString(Json,*(Dir/TEXT("alpha.v4do")));
 auto D=FScreenPassDocument::Parse(Json,Error);if(!TestTrue(TEXT("AE alpha fixture parses"),D.IsValid()))return false;
 const auto* Target=D->Layers.FindByPredicate([](const auto& L){return !L.MatteId.IsEmpty();});
 if(!TestNotNull(TEXT("Matte relationship imported"),Target))return false;
 const auto* Matte=D->Layers.FindByPredicate([&](const auto& L){return L.Id==Target->MatteId;});
 TestTrue(TEXT("Disabled AE source remains available but hidden"),Matte&&Matte->MatteOnly);
 TestEqual(TEXT("Original matte position keys retained"),Matte->Curves[0].Keys.Num(),2);
 TSharedPtr<FJsonObject> Root;FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json),Root);
 auto Obj=Root->GetArrayField(TEXT("layers"))[0]->AsObject();auto Relation=Obj->GetObjectField(TEXT("matte"));
 auto Serialize=[&](){FString Out;FJsonSerializer::Serialize(Root.ToSharedRef(),TJsonWriterFactory<>::Create(&Out));return Out;};
 Relation->SetStringField(TEXT("mode"),TEXT("luma"));TestFalse(TEXT("Luma rejected"),FScreenPassDocument::Parse(Serialize(),Error).IsValid());Relation->SetStringField(TEXT("mode"),TEXT("alpha"));
 Relation->SetStringField(TEXT("layerId"),TEXT("missing"));TestFalse(TEXT("Missing matte rejected"),FScreenPassDocument::Parse(Serialize(),Error).IsValid());
 Relation->SetStringField(TEXT("layerId"),Target->Id);TestFalse(TEXT("Self matte rejected"),FScreenPassDocument::Parse(Serialize(),Error).IsValid());
 auto* World=FAutomationEditorCommonUtils::CreateNewMap();auto* Actor=World->SpawnActor<AScreenPassActor>();
 auto* Asset=NewObject<UScreenPassAsset>();Actor->Overlay=Asset;
 if(!TestNotNull(TEXT("Cook-referenced matte material exists"),Actor->MatteMaterial.Get())){Actor->Destroy();return false;}
 FAssetCompilingManager::Get().FinishAllCompilation();GShaderCompilingManager->FinishAllCompilation();
 auto Widget=SNew(SScreenPass).Actor(Actor);FWidgetRenderer Renderer(false,true);
 FString Reference;FFileHelper::LoadFileToString(Reference,*(Dir/TEXT("AEMattePixels.json")));TSharedPtr<FJsonObject> Expected;
 if(!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Reference),Expected)){Actor->Destroy();return false;}
 FString Current;double Time=-1;TArray<FColor> Pixels;
 for(auto& Value:Expected->GetArrayField(TEXT("samples"))){auto Row=Value->AsObject();const FString File=Row->GetStringField(TEXT("fixture"));const double T=Row->GetNumberField(TEXT("time"));
  if(File!=Current){Current=File;Time=-1;FFileHelper::LoadFileToString(Json,*(Dir/File));if(!TestTrue(TEXT("Fixture import"),Asset->SetDocument(Json,Dir/File,Error)))break;}
  if(Time!=T){Time=T;Actor->Time=T;

   auto* RT=Renderer.DrawWidget(Widget,FVector2D(64));FlushRenderingCommands();FReadSurfaceDataFlags Flags(RCM_UNorm);Flags.SetLinearToGamma(false);RT->GameThread_GetRenderTargetResource()->ReadPixels(Pixels,Flags);
   if(T==0){TArray64<uint8> PNG;FImageUtils::PNGCompressImageArray(64,64,Pixels,PNG);FFileHelper::SaveArrayToFile(PNG,*(FPaths::ProjectSavedDir()/TEXT("Validation")/(File+TEXT(".png"))));}
  }
  if(!TestEqual(TEXT("Rendered pixel count"),Pixels.Num(),4096))break;
  const int32 X=Row->GetIntegerField(TEXT("x")),Y=Row->GetIntegerField(TEXT("y"));const auto P=Pixels[Y*64+X];const auto& RGBA=Row->GetArrayField(TEXT("rgba"));
  const double Alpha=RGBA[3]->AsNumber();bool Edge=false;Row->TryGetBoolField(TEXT("edgeSample"),Edge);
  // AE and the box-filtered Slate matte have different diagonal-edge kernels. Keep this limit explicit.
  const double AlphaTolerance=Edge?.025:.009,ColorTolerance=Edge?.025:.012;
  TestTrue(FString::Printf(TEXT("AE alpha %s t=%.2f (%d,%d): got %d expected %.3f"),*File,T,X,Y,P.A,Alpha),FMath::Abs(P.A/255.-Alpha)<AlphaTolerance);
  // AE sampleImage returns straight RGBA; Slate's render target contains premultiplied RGB.
  TestTrue(TEXT("Premultiplied red matches AE"),FMath::Abs(P.R/255.-RGBA[0]->AsNumber()*Alpha)<ColorTolerance);
  TestTrue(TEXT("Premultiplied green matches AE"),FMath::Abs(P.G/255.-RGBA[1]->AsNumber()*Alpha)<ColorTolerance);
  TestTrue(TEXT("Premultiplied blue matches AE"),FMath::Abs(P.B/255.-RGBA[2]->AsNumber()*Alpha)<ColorTolerance);
 }
 // Reimport on the same widget must rebuild relationships/resources, including after a failed import.
 const auto Previous=Asset->GetDocument();TestFalse(TEXT("Invalid matte reimport fails"),Asset->SetDocument(Serialize(),TEXT("invalid"),Error));TestTrue(TEXT("Failed import keeps old document"),Asset->GetDocument()==Previous);
 Actor->Time=0;Actor->Visible=false;auto* Hidden=Renderer.DrawWidget(Widget,FVector2D(64));FlushRenderingCommands();Pixels.Reset();FReadSurfaceDataFlags Flags(RCM_UNorm);Flags.SetLinearToGamma(false);Hidden->GameThread_GetRenderTargetResource()->ReadPixels(Pixels,Flags);bool Any=false;for(auto P:Pixels)Any|=P.A!=0;TestFalse(TEXT("Hidden clip has no stale matte pixels"),Any);
 Actor->Destroy();return !HasAnyErrors();
}

