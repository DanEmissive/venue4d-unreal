#include "Misc/AutomationTest.h"
#include "ScreenPassTestPaths.h"
#include "ScreenPassAsset.h"
#include "ScreenPassActor.h"
#include "SScreenPass.h"
#include "Editor.h"
#include "Engine/World.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Slate/WidgetRenderer.h"
#include "Widgets/Images/SImage.h"
#include "RenderingThread.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ImageUtils.h"
namespace {
TArray<FColor> CaptureOverlayPreview(FWidgetRenderer& Renderer,TSharedRef<SWidget> Widget){
 auto* RT=Renderer.DrawWidget(Widget,FVector2D(256));FlushRenderingCommands();TArray<FColor> P;FReadSurfaceDataFlags Flags(RCM_UNorm);Flags.SetLinearToGamma(false);RT->GameThread_GetRenderTargetResource()->ReadPixels(P,Flags);return P;
}
void SaveOverlayPreview(const TArray<FColor>& Pixels,const FString& Name){const auto Dir=FPaths::ProjectSavedDir()/TEXT("Validation/SelectionPreview");IFileManager::Get().MakeDirectory(*Dir,true);TArray64<uint8> PNG;FImageUtils::PNGCompressImageArray(256,256,Pixels,PNG);FFileHelper::SaveArrayToFile(PNG,*(Dir/Name));}
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScreenPassSelectionPreviewTest,"Venue4DScreenPass.SelectionPreview",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FScreenPassSelectionPreviewTest::RunTest(const FString&){
 auto* Asset=NewObject<UScreenPassAsset>();FString Json,Error;FFileHelper::LoadFileToString(Json,*(ScreenPassFixtureDir()/TEXT("Mattes/alpha.v4do")));
 if(!TestTrue(TEXT("Load matte fixture"),Asset->SetDocument(Json,TEXT("selection test"),Error)))return false;
 auto* Actor=GEditor->GetEditorWorldContext().World()->SpawnActor<AScreenPassActor>();Actor->Overlay=Asset;Actor->Time=.5;Actor->ShowFrameGuides=false;
 FString Selected;for(const auto& L:Asset->GetDocument()->Layers)if(L.MatteOnly)Selected=L.Id;
 TestFalse(TEXT("Has hidden matte source"),Selected.IsEmpty());
 FWidgetRenderer Renderer(false,true);
 auto Widget=SNew(SScreenPass).Actor(Actor).EditorGuides(true).GuideLayer_Lambda([&]{return Selected;});
 auto Plain=SNew(SScreenPass).Actor(Actor);
 auto Original=CaptureOverlayPreview(Renderer,Plain);auto Guides=CaptureOverlayPreview(Renderer,Widget);
 auto BlueCount=[](const TArray<FColor>& P){int32 N=0;for(auto C:P)if(C.B>200&&C.G>100&&C.R<30)++N;return N;};
 TestTrue(TEXT("Hidden matte has visible bounds"),BlueCount(Guides)>20);TestTrue(TEXT("Selection changes preview"),Guides!=Original);SaveOverlayPreview(Guides,TEXT("HiddenMatte.png"));
 auto RuntimeGuide=SNew(SScreenPass).Actor(Actor).GuideLayer(Selected);TestTrue(TEXT("Runtime never draws selection"),CaptureOverlayPreview(Renderer,RuntimeGuide)==Original);
 const auto Matte=Selected;Selected.Reset();TestTrue(TEXT("Deselect clears without scrubbing"),CaptureOverlayPreview(Renderer,Widget)==Original);
 Selected=Matte;Actor->Time=3;TestTrue(TEXT("Selection survives outside layer interval"),BlueCount(CaptureOverlayPreview(Renderer,Widget))>20);
 Actor->Destroy();return !HasAnyErrors();
}
