#include "Misc/AutomationTest.h"
#include "ScreenPassTestPaths.h"
#include "ScreenPassImageSource.h"
#include "ScreenPassAsset.h"
#include "ScreenPassActor.h"
#include "ScreenPassAnimation.h"
#include "SScreenPass.h"
#include "Editor.h"
#include "Engine/World.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Slate/WidgetRenderer.h"
#include "RenderingThread.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
namespace {
TArray<FColor> Ring(){TArray<FColor> P;P.Init(FColor::Transparent,32*32);for(int32 Y=8;Y<24;++Y)for(int32 X=8;X<24;++X)if(X<12||X>=20||Y<12||Y>=20)P[Y*32+X]=FColor(128,64,32,255);return P;}
FString Fixture(const FString& Mode,const FString& Contours=TEXT("all")){
 auto R=MakeShared<FJsonObject>();R->SetNumberField(TEXT("schemaVersion"),3);R->SetStringField(TEXT("profile"),TEXT("venue-overlay-prototype-1"));R->SetNumberField(TEXT("width"),64);R->SetNumberField(TEXT("height"),64);R->SetNumberField(TEXT("pixelAspect"),1);R->SetNumberField(TEXT("frameRate"),1);R->SetNumberField(TEXT("duration"),1);
 R->SetArrayField(TEXT("requiredCapabilities"),{MakeShared<FJsonValueString>(TEXT("shared-image-effects-v1"))});
 auto V=[](double X,double Y)->TSharedPtr<FJsonValue>{return MakeShared<FJsonValueArray>(TArray<TSharedPtr<FJsonValue>>{MakeShared<FJsonValueNumber>(X),MakeShared<FJsonValueNumber>(Y)});};
 auto L=MakeShared<FJsonObject>();L->SetStringField(TEXT("id"),TEXT("logo"));L->SetStringField(TEXT("name"),TEXT("Logo"));L->SetStringField(TEXT("kind"),TEXT("image"));L->SetStringField(TEXT("imageFile"),TEXT("logo.png"));L->SetField(TEXT("imageSize"),V(32,32));L->SetNumberField(TEXT("inTime"),0);L->SetNumberField(TEXT("outTime"),1);
 for(const auto& Pair:TArray<TPair<FString,TSharedPtr<FJsonValue>>>{{TEXT("position"),V(16,16)},{TEXT("anchor"),V(0,0)},{TEXT("scale"),V(100,100)},{TEXT("rotation"),MakeShared<FJsonValueNumber>(0)},{TEXT("opacity"),MakeShared<FJsonValueNumber>(100)}})L->SetArrayField(Pair.Key,{Pair.Value,Pair.Value});
 auto FX=MakeShared<FJsonObject>();FX->SetStringField(TEXT("binding"),TEXT("Logo"));FX->SetStringField(TEXT("mode"),Mode);FX->SetNumberField(TEXT("width"),2);FX->SetStringField(TEXT("alignment"),TEXT("center"));FX->SetStringField(TEXT("contours"),Contours);FX->SetArrayField(TEXT("color"),{MakeShared<FJsonValueNumber>(0),MakeShared<FJsonValueNumber>(1),MakeShared<FJsonValueNumber>(0)});L->SetObjectField(TEXT("imageEffect"),FX);
 TArray<TSharedPtr<FJsonValue>> Curves;for(double Value:{16.,16.,100.,0.,0.,100.,100.,0.,100.}){auto C=MakeShared<FJsonObject>();C->SetNumberField(TEXT("defaultValue"),Value);C->SetArrayField(TEXT("keys"),{});auto Check=MakeShared<FJsonObject>();Check->SetNumberField(TEXT("time"),0);Check->SetNumberField(TEXT("value"),Value);C->SetArrayField(TEXT("checks"),{MakeShared<FJsonValueObject>(Check)});Curves.Add(MakeShared<FJsonValueObject>(C));}L->SetArrayField(TEXT("curves"),Curves);
 R->SetArrayField(TEXT("layers"),{MakeShared<FJsonValueObject>(L)});FString Json;FJsonSerializer::Serialize(R,TJsonWriterFactory<>::Create(&Json));return Json;
}
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScreenPassDistanceTest,"Venue4DScreenPass.ImageEffects.Preparation",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FScreenPassDistanceTest::RunTest(const FString&){
 auto Pixels=Ring();TArray<FColor> Field;FIntPoint Min,Max;FString Error;
 if(!TestTrue(TEXT("Prepare holed alpha"),PrepareOverlayImageDistance(32,32,Pixels,Field,Min,Max,Error)))return false;
 TestEqual(TEXT("Visible minimum"),Min,FIntPoint(8,8));TestEqual(TEXT("Visible maximum is exclusive"),Max,FIntPoint(24,24));
 auto Dist=[&](int32 X,int32 Y,bool Exterior){auto P=Field[(Y+128)*288+X+128];return ((Exterior?int32(P.B)*256+P.A:int32(P.R)*256+P.G)-32768)/16.f;};
 TestEqual(TEXT("Outer edge distance"),Dist(7,10,false),.5f);TestEqual(TEXT("Inner edge distance"),Dist(8,10,false),-.5f);
 TestTrue(TEXT("Hole outside all edges"),Dist(16,16,false)>0);TestTrue(TEXT("Exterior-only fills hole for distance"),Dist(16,16,true)<0);
 Pixels.Init(FColor::Transparent,32*32);TestFalse(TEXT("Empty alpha rejected"),PrepareOverlayImageDistance(32,32,Pixels,Field,Min,Max,Error));
 Pixels.Init(FColor::White,32*32);TestFalse(TEXT("Opaque image rejected"),PrepareOverlayImageDistance(32,32,Pixels,Field,Min,Max,Error));
 return !HasAnyErrors();
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScreenPassImageEffectsTest,"Venue4DScreenPass.ImageEffects.RenderAndSwap",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FScreenPassImageEffectsTest::RunTest(const FString&){
 const FString Dir=FPaths::ProjectSavedDir()/TEXT("Validation/ImageEffects");IFileManager::Get().MakeDirectory(*Dir,true);
 auto Pixels=Ring();TArray64<uint8> PNG;FImageUtils::PNGCompressImageArray(32,32,Pixels,PNG);FFileHelper::SaveArrayToFile(PNG,*(Dir/TEXT("logo.png")));
 FString Error;auto* Asset=NewObject<UScreenPassAsset>(GetTransientPackage(),NAME_None,RF_Transactional);
 if(!TestTrue(TEXT("Schema 3 import"),Asset->SetDocument(Fixture(TEXT("outline")),Dir/TEXT("fixture.v4do"),Error))){AddError(Error);return false;}
 auto* Actor=GEditor->GetEditorWorldContext().World()->SpawnActor<AScreenPassActor>();Actor->Overlay=Asset;Actor->Time=.5f;
 if(!TestNotNull(TEXT("Image effect material"),Actor->ImageEffectMaterial.Get())){Actor->Destroy();return false;}
 FWidgetRenderer Renderer(false,true);auto Widget=SNew(SScreenPass).Actor(Actor);
 auto Capture=[&](){TArray<FColor> Result;auto* Target=Renderer.DrawWidget(Widget,FVector2D(64));FlushRenderingCommands();FReadSurfaceDataFlags Flags(RCM_UNorm);Flags.SetLinearToGamma(false);Target->GameThread_GetRenderTargetResource()->ReadPixels(Result,Flags);return Result;};
 auto Frame=Capture();if(!TestEqual(TEXT("Capture size"),Frame.Num(),4096)){Actor->Destroy();return false;}
 auto At=[&](int32 X,int32 Y){return Frame[(Y+16)*64+X+16];};
 TestTrue(TEXT("Outer outline visible"),At(7,10).A>80);TestTrue(TEXT("Hole boundary outlined"),At(12,16).A>80);TestEqual(TEXT("Ring center transparent"),At(16,16).A,uint8(0));
 TestTrue(TEXT("Reimport exterior"),Asset->SetDocument(Fixture(TEXT("outline"),TEXT("exterior")),Dir/TEXT("fixture.v4do"),Error));Frame=Capture();TestEqual(TEXT("Exterior excludes hole boundary"),At(12,16).A,uint8(0));TestTrue(TEXT("Exterior keeps outer border"),At(7,10).A>80);
 TestTrue(TEXT("Reimport silhouette"),Asset->SetDocument(Fixture(TEXT("silhouette")),Dir/TEXT("fixture.v4do"),Error));Frame=Capture();TestTrue(TEXT("Silhouette is green"),At(9,9).G>200&&At(9,9).R<5);TestEqual(TEXT("Silhouette preserves holes"),At(16,16).A,uint8(0));
 // Compare the new original-image path against the existing PNG renderer, including midtones.
 FString OriginalJson=Fixture(TEXT("original"));TSharedPtr<FJsonObject> OriginalRoot;FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(OriginalJson),OriginalRoot);
 auto OriginalLayer=OriginalRoot->GetArrayField(TEXT("layers"))[0]->AsObject();auto Effect=OriginalLayer->GetObjectField(TEXT("imageEffect"));Effect->SetArrayField(TEXT("color"),{MakeShared<FJsonValueNumber>(1),MakeShared<FJsonValueNumber>(1),MakeShared<FJsonValueNumber>(1)});
 OriginalJson.Reset();FJsonSerializer::Serialize(OriginalRoot.ToSharedRef(),TJsonWriterFactory<>::Create(&OriginalJson));
 TestTrue(TEXT("Original image import"),Asset->SetDocument(OriginalJson,Dir/TEXT("fixture.v4do"),Error));Frame=Capture();const FColor OriginalPixel=At(9,9);
 OriginalRoot->SetNumberField(TEXT("schemaVersion"),2);OriginalRoot->RemoveField(TEXT("requiredCapabilities"));OriginalLayer->RemoveField(TEXT("imageEffect"));OriginalJson.Reset();FJsonSerializer::Serialize(OriginalRoot.ToSharedRef(),TJsonWriterFactory<>::Create(&OriginalJson));
 TestTrue(TEXT("Legacy PNG import"),Asset->SetDocument(OriginalJson,Dir/TEXT("fixture.v4do"),Error));Frame=Capture();const FColor LegacyPixel=At(9,9);
 TestTrue(FString::Printf(TEXT("Original PNG color matches legacy: new=%s old=%s"),*OriginalPixel.ToString(),*LegacyPixel.ToString()),FMath::Abs(int32(OriginalPixel.R)-LegacyPixel.R)<=2&&FMath::Abs(int32(OriginalPixel.G)-LegacyPixel.G)<=2&&FMath::Abs(int32(OriginalPixel.B)-LegacyPixel.B)<=2&&OriginalPixel.A==LegacyPixel.A);
 TestTrue(TEXT("Restore bound silhouette"),Asset->SetDocument(Fixture(TEXT("silhouette")),Dir/TEXT("fixture.v4do"),Error));
 auto* Replacement=NewObject<UScreenPassImageSource>();TArray<FColor> Blue;Blue.Init(FColor::Transparent,16*32);for(int32 Y=4;Y<28;++Y)for(int32 X=4;X<12;++X)Blue[Y*16+X]=FColor::Blue;
 TestTrue(TEXT("Prepare different aspect logo"),Replacement->PreparePixels(16,32,Blue,Error));TestTrue(TEXT("Shared source switch"),Actor->SetSharedImage(TEXT("Logo"),Replacement));TestEqual(TEXT("Hot switch retains time"),Actor->Time,.5f);Frame=Capture();TestTrue(TEXT("New silhouette fills former hole"),At(16,16).A>200);TestEqual(TEXT("Resolved shared asset"),Actor->ResolveSharedImage(TEXT("Logo")),Replacement);
 auto* Invalid=NewObject<UScreenPassImageSource>();TestFalse(TEXT("Reject unprepared replacement"),Actor->SetSharedImage(TEXT("Logo"),Invalid));TestEqual(TEXT("Keep last good replacement"),Actor->ResolveSharedImage(TEXT("Logo")),Replacement);
 auto Old=Asset->GetDocument();TestFalse(TEXT("Bad source stops reimport"),Asset->SetDocument(Fixture(TEXT("outline")).Replace(TEXT("logo.png"),TEXT("absent.png")),Dir/TEXT("fixture.v4do"),Error));TestTrue(TEXT("Failed import keeps document"),Asset->GetDocument()==Old);
 TestFalse(TEXT("Unknown capability rejected"),FScreenPassDocument::Parse(Fixture(TEXT("outline")).Replace(TEXT("shared-image-effects-v1"),TEXT("unknown-v9")),Error).IsValid());
 Actor->Destroy();return !HasAnyErrors();
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScreenPassImageTemplateTest,"Venue4DScreenPass.ImageEffects.Template",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FScreenPassImageTemplateTest::RunTest(const FString&){
 const FString Path=ScreenPassFixtureDir()/TEXT("AE/Exports/T00010_SeminolesTransition_MASTER_2048x2048_5994_v001.v4do");
 FString Json,Error;if(!FFileHelper::LoadFileToString(Json,*Path)){AddError(TEXT("T00010 export missing"));return false;}
 auto* Asset=NewObject<UScreenPassAsset>();if(!TestTrue(TEXT("Import actual T00010"),Asset->SetDocument(Json,Path,Error))){AddError(Error);return false;}
 TestEqual(TEXT("One prepared source for five layers"),Asset->ImportedImageSources.Num(),1);
 int32 Count=0;for(const auto& L:Asset->GetDocument()->Layers)if(L.ImageBinding==TEXT("Logo"))++Count;TestEqual(TEXT("Five shared bindings"),Count,5);
 auto* Actor=GEditor->GetEditorWorldContext().World()->SpawnActor<AScreenPassActor>();Actor->Overlay=Asset;
 FWidgetRenderer Renderer(false,true);auto Widget=SNew(SScreenPass).Actor(Actor);
 const FString OutDir=FPaths::ProjectSavedDir()/TEXT("Validation/ImageEffects");
 auto Capture=[&](float Time,const FString& Name){Actor->Time=Time;auto* Target=Renderer.DrawWidget(Widget,FVector2D(1024));FlushRenderingCommands();TArray<FColor> Pixels;FReadSurfaceDataFlags Flags(RCM_UNorm);Flags.SetLinearToGamma(false);Target->GameThread_GetRenderTargetResource()->ReadPixels(Pixels,Flags);TArray64<uint8> PNG;FImageUtils::PNGCompressImageArray(1024,1024,Pixels,PNG);FFileHelper::SaveArrayToFile(PNG,*(OutDir/Name));return Pixels;};
 auto Pixels=Capture(0,TEXT("T00010_Start.png"));bool Empty=true;for(auto P:Pixels)Empty&=P.A==0;TestTrue(TEXT("Transparent entrance"),Empty);
 Pixels=Capture(2.8f,TEXT("T00010_Pulses.png"));bool Opaque=true;for(auto P:Pixels)Opaque&=P.A>=254;TestTrue(TEXT("Opaque hold field"),Opaque);
 Pixels=Capture(7.8f,TEXT("T00010_End.png"));Empty=true;for(auto P:Pixels)Empty&=P.A==0;TestTrue(TEXT("Transparent exit"),Empty);
 auto* Other=GEditor->GetEditorWorldContext().World()->SpawnActor<AScreenPassActor>();Other->Overlay=Asset;Other->Time=3;
 for(int32 Variant=0;Variant<2;++Variant){TArray<FColor> Replacement;Replacement.Init(FColor::Transparent,64*96);for(int32 Y=8;Y<88;++Y)for(int32 X=8;X<56;++X)if(Variant==0||FMath::Abs(X-32)<(Y-8)*.3)Replacement[Y*64+X]=Variant==0?FColor::Blue:FColor::Green;
  auto* Source=NewObject<UScreenPassImageSource>();TestTrue(TEXT("Prepare replacement logo"),Source->PreparePixels(64,96,Replacement,Error));Actor->Time=2.8f;TestTrue(TEXT("T00010 shared swap"),Actor->SetSharedImage(TEXT("Logo"),Source));TestEqual(TEXT("Swap preserves time"),Actor->Time,2.8f);TestTrue(TEXT("Other actor stays independent"),Other->ResolveSharedImage(TEXT("Logo"))!=Source);
  Capture(2.8f,FString::Printf(TEXT("T00010_Replacement%d.png"),Variant));
 }
 Actor->Destroy();Other->Destroy();return !HasAnyErrors();
}
