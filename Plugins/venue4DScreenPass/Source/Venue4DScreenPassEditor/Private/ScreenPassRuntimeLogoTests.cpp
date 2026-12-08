#include "Misc/AutomationTest.h"
#include "ScreenPassImageCache.h"
#include "ScreenPassImageSource.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "ScreenPassTestPaths.h"
#include "HAL/PlatformTime.h"
#include "UObject/StrongObjectPtr.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScreenPassRuntimeLogoTest,"Venue4DScreenPass.RuntimeLogoCache",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
class FWaitForScreenPassLogo final:public IAutomationLatentCommand {
 FAutomationTestBase* Test;TStrongObjectPtr<UTexture2D> Texture;double Deadline;
public:
 FWaitForScreenPassLogo(FAutomationTestBase* T,UTexture2D* Image):Test(T),Texture(Image),Deadline(FPlatformTime::Seconds()+15){}
 virtual bool Update() override {
  FString Status;auto* Cache=GEngine->GetEngineSubsystem<UScreenPassImageCache>();auto* Ready=Cache->Request(Texture.Get(),Status);
  if(Ready){Test->TestTrue(TEXT("Runtime transient logo becomes ready"),Ready->IsReady());Test->TestTrue(TEXT("Prepared logo retains runtime texture"),Ready->Image==Texture.Get());Test->TestTrue(TEXT("Repeated request reuses cached preparation"),Cache->Request(Texture.Get(),Status)==Ready);return true;}
  if(FPlatformTime::Seconds()>Deadline){Test->AddError(TEXT("Runtime logo preparation timed out: ")+Status);return true;}return false;
 }
};
bool FScreenPassRuntimeLogoTest::RunTest(const FString&){
 // Match the roster loader's import API, not an editor-imported Texture asset.
 auto* Image=FImageUtils::ImportFileAsTexture2D(ScreenPassFixtureDir()/TEXT("Bindings/runtime-logo.png"));
 if(!TestNotNull(TEXT("Roster-style transient texture loads"),Image))return false;
 FString Status;auto* Cache=GEngine->GetEngineSubsystem<UScreenPassImageCache>();
 TestNull(TEXT("First request defers contour work"),Cache->Request(Image,Status));
 ADD_LATENT_AUTOMATION_COMMAND(FWaitForScreenPassLogo(this,Image));return true;
}
