#include "Misc/AutomationTest.h"
#include "ScreenPassTestPaths.h"
#include "ScreenPassAsset.h"
#include "ScreenPassActor.h"
#include "ScreenPassLayerDetails.h"
#include "SScreenPass.h"
#include "Editor.h"
#include "Engine/World.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Slate/WidgetRenderer.h"
#include "RenderingThread.h"
#include "ImageUtils.h"
#include "TextureCompiler.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "UObject/UnrealType.h"
#include "ScopedTransaction.h"
#include "UObject/SavePackage.h"
#include "Misc/PackageName.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScreenPassContentTest,"Venue4DScreenPass.ImagesAndFonts",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FScreenPassContentTest::RunTest(const FString&){
 const FString Dir=FPaths::ProjectSavedDir()/TEXT("Validation/Content");IFileManager::Get().MakeDirectory(*Dir,true);
 TArray<FColor> Source;Source.Init(FColor::Red,16*8);for(int32 Y=0;Y<8;++Y)for(int32 X=0;X<4;++X)Source[Y*16+X]=FColor::Transparent;
 TArray64<uint8> PNG;FImageUtils::PNGCompressImageArray(16,8,Source,PNG);FFileHelper::SaveArrayToFile(PNG,*(Dir/TEXT("logo.png")));
 FString Json,Error;FFileHelper::LoadFileToString(Json,*(ScreenPassFixtureDir()/TEXT("screenpass.v4do")));
 TSharedPtr<FJsonObject> Root;FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json),Root);
 auto L=MakeShared<FJsonObject>();L->SetStringField(TEXT("id"),TEXT("logo"));L->SetStringField(TEXT("name"),TEXT("Team logo"));L->SetStringField(TEXT("kind"),TEXT("image"));L->SetStringField(TEXT("imageFile"),TEXT("logo.png"));
 auto Vec=[](double X,double Y)->TSharedPtr<FJsonValue>{return MakeShared<FJsonValueArray>(TArray<TSharedPtr<FJsonValue>>{MakeShared<FJsonValueNumber>(X),MakeShared<FJsonValueNumber>(Y)});};
 L->SetField(TEXT("imageSize"),Vec(16,8));L->SetNumberField(TEXT("inTime"),0);L->SetNumberField(TEXT("outTime"),1);
 for(const auto& Pair:TArray<TPair<FString,TSharedPtr<FJsonValue>>>{{TEXT("position"),Vec(16,16)},{TEXT("anchor"),Vec(0,0)},{TEXT("scale"),Vec(200,400)},{TEXT("rotation"),MakeShared<FJsonValueNumber>(0)},{TEXT("opacity"),MakeShared<FJsonValueNumber>(100)}})L->SetArrayField(Pair.Key,{Pair.Value,Pair.Value});
 Root->SetNumberField(TEXT("schemaVersion"),1);Root->SetNumberField(TEXT("width"),64);Root->SetNumberField(TEXT("height"),64);Root->SetNumberField(TEXT("frameRate"),1);Root->SetNumberField(TEXT("duration"),1);Root->SetArrayField(TEXT("layers"),{MakeShared<FJsonValueObject>(L)});
 Json.Reset();FJsonSerializer::Serialize(Root.ToSharedRef(),TJsonWriterFactory<>::Create(&Json));
 auto* Asset=NewObject<UScreenPassAsset>(GetTransientPackage(),NAME_None,RF_Transactional);
 if(!TestTrue(TEXT("Import still PNG"),Asset->SetDocument(Json,Dir/TEXT("fixture.v4do"),Error)))return false;
 auto* Imported=Asset->ImportedImages.FindRef(TEXT("logo")).Get();if(!TestNotNull(TEXT("Embedded texture"),Imported))return false;
 TestEqual(TEXT("PNG width"),Imported->GetSizeX(),16);
 auto* Actor=GEditor->GetEditorWorldContext().World()->SpawnActor<AScreenPassActor>();Actor->Overlay=Asset;Actor->Time=.5;Actor->ExposeImageAndFontFields();TestTrue(TEXT("Expose image ID"),Actor->ImageOverrides.Contains(TEXT("logo")));
 FWidgetRenderer Renderer(false,true);auto Widget=SNew(SScreenPass).Actor(Actor);
 auto Capture=[&](){TArray<FColor> Pixels;auto* Target=Renderer.DrawWidget(Widget,FVector2D(64));FlushRenderingCommands();FReadSurfaceDataFlags Flags(RCM_UNorm);Flags.SetLinearToGamma(false);Target->GameThread_GetRenderTargetResource()->ReadPixels(Pixels,Flags);return Pixels;};
 auto Pixels=Capture();TestTrue(TEXT("Image renders red"),Pixels[32*64+40].R>200);TestEqual(TEXT("PNG transparency survives"),Pixels[32*64+18].A,uint8(0));
 TArray<FColor> Blue;Blue.Init(FColor::Blue,8*8);FCreateTexture2DParameters Params;Params.bUseAlpha=true;Params.CompressionSettings=TC_EditorIcon;Params.MipGenSettings=TMGS_NoMipmaps;
 auto* Replacement=FImageUtils::CreateTexture2D(8,8,Blue,GetTransientPackage(),TEXT("ContentTestBlue"),RF_Transient,Params);
 FTextureCompilingManager::Get().FinishCompilation({Replacement});
 Actor->ImageOverrides[TEXT("logo")]=Replacement;Pixels=Capture();TestTrue(TEXT("Hot image replacement"),Pixels[32*64+32].B>200);TestEqual(TEXT("Hot swap retains time"),Actor->Time,.5f);TestEqual(TEXT("Contain leaves a transparent side margin"),Pixels[32*64+18].A,uint8(0));
 Asset->LayerImageFit.Add(TEXT("logo"),EScreenPassImageFit::Stretch);Pixels=Capture();TestTrue(TEXT("Stretch fills original bounds"),Pixels[32*64+18].B>200);
 Asset->LayerImageFit.Add(TEXT("logo"),EScreenPassImageFit::Cover);Pixels=Capture();TestTrue(TEXT("Cover fills original bounds"),Pixels[32*64+18].B>200);
 Asset->LayerImages.Add(TEXT("logo"),Replacement);
 TestTrue(TEXT("Reimport valid image"),Asset->SetDocument(Json,Dir/TEXT("fixture.v4do"),Error));TestEqual(TEXT("Reimport retains local replacement"),Asset->LayerImages.FindRef(TEXT("logo")).Get(),Replacement);
 auto Previous=Asset->GetDocument();auto PreviousImage=Asset->ImportedImages.FindRef(TEXT("logo"));
 FString Bad=Json.Replace(TEXT("logo.png"),TEXT("missing.png"));TestFalse(TEXT("Missing PNG stops import"),Asset->SetDocument(Bad,Dir/TEXT("fixture.v4do"),Error));TestTrue(TEXT("Failed import preserves document and texture"),Asset->GetDocument()==Previous&&Asset->ImportedImages.FindRef(TEXT("logo"))==PreviousImage);
 Actor->Destroy();
 FFileHelper::LoadFileToString(Json,*(ScreenPassFixtureDir()/TEXT("screenpass.v4do")));auto* TextAsset=NewObject<UScreenPassAsset>(GetTransientPackage(),NAME_None,RF_Transactional);TestTrue(TEXT("Text fixture"),TextAsset->SetDocument(Json,TEXT("Text fixture"),Error));
 FString Id;for(const auto& Layer:TextAsset->GetDocument()->Layers)if(Layer.IsText){Id=Layer.Id;break;}
 auto* Font=LoadObject<UFont>(nullptr,TEXT("/Engine/EngineFonts/Roboto.Roboto"));if(!TestNotNull(TEXT("Portable test font"),Font))return false;
 auto* Selection=NewObject<UScreenPassLayerDetails>(GetTransientPackage(),NAME_None,RF_Transactional);Selection->SetLayer(TextAsset,Id);
 auto* Property=FindFProperty<FProperty>(UScreenPassLayerDetails::StaticClass(),GET_MEMBER_NAME_CHECKED(UScreenPassLayerDetails,FontAsset));
 {FScopedTransaction Transaction(FText::FromString("Test font picker"));Selection->Modify();Selection->PreEditChange(Property);Selection->FontAsset=Font;FPropertyChangedEvent Event(Property,EPropertyChangeType::ValueSet);Selection->PostEditChangeProperty(Event);}
 TestEqual(TEXT("Native picker writes font override"),TextAsset->LayerFonts.FindRef(Id).Get(),Font);GEditor->UndoTransaction();TestFalse(TEXT("Undo font edit"),TextAsset->LayerFonts.Contains(Id));GEditor->RedoTransaction();TestEqual(TEXT("Redo font edit"),TextAsset->LayerFonts.FindRef(Id).Get(),Font);
 TestTrue(TEXT("Text reimport"),TextAsset->SetDocument(Json,TEXT("Text fixture"),Error));TestEqual(TEXT("Reimport preserves font"),TextAsset->LayerFonts.FindRef(Id).Get(),Font);
 // Save an embedded texture fixture for a separate-process reload check.
 Asset->LayerImages.Empty();FPackageName::RegisterMountPoint(TEXT("/ScreenPassContentValidation/"),Dir+TEXT("/"));
 // A package left by an earlier run must be fully loaded before it can be saved over (same as the Animation test).
 auto* Package=LoadPackage(nullptr,TEXT("/ScreenPassContentValidation/DA_Content"),LOAD_None);if(!Package)Package=CreatePackage(TEXT("/ScreenPassContentValidation/DA_Content"));Package->FullyLoad();auto* Saved=DuplicateObject<UScreenPassAsset>(Asset,Package,TEXT("DA_Content"));Saved->SetFlags(RF_Public|RF_Standalone);FSavePackageArgs Args;Args.TopLevelFlags=RF_Public|RF_Standalone;
 TestTrue(TEXT("Save embedded image"),UPackage::SavePackage(Package,Saved,*(Dir/TEXT("DA_Content.uasset")),Args));
 return !HasAnyErrors();
}

