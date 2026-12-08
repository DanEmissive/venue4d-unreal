#include "Misc/AutomationTest.h"
#include "ScreenPassTestPaths.h"
#include "ScreenPassFrameLayout.h"
#include "SScreenPass.h"
#include "ScreenPassActor.h"
#include "ScreenPassAsset.h"
#include "Editor.h"
#include "Engine/World.h"
#include "Slate/WidgetRenderer.h"
#include "Engine/TextureRenderTarget2D.h"
#include "RenderingThread.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScreenPassFrameTest,"Venue4DScreenPass.FrameAndGuides",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FScreenPassFrameTest::RunTest(const FString&){
 auto Square=FScreenPassFrameLayout::Make(FSlateRect(0,0,2048,2048),FVector2D(2048),FVector2D(1440,1200),false);
 TestEqual(TEXT("Exact title-safe left margin"),Square.TitleSafe.Left,304.f);TestEqual(TEXT("Exact title-safe top margin"),Square.TitleSafe.Top,424.f);
 auto Letterbox=FScreenPassFrameLayout::Make(FSlateRect(240,0,1680,1080),FVector2D(2048),FVector2D(1440,1200),false);
 TestEqual(TEXT("Contain uses camera frame, not surrounding bars"),Letterbox.Content.Left,420.f);TestEqual(TEXT("Contain square width"),Letterbox.Content.Right-Letterbox.Content.Left,1080.f);
 auto Cover=FScreenPassFrameLayout::Make(FSlateRect(240,0,1680,1080),FVector2D(2048),FVector2D(1440,1200),true);
 TestEqual(TEXT("Cover fills camera frame"),Cover.Content.Left,240.f);TestEqual(TEXT("Cover crops symmetrically"),Cover.Content.Top,-180.f);
 FString Json,Error;FFileHelper::LoadFileToString(Json,*(ScreenPassFixtureDir()/TEXT("OriginalKeys/screenpass.v4do")));
 auto* Asset=NewObject<UScreenPassAsset>();if(!Asset->SetDocument(Json,TEXT("Transient guides"),Error))return false;
 auto* Actor=GEditor->GetEditorWorldContext().World()->SpawnActor<AScreenPassActor>();Actor->Overlay=Asset;Actor->Visible=false;Actor->ShowFrameGuides=true;
 auto Guide=SNew(SScreenPass).Actor(Actor).EditorGuides(true);auto Runtime=SNew(SScreenPass).Actor(Actor);
 FWidgetRenderer Renderer(false,true);
 auto Capture=[&](TSharedRef<SWidget> W){TArray<FColor> Pixels;auto* Target=Renderer.DrawWidget(W,FVector2D(1024));FlushRenderingCommands();if(Target){FReadSurfaceDataFlags Flags(RCM_UNorm);Flags.SetLinearToGamma(false);Target->GameThread_GetRenderTargetResource()->ReadPixels(Pixels,Flags);}return Pixels;};
 auto Pixels=Capture(Guide);if(!TestEqual(TEXT("Guide capture"),Pixels.Num(),1024*1024)){Actor->Destroy();return false;}
 auto RedNear=[&](int32 X,int32 Y){for(int32 J=FMath::Max(0,Y-2);J<=FMath::Min(1023,Y+2);++J)for(int32 I=FMath::Max(0,X-2);I<=FMath::Min(1023,X+2);++I){auto P=Pixels[J*1024+I];if(P.R>50&&P.G<10&&P.B<10)return true;}return false;};
 TestTrue(TEXT("Outer red frame visible with hidden clip"),RedNear(0,512));
 TestTrue(TEXT("1440-wide title safe left"),RedNear(152,512));TestTrue(TEXT("1440-wide title safe right"),RedNear(872,512));
 TestTrue(TEXT("1200-high title safe top"),RedNear(512,212));TestTrue(TEXT("1200-high title safe bottom"),RedNear(512,812));
 TArray64<uint8> PNG;FImageUtils::PNGCompressImageArray(1024,1024,Pixels,PNG);FFileHelper::SaveArrayToFile(PNG,*(FPaths::ProjectSavedDir()/TEXT("Validation/ScreenPassFrameGuides.png")));
 auto HasPixels=[](const TArray<FColor>& P){for(auto C:P)if(C.A>0)return true;return false;};
 TestFalse(TEXT("Guides excluded from runtime output"),HasPixels(Capture(Runtime)));
 Actor->ShowFrameGuides=false;TestFalse(TEXT("Actor toggle hides guides"),HasPixels(Capture(Guide)));
 Actor->Visible=true;Actor->Time=2;
 TestTrue(TEXT("Same frame has identical editor/runtime rendering"),Capture(Guide)==Capture(Runtime));
 Actor->Destroy();return !HasAnyErrors();
}
