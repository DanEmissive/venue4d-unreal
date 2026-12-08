#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/ScopeExit.h"
#include "ScreenPassTestPaths.h"
#include "ScreenPassTextureActor.h"
#include "ScreenPassAsset.h"
#include "Engine/World.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Editor.h"
#include "RenderingThread.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScreenPassUppercaseTest,"Venue4DScreenPass.ForceUppercase",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FScreenPassUppercaseTest::RunTest(const FString&){
 FString Json,Error;const FString Path=ScreenPassFixtureDir()/TEXT("AE/Exports/T00001_TitleSlam_MASTER_2048x2048_5994_v001.v4do");
 FFileHelper::LoadFileToString(Json,*Path);auto* Asset=NewObject<UScreenPassAsset>();if(!TestTrue(TEXT("Import fixture"),Asset->SetDocument(Json,Path,Error)))return false;
 const auto* Layer=Asset->GetDocument()->Layers.FindByPredicate([](const auto& L){return L.IsText;});if(!Layer)return false;
 const FString Id=Layer->Id,Name=Layer->Name;
 auto* A=GEditor->GetEditorWorldContext().World()->SpawnActor<AScreenPassTextureActor>();ON_SCOPE_EXIT{A->Destroy();};A->Overlay=Asset;A->Time=4;A->Resolution=FIntPoint(512);
 TestTrue(TEXT("Imported graphics default to uppercase"),A->ForceUppercase);
 TestEqual(TEXT("Authored text"),A->ResolveLayerText(Id,Name,TEXT("Mixed 12:34!")),FString(TEXT("MIXED 12:34!")));
 Asset->LayerText.Add(Id,TEXT("Asset edit"));TestEqual(TEXT("Asset edit"),A->ResolveLayerText(Id,Name,TEXT("ae")),FString(TEXT("ASSET EDIT")));
 A->DataOverlay=Asset;A->ResolvedData.Text.Add(Id,TEXT("Bound team"));TestEqual(TEXT("Live bound text"),A->ResolveLayerText(Id,Name,TEXT("ae")),FString(TEXT("BOUND TEAM")));
 A->TextOverrides.Add(Id,TEXT("Manual team"));TestEqual(TEXT("Manual override wins"),A->ResolveLayerText(Id,Name,TEXT("ae")),FString(TEXT("MANUAL TEAM")));
 A->ForceUppercase=false;TestEqual(TEXT("Disable preserves casing"),A->ResolveLayerText(Id,Name,TEXT("ae")),FString(TEXT("Manual team")));
 Asset->SetDocument(Json,Path,Error);TestFalse(TEXT("Reimport preserves actor opt-out"),A->ForceUppercase);
 auto Read=[&](){A->RefreshTexture();FlushRenderingCommands();TArray<FColor> Pixels;FReadSurfaceDataFlags Flags(RCM_UNorm);Flags.SetLinearToGamma(false);A->OutputTexture->GameThread_GetRenderTargetResource()->ReadPixels(Pixels,Flags);return Pixels;};
 A->ForceUppercase=true;A->TextOverrides[Id]=TEXT("Wide team");const auto Forced=Read();
 TestEqual(TEXT("Source override is not rewritten"),A->TextOverrides[Id],FString(TEXT("Wide team")));
 A->ForceUppercase=false;const auto Mixed=Read();TestTrue(TEXT("Toggle changes rendered glyphs"),Forced!=Mixed);
 A->TextOverrides[Id]=TEXT("WIDE TEAM");TestTrue(TEXT("Forced text shapes and aligns like explicit uppercase"),Forced==Read());
 A->TextOverrides[Id]=TEXT("");A->ForceUppercase=true;TestTrue(TEXT("Empty override still clears text"),A->ResolveLayerText(Id,Name,TEXT("ae")).IsEmpty());
 return !HasAnyErrors();
}
