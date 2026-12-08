#include "Misc/AutomationTest.h"
#include "ScreenPassTestPaths.h"
#include "ScreenPassTextureActor.h"
#include "ScreenPassAsset.h"
#include "SScreenPass.h"
#include "Editor.h"
#include "Engine/World.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Components/PostProcessComponent.h"
#include "Slate/WidgetRenderer.h"
#include "RenderingThread.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScreenPassTextureOutputTest,"Venue4DScreenPass.TextureOutput",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FScreenPassTextureOutputTest::RunTest(const FString&){
 FString Json,Error;const auto Path=ScreenPassFixtureDir()/TEXT("Mattes/alpha.v4do");FFileHelper::LoadFileToString(Json,*Path);
 auto* Asset=NewObject<UScreenPassAsset>();if(!TestTrue(TEXT("Matte fixture loads"),Asset->SetDocument(Json,Path,Error)))return false;
 auto* World=GEditor->GetEditorWorldContext().World();auto* A=World->SpawnActor<AScreenPassTextureActor>();A->Overlay=Asset;A->Resolution=FIntPoint(256,256);A->Time=.5;A->Visible=true;A->ShowFrameGuides=true;
 auto Read=[](UTextureRenderTarget2D* Target){FlushRenderingCommands();TArray<FColor> P;FReadSurfaceDataFlags F(RCM_UNorm);F.SetLinearToGamma(false);Target->GameThread_GetRenderTargetResource()->ReadPixels(P,F);return P;};
 A->RefreshTexture();auto Actual=Read(A->OutputTexture);FWidgetRenderer Renderer(false,true);auto W=SNew(SScreenPass).Actor(A);auto* Direct=Renderer.DrawWidget(W,FVector2D(256));TestTrue(TEXT("Texture matches direct compositor including matte and excludes guides"),Actual==Read(Direct));
 TestFalse(TEXT("Texture actor never enters screen output"),A->UsesScreenSpace());
 auto* B=World->SpawnActor<AScreenPassTextureActor>();B->Overlay=Asset;B->Resolution=FIntPoint(256);B->Time=0;B->RefreshTexture();TestTrue(TEXT("Independent players have independent targets"),A->OutputTexture!=B->OutputTexture);auto Other=Read(B->OutputTexture);
 A->Time=1;A->RefreshTexture();TestTrue(TEXT("Other player's texture is unchanged"),Other==Read(B->OutputTexture));
 A->Visible=false;A->RefreshTexture();bool Nonzero=false;for(auto P:Read(A->OutputTexture))Nonzero|=P.A!=0;TestFalse(TEXT("Clip exit clears texture alpha"),Nonzero);
 A->Visible=true;A->Time=.5;A->UpdateOutput();TestTrue(TEXT("Backward scrub restores rendered artwork"),Actual==Read(A->OutputTexture));
 A->Resolution=FIntPoint(128);A->RefreshTexture();TestEqual(TEXT("Target resize"),A->OutputTexture->SizeX,128);
 A->Destroy();B->Destroy();return !HasAnyErrors();
}
#include "Engine/SceneCapture2D.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Materials/Material.h"
#include "AssetCompilingManager.h"
#include "ShaderCompiler.h"
#include "ImageUtils.h"
#include "Tests/AutomationEditorCommon.h"
// Venue4DScreenPass.TextureSurface (the overlay on a real mesh through a material instance) is rebuilt with the
// material-instance target list in phase 2 of the migration.

