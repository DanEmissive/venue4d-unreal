#include "Misc/AutomationTest.h"
#include "ScreenPassTestPaths.h"
#include "ScreenPassImportLibrary.h"
#include "ScreenPassAsset.h"
#include "ScreenPassFonts.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/Font.h"
#include "Engine/FontFace.h"
#include "Fonts/CompositeFont.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UObject/Package.h"
// The After Effects to Unreal step, without saving: create, recognise a current package, update in place, keep two
// templates apart, and leave nothing behind for a package that fails.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScreenPassImportTest,"Venue4DScreenPass.Import",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FScreenPassImportTest::RunTest(const FString&){
 FString Source;if(!TestTrue(TEXT("Fixture"),FFileHelper::LoadFileToString(Source,*(ScreenPassFixtureDir()/TEXT("screenpass.v4do")))))return false;
 Source.TrimEndInline();if(!TestTrue(TEXT("Fixture is one JSON object"),Source.EndsWith(TEXT("}"))))return false;Source.LeftChopInline(1);
 auto Package=[&](const FString& Guid,int32 Revision){return Source+FString::Printf(TEXT(",\"templateGuid\":\"%s\",\"revision\":%d}"),*Guid,Revision);};
 auto Write=[](const FString& Path,const FString& Json){return FFileHelper::SaveStringToFile(Json,*Path,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);};
 const FString Dir=FPaths::ConvertRelativePathToFull(FPaths::AutomationTransientDir()/TEXT("ScreenPassImport"));
 IFileManager::Get().DeleteDirectory(*Dir,false,true);
 const FString Folder=TEXT("/Game/ScreenPassImportTest_")+FGuid::NewGuid().ToString(EGuidFormats::Digits),Guid=FGuid::NewGuid().ToString(EGuidFormats::DigitsWithHyphensLower);
 const FString File=Dir/TEXT("T09999_ImportTest_MASTER_2048x2048_5994_v001.v4do");
 TestEqual(TEXT("Asset name from the template name"),UScreenPassImportLibrary::AssetNameFor(File),FString(TEXT("SP_T09999_ImportTest")));
 TArray<UScreenPassAsset*> Made;
 auto Cleanup=[&]{for(UScreenPassAsset* Asset:Made)if(Asset){FAssetRegistryModule::AssetDeleted(Asset);Asset->ClearFlags(RF_Public|RF_Standalone);Asset->MarkAsGarbage();}IFileManager::Get().DeleteDirectory(*Dir,false,true);};

 Write(File,Package(Guid,1));
 const auto Created=UScreenPassImportLibrary::ImportPackage(File,Folder,false);Made.Add(Created.Asset);
 if(!TestTrue(TEXT("First import creates the asset"),Created.Action==EScreenPassImportAction::Created)||!TestNotNull(TEXT("Asset"),Created.Asset.Get())){AddError(Created.Message);Cleanup();return false;}
 TestEqual(TEXT("Asset path"),Created.AssetPath,Folder/TEXT("SP_T09999_ImportTest.SP_T09999_ImportTest"));
 TestEqual(TEXT("Template identity"),Created.Asset->TemplateGuid,Guid);
 TestEqual(TEXT("Revision"),Created.Asset->SourceRevision,1);
 TestEqual(TEXT("Missing fonts recorded on the asset"),Created.Asset->MissingFonts,FString::Join(Created.MissingFonts,TEXT(", ")));

 TestTrue(TEXT("Unchanged package is current"),UScreenPassImportLibrary::ImportPackage(File,Folder,false).Action==EScreenPassImportAction::UpToDate);

 Write(File,Package(Guid,2));
 const auto Updated=UScreenPassImportLibrary::ImportPackage(File,Folder,false);
 TestTrue(TEXT("Re-export updates"),Updated.Action==EScreenPassImportAction::Updated);
 TestTrue(TEXT("Same asset, updated in place"),Updated.Asset==Created.Asset);
 TestEqual(TEXT("Updated revision"),Created.Asset->SourceRevision,2);

 const FString Other=Dir/TEXT("Other")/FPaths::GetCleanFilename(File);
 Write(Other,Package(FGuid::NewGuid().ToString(EGuidFormats::DigitsWithHyphensLower),1));
 const auto Second=UScreenPassImportLibrary::ImportPackage(Other,Folder,false);Made.Add(Second.Asset);
 TestTrue(TEXT("A different template is a new asset"),Second.Action==EScreenPassImportAction::Created);
 TestTrue(TEXT("...beside the first, not over it"),Second.Asset&&Second.Asset!=Created.Asset&&Second.Asset->GetName()==TEXT("SP_T09999_ImportTest_2"));

 const FString Bad=Dir/TEXT("T09998_Broken_MASTER_2048x2048_5994_v001.v4do");
 Write(Bad,TEXT("{\"schemaVersion\":1}"));
 const auto Failed=UScreenPassImportLibrary::ImportPackage(Bad,Folder,false);
 TestTrue(TEXT("Invalid package fails"),Failed.Action==EScreenPassImportAction::Failed);
 TestFalse(TEXT("...with a reason"),Failed.Message.IsEmpty());
 TestNull(TEXT("...and leaves no asset"),FindPackage(nullptr,*(Folder/TEXT("SP_T09998_Broken"))));
 Cleanup();
 return true;
}
// AE names the exact face; a family Font asset must draw that typeface, not its first one.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScreenPassFontFaceTest,"Venue4DScreenPass.FontFaces",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FScreenPassFontFaceTest::RunTest(const FString&){
 auto* Font=NewObject<UFont>(GetTransientPackage());Font->FontCacheType=EFontCacheType::Runtime;
 auto& Typeface=Font->GetMutableInternalCompositeFont().DefaultTypeface;
 // A disk-only face is not portable and must never satisfy import preflight.
 Typeface.Fonts.Emplace(FName(TEXT("DiskOnly")),TEXT("C:/Fonts/Unavailable.ttf"),EFontHinting::Default,EFontLoadingPolicy::LazyLoad);
 TestNull(TEXT("Machine-local font files are rejected"),ScreenPassFonts::FindTypeface(Font,TEXT("Unavailable")));
 TArray<uint8> Bytes;
 if(!TestTrue(TEXT("Bundled engine font fixture exists"),FFileHelper::LoadFileToArray(Bytes,*(FPaths::EngineContentDir()/TEXT("Slate/Fonts/Roboto-Regular.ttf")))))return false;
 auto* Bold=NewObject<UFontFace>(Font,TEXT("BarlowCondensed-Bold"));Bold->FontFaceData->SetData(TArray<uint8>(Bytes));
 auto* Italic=NewObject<UFontFace>(Font,TEXT("BarlowCondensed-BlackItalic"));Italic->FontFaceData->SetData(MoveTemp(Bytes));
 FTypefaceEntry BoldEntry(FName(TEXT("Bold")));BoldEntry.Font=FFontData(Bold);Typeface.Fonts.Add(BoldEntry);
 FTypefaceEntry ItalicEntry(FName(TEXT("Black Italic")));ItalicEntry.Font=FFontData(Italic);Typeface.Fonts.Add(ItalicEntry);
 const FTypefaceEntry* Face=ScreenPassFonts::FindTypeface(Font,TEXT("BarlowCondensed-BlackItalic"));
 TestTrue(TEXT("PostScript name picks its typeface"),Face&&Face->Name==FName(TEXT("Black Italic")));
 Face=ScreenPassFonts::FindTypeface(Font,TEXT("barlowcondensed_bold"));
 TestTrue(TEXT("Case and punctuation are ignored"),Face&&Face->Name==FName(TEXT("Bold")));
 TestNull(TEXT("A face the font does not have is not faked"),ScreenPassFonts::FindTypeface(Font,TEXT("BarlowCondensed-Black")));
 auto* Empty=NewObject<UFontFace>(Font,TEXT("MissingData"));FTypefaceEntry EmptyEntry(FName(TEXT("MissingData")));EmptyEntry.Font=FFontData(Empty);Typeface.Fonts.Add(EmptyEntry);
 TestNull(TEXT("Empty FontFace assets are rejected"),ScreenPassFonts::FindTypeface(Font,TEXT("MissingData")));
 return true;
}
