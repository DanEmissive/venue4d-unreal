#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/ScopeExit.h"
#include "ScreenPassTestPaths.h"
#include "ScreenPassBindingTestProvider.h"
#include "ScreenPassActor.h"
#include "ScreenPassAsset.h"
#include "ScreenPassRuntimeSettings.h"
#include "Materials/MaterialParameterCollection.h"
#include "Editor.h"
#include "Engine/World.h"
#include "ScreenPassTextureActor.h"
#include "Engine/TextureRenderTarget2D.h"
#include "RenderingThread.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScreenPassBindingTest,"Venue4DScreenPass.DataBindings",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FScreenPassBindingTest::RunTest(const FString&){
 FString Json,Error;const auto Path=ScreenPassFixtureDir()/TEXT("AE/Exports/T00001_TitleSlam_MASTER_2048x2048_5994_v001.v4do");
 if(!FFileHelper::LoadFileToString(Json,*Path))return false;
 auto* Asset=NewObject<UScreenPassAsset>();if(!TestTrue(TEXT("Load fixture"),Asset->SetDocument(Json,Path,Error)))return false;
 const auto* Text=Asset->GetDocument()->Layers.FindByPredicate([](const auto& L){return L.IsText;});if(!Text)return false;
 const FString Id=Text->Id,Name=Text->Name;
 const FString TokenName=TEXT("Title [data.line1] [fill=TeamA_Text]");
 Json=Json.Replace(*Name,*TokenName);
 if(!TestTrue(TEXT("Parse token fixture"),Asset->SetDocument(Json,Path,Error)))return false;
 const auto* Layer=Asset->GetDocument()->Layers.FindByPredicate([&](const auto& L){return L.Id==Id;});
 TestEqual(TEXT("Data token parsed once"),Layer->DataPath,FString(TEXT("data.line1")));
 TestEqual(TEXT("Fill token parsed alongside data token"),Layer->ColorParameter,FString(TEXT("TeamA_Text")));
 auto* Settings=GetMutableDefault<UScreenPassRuntimeSettings>();const auto OldColors=Settings->TeamColors;
 ON_SCOPE_EXIT {Settings->TeamColors=OldColors;};
 auto* Colors=NewObject<UMaterialParameterCollection>();FCollectionVectorParameter P;P.ParameterName=TEXT("TeamA_Text");P.DefaultValue=FLinearColor(FColor(200,16,46));Colors->VectorParameters.Add(P);Colors->PostEditChange();Settings->TeamColors=Colors;
 auto* A=GEditor->GetEditorWorldContext().World()->SpawnActor<AScreenPassActor>();ON_SCOPE_EXIT {A->Destroy();};
 A->Overlay=Asset;auto* Provider=NewObject<UScreenPassBindingTestProvider>(A);Provider->Values.Add(TEXT("data.line1"),TEXT("FIRST"));Provider->Values.Add(TEXT("data.line2"),TEXT("SECOND"));A->DataProvider=Provider;
 A->RefreshBindings();TestTrue(TEXT("Editor defaults to authored content"),A->ResolvedData.Text.IsEmpty());
 A->PreviewData=true;A->RefreshBindings();TestEqual(TEXT("AE token resolves"),A->ResolvedData.Text.FindRef(Id),FString(TEXT("FIRST")));
 const auto Color=A->ResolvedData.Colors.FindRef(Id);TestTrue(TEXT("Linear MPC converts to display C8102E"),FMath::Abs(Color.R*255-200)<=1&&FMath::Abs(Color.G*255-16)<=1&&FMath::Abs(Color.B*255-46)<=1);
 const int32 Revision=A->BindingRevision;A->RefreshBindings();TestEqual(TEXT("Unchanged data does not rebuild snapshot"),A->BindingRevision,Revision);
 A->TextBindingOverrides.Add(Id,TEXT("data.line2"));A->RefreshBindings();TestEqual(TEXT("Actor binding overrides AE token"),A->ResolvedData.Text.FindRef(Id),FString(TEXT("SECOND")));
 Provider->Values[TEXT("data.line2")]=TEXT("");A->RefreshBindings();TestTrue(TEXT("Empty text is present and clears field"),A->ResolvedData.Text.Contains(Id)&&A->ResolvedData.Text[Id].IsEmpty());
 A->TextBindingOverrides[Id]=TEXT("");A->RefreshBindings();TestFalse(TEXT("Unbound explicitly disables default token"),A->ResolvedData.Text.Contains(Id));
 A->TextBindingOverrides.Remove(Id);A->RefreshBindings();TestEqual(TEXT("Removing override inherits template again"),A->ResolvedData.Text.FindRef(Id),FString(TEXT("FIRST")));
 A->ColorOverrides.Add(Id,FLinearColor::Blue);TestEqual(TEXT("Manual color wins over bound value"),A->ResolveLayerColor(Id,TokenName,FLinearColor::White),FLinearColor::Blue);
 A->Time=3.25f;Provider->Values[TEXT("data.line1")]=TEXT("LIVE");A->UpdateOutput();TestEqual(TEXT("Playback refresh updates immediately"),A->ResolvedData.Text.FindRef(Id),FString(TEXT("LIVE")));TestEqual(TEXT("Data update preserves animation time"),A->Time,3.25f);
 Asset->ColorBindings.Add(Id,TEXT("MissingParameter"));A->ColorOverrides.Reset();A->RefreshBindings();TestEqual(TEXT("Missing color does not suppress valid text"),A->ResolvedData.Text.FindRef(Id),FString(TEXT("LIVE")));TestFalse(TEXT("Missing color falls back"),A->ResolvedData.Colors.Contains(Id));
 // Check the rendered bytes, not only the intermediate binding value.
 FString SolidJson;const FString SolidPath=ScreenPassFixtureDir()/TEXT("Bindings/color.v4do");
 FFileHelper::LoadFileToString(SolidJson,*SolidPath);auto* Solid=NewObject<UScreenPassAsset>();
 if(TestTrue(TEXT("Color fixture loads"),Solid->SetDocument(SolidJson,SolidPath,Error))){
  auto* Surface=GEditor->GetEditorWorldContext().World()->SpawnActor<AScreenPassTextureActor>();
  Surface->Overlay=Solid;Surface->Resolution=FIntPoint(64);Surface->Time=.5;Surface->PreviewData=true;Surface->RefreshTexture();FlushRenderingCommands();
  TArray<FColor> Pixels;FReadSurfaceDataFlags Flags(RCM_UNorm);Flags.SetLinearToGamma(false);
  Surface->OutputTexture->GameThread_GetRenderTargetResource()->ReadPixels(Pixels,Flags);
  const FColor Pixel=Pixels.IsValidIndex(32*64+32)?Pixels[32*64+32]:FColor::Transparent;
  TestTrue(FString::Printf(TEXT("Rendered MPC color C8102E (+/-1), actual %s"),*Pixel.ToHex()),FMath::Abs(int(Pixel.R)-200)<=1&&FMath::Abs(int(Pixel.G)-16)<=1&&FMath::Abs(int(Pixel.B)-46)<=1&&Pixel.A==255);
  Solid->Graded=true;TestFalse(TEXT("Graded overlay bypasses screen-space output"),[&]{A->Overlay=Solid;return A->UsesScreenSpace();}());
  Surface->Destroy();
 }
 FString ImageJson;const FString ImagePath=ScreenPassFixtureDir()/TEXT("Mattes/png.v4do");FFileHelper::LoadFileToString(ImageJson,*ImagePath);
 auto* ImageAsset=NewObject<UScreenPassAsset>();
 if(TestTrue(TEXT("Image binding fixture loads"),ImageAsset->SetDocument(ImageJson,ImagePath,Error))){
  const auto* ImageLayer=ImageAsset->GetDocument()->Layers.FindByPredicate([](const auto& L){return L.IsImage;});
  if(TestNotNull(TEXT("Image layer present"),ImageLayer)){
   const FString ImageId=ImageLayer->Id;ImageAsset->ImageBindings.Add(ImageId,TEXT("data.missingLogo"));
   auto* GameWorld=UWorld::CreateWorld(EWorldType::Game,false);auto* GameActor=GameWorld->SpawnActor<AScreenPassActor>();
   GameActor->Overlay=ImageAsset;GameActor->DataProvider=Provider;GameActor->RefreshBindings();
   TestTrue(TEXT("Missing live logo hides the layer"),GameActor->HiddenBoundLayers.Contains(ImageId));
   TestFalse(TEXT("Missing logo does not use stale resolved texture"),GameActor->ResolvedData.Images.Contains(ImageId));
   GameActor->Destroy();GameWorld->DestroyWorld(false);
  }
 }
 return !HasAnyErrors();
}
