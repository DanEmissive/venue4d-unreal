#include "Misc/AutomationTest.h"
#include "ScreenPassTestPaths.h"
#include "ScreenPassAsset.h"
#include "ScreenPassActor.h"
#include "SScreenPass.h"
#include "Editor.h"
#include "Engine/World.h"
#include "Slate/WidgetRenderer.h"
#include "Engine/TextureRenderTarget2D.h"
#include "RenderingThread.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScreenPassTextStrokeTest,"Venue4DScreenPass.TextStrokes",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FScreenPassTextStrokeTest::RunTest(const FString&){
 FString Json,Error;const auto Path=ScreenPassFixtureDir()/TEXT("AE/Exports/T00001_TitleSlam_MASTER_2048x2048_5994_v001.v4do");if(!FFileHelper::LoadFileToString(Json,*Path)){AddError(TEXT("Export current ScreenPass stroke fixture first"));return false;}
 TSharedPtr<FJsonObject> Root;FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json),Root);
 TSharedPtr<FJsonObject> Outline;for(auto V:Root->GetArrayField(TEXT("layers")))if(V->AsObject()->HasField(TEXT("textStroke"))){Outline=V->AsObject();break;}
 if(!TestTrue(TEXT("Stroke present"),Outline.IsValid()))return false;
 auto* Asset=NewObject<UScreenPassAsset>();if(!TestTrue(TEXT("ScreenPass imports with original stroke text"),Asset->SetDocument(Json,Path,Error))){AddError(Error);return false;}
 auto* Actor=GEditor->GetEditorWorldContext().World()->SpawnActor<AScreenPassActor>();Actor->Overlay=Asset;Actor->Time=3;
 FWidgetRenderer Renderer(false,true);auto Widget=SNew(SScreenPass).Actor(Actor);
 auto Read=[&](){auto* RT=Renderer.DrawWidget(Widget,FVector2D(1024));FlushRenderingCommands();TArray<FColor> P;FReadSurfaceDataFlags Flags(RCM_UNorm);Flags.SetLinearToGamma(false);RT->GameThread_GetRenderTargetResource()->ReadPixels(P,Flags);return P;};
 auto Pixels=Read();TArray64<uint8> PNG;FImageUtils::PNGCompressImageArray(1024,1024,Pixels,PNG);FFileHelper::SaveArrayToFile(PNG,*(FPaths::ProjectSavedDir()/TEXT("Validation/ScreenPassStrokes.png")));
 Root->SetArrayField(TEXT("layers"),{MakeShared<FJsonValueObject>(Outline)});Outline->RemoveField(TEXT("matte"));
 auto Set=[&](){FString S;FJsonSerializer::Serialize(Root.ToSharedRef(),TJsonWriterFactory<>::Create(&S));return Asset->SetDocument(S,Path,Error);};
 TestTrue(TEXT("Isolate editable outline"),Set());auto Stroke=Read();int32 StrokePixels=0;for(auto P:Stroke)if(P.A>20)++StrokePixels;TestTrue(TEXT("Centered stroke renders"),StrokePixels>100);
 Outline->GetObjectField(TEXT("textStroke"))->SetBoolField(TEXT("fill"),true);TestTrue(TEXT("Enable fill"),Set());auto Filled=Read();int32 FilledPixels=0;for(auto P:Filled)if(P.A>20)++FilledPixels;TestTrue(TEXT("Stroke-only retains transparent interiors"),FilledPixels>StrokePixels*2);
 Outline->GetObjectField(TEXT("textStroke"))->SetBoolField(TEXT("fill"),false);TestTrue(TEXT("Restore stroke-only"),Set());Actor->TextOverrides.Add(Outline->GetStringField(TEXT("id")),TEXT("TEST"));TestTrue(TEXT("Outlined words remain editable"),Read()!=Stroke);
 Root->SetArrayField(TEXT("requiredCapabilities"),{MakeShared<FJsonValueString>(TEXT("unknown"))});TestFalse(TEXT("Reject unsupported capability"),Set());
 Actor->Destroy();return !HasAnyErrors();
}
