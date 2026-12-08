#include "ScreenPassImportLibrary.h"
#include "ScreenPassBindingValidation.h"
#include "ScreenPassSettings.h"
#include "ScreenPassAsset.h"
#include "ScreenPassFonts.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "Engine/Font.h"
#include "Editor.h"
#include "FileHelpers.h"
#include "ObjectTools.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformProcess.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Internationalization/Regex.h"
#include "UObject/Package.h"
#include "Framework/Notifications/NotificationManager.h"
#include "Widgets/Notifications/SNotificationList.h"
DEFINE_LOG_CATEGORY_STATIC(LogScreenPassImport,Log,All);
namespace ScreenPassImport {
FString FullPath(const FString& In){FString Path=FPaths::ConvertRelativePathToFull(FPaths::ProjectDir(),In);FPaths::NormalizeFilename(Path);return Path;}
bool SameFile(const FString& A,const FString& B){return !A.IsEmpty()&&FullPath(A).Equals(FullPath(B),ESearchCase::IgnoreCase);}
// The exporter writes templateGuid near the end of the manifest; reading it here avoids parsing packages that are current.
FString QuickGuid(const FString& Json){
 static const FString Key=TEXT("\"templateGuid\":\"");
 const int32 At=Json.Find(Key,ESearchCase::CaseSensitive,ESearchDir::FromEnd);if(At==INDEX_NONE)return FString();
 const int32 Start=At+Key.Len(),End=Json.Find(TEXT("\""),ESearchCase::CaseSensitive,ESearchDir::FromStart,Start);
 return End>Start?Json.Mid(Start,End-Start):FString();
}
// By template GUID first; by source file for packages or assets from before templates carried a GUID.
FAssetData FindExisting(const FString& Guid,const FString& File){
 TArray<FAssetData> Assets;IAssetRegistry::GetChecked().GetAssetsByClass(UScreenPassAsset::StaticClass()->GetClassPathName(),Assets,true);
 FAssetData ByFile;
 for(const FAssetData& Data:Assets){
  FString AssetGuid,Source;Data.GetTagValue(GET_MEMBER_NAME_CHECKED(UScreenPassAsset,TemplateGuid),AssetGuid);Data.GetTagValue(GET_MEMBER_NAME_CHECKED(UScreenPassAsset,SourceFile),Source);
  if(!Guid.IsEmpty()&&AssetGuid.Equals(Guid,ESearchCase::IgnoreCase))return Data;
  if(!ByFile.IsValid()&&(Guid.IsEmpty()||AssetGuid.IsEmpty())&&SameFile(Source,File))ByFile=Data;
 }
 return ByFile;
}
bool AssignFonts(UScreenPassAsset* Asset,TArray<FString>& Missing){
 Missing.Reset();const auto Document=Asset?Asset->GetDocument():nullptr;if(!Document)return false;
 TArray<UFont*> Library;bool Loaded=false;bool Changed=false;
 for(const auto& Layer:Document->Layers){
  if(!Layer.IsText||Layer.FontName.IsEmpty()||Asset->LayerFonts.FindRef(Layer.Id)||Asset->Fonts.FindRef(Layer.FontName)||Missing.Contains(Layer.FontName))continue;
  if(!Loaded){
   Loaded=true;FARFilter Filter;Filter.ClassPaths.Add(UFont::StaticClass()->GetClassPathName());Filter.bRecursivePaths=true;
   for(const FString& Folder:GetDefault<UScreenPassSettings>()->FontFolderPaths())Filter.PackagePaths.Add(FName(*Folder));
   TArray<FAssetData> Fonts;IAssetRegistry::GetChecked().GetAssets(Filter,Fonts);
   for(const FAssetData& Data:Fonts)if(auto* Font=Cast<UFont>(Data.GetAsset()))Library.Add(Font);
  }
  UFont* Match=nullptr;for(UFont* Font:Library)if(ScreenPassFonts::FindTypeface(Font,Layer.FontName)){Match=Font;break;}
  if(Match){Asset->Modify();Asset->Fonts.Add(Layer.FontName,Match);Changed=true;}else Missing.Add(Layer.FontName);
 }
 const FString Joined=FString::Join(Missing,TEXT(", "));
 if(Asset->MissingFonts!=Joined){Asset->Modify();Asset->MissingFonts=Joined;Changed=true;}
 if(Changed)Asset->MarkPackageDirty();
 return Changed;
}
void Save(FScreenPassImportResult& Result){
 UPackage* Package=Result.Asset?Result.Asset->GetPackage():nullptr;
 if(Package&&Package->IsDirty()&&!UEditorLoadingAndSavingUtils::SavePackages({Package},true))Result.Message+=(Result.Message.IsEmpty()?TEXT(""):TEXT(" "))+FString::Printf(TEXT("Imported but not saved: %s."),*Package->GetName());
}
FScreenPassImportResult Import(const FString& PackageFile,const FString& Json,const FString& AssetFolder,bool bSave){
 FScreenPassImportResult R;R.SourceFile=FullPath(PackageFile);
 const FString Hash=UScreenPassAsset::HashSource(Json),Guid=QuickGuid(Json);
 FAssetData Existing=FindExisting(Guid,R.SourceFile);FString Tag;
 if(Existing.IsValid()&&Existing.GetTagValue(GET_MEMBER_NAME_CHECKED(UScreenPassAsset,SourceHash),Tag)&&Tag==Hash){
  R.Action=EScreenPassImportAction::UpToDate;R.AssetPath=Existing.GetSoftObjectPath().ToString();
  // A font added to the font folders since the last import is picked up here.
  if(Existing.GetTagValue(GET_MEMBER_NAME_CHECKED(UScreenPassAsset,MissingFonts),Tag)&&!Tag.IsEmpty()){
   R.Asset=Cast<UScreenPassAsset>(Existing.GetAsset());
   if(R.Asset&&AssignFonts(R.Asset,R.MissingFonts)){R.Action=EScreenPassImportAction::Updated;R.Message=TEXT("Fonts assigned from the font folders.");if(bSave)Save(R);}
  }
  return R;
 }
 FString Error;const auto Document=FScreenPassDocument::Parse(Json,Error);
 if(!Document){R.Message=Error;return R;}
 if(!Document->TemplateGuid.Equals(Guid,ESearchCase::IgnoreCase))Existing=FindExisting(Document->TemplateGuid,R.SourceFile);
 UScreenPassAsset* Asset=Existing.IsValid()?Cast<UScreenPassAsset>(Existing.GetAsset()):nullptr;
 if(Asset){
  // Same path as Reimport and "Update from source (keep local edits)".
  if(!Asset->SetDocument(Json,R.SourceFile,Error)){R.Message=Error;R.AssetPath=Asset->GetPathName();return R;}
  R.Action=EScreenPassImportAction::Updated;
 }else{
  const FString Folder=AssetFolder.IsEmpty()?GetDefault<UScreenPassSettings>()->AssetFolder.Path:AssetFolder;
  FString Name=UScreenPassImportLibrary::AssetNameFor(R.SourceFile);
  // Build on a transient object first: a package that fails validation never leaves an empty asset behind.
  UPackage* Transient=GetTransientPackage();
  auto* Candidate=NewObject<UScreenPassAsset>(Transient,MakeUniqueObjectName(Transient,UScreenPassAsset::StaticClass(),FName(*Name)),RF_Transactional);
  if(!Candidate->SetDocument(Json,R.SourceFile,Error)){Candidate->MarkAsGarbage();R.Message=Error;return R;}
  auto Taken=[](const FString& Path){return FPackageName::DoesPackageExist(Path)||FindPackage(nullptr,*Path)!=nullptr;};
  FString PackageName=Folder/Name;
  if(Taken(PackageName)){
   int32 N=2;while(Taken(FString::Printf(TEXT("%s_%d"),*PackageName,N)))++N;
   R.Message=FString::Printf(TEXT("%s already holds a different template, so this one is %s_%d."),*Name,*Name,N);
   Name=FString::Printf(TEXT("%s_%d"),*Name,N);PackageName=Folder/Name;
  }
  UPackage* Package=CreatePackage(*PackageName);
  Candidate->Rename(*Name,Package,REN_DontCreateRedirectors|REN_NonTransactional);
  Candidate->SetFlags(RF_Public|RF_Standalone);
  FAssetRegistryModule::AssetCreated(Candidate);Candidate->MarkPackageDirty();
  Asset=Candidate;R.Action=EScreenPassImportAction::Created;
 }
 R.Asset=Asset;R.AssetPath=Asset->GetPathName();
 AssignFonts(Asset,R.MissingFonts);
 TArray<FString> BindingWarnings;DescribeScreenPassBindings(Asset,BindingWarnings);
 if(!BindingWarnings.IsEmpty())R.Message+=TEXT(" Binding warnings: ")+FString::Join(BindingWarnings,TEXT("; "));
 if(bSave)Save(R);
 return R;
}
}
FScreenPassImportResult UScreenPassImportLibrary::InspectPackage(const FString& File){
 FScreenPassImportResult R;R.SourceFile=File;FString Json,Error;
 if(!FFileHelper::LoadFileToString(Json,*File)){R.Message=TEXT("Cannot read package.");return R;}
 auto D=FScreenPassDocument::Parse(Json,Error);if(!D){R.Message=Error;return R;}
 // Refuse ambiguous copies before touching an existing asset.
 TArray<FString> Peers;IFileManager::Get().FindFiles(Peers,*(FPaths::GetPath(File)/TEXT("*.v4do")),true,false);
 for(const auto& Peer:Peers){const FString P=FPaths::GetPath(File)/Peer;if(ScreenPassImport::SameFile(P,File))continue;FString Other;FFileHelper::LoadFileToString(Other,*P);if(!D->TemplateGuid.IsEmpty()&&ScreenPassImport::QuickGuid(Other).Equals(D->TemplateGuid,ESearchCase::IgnoreCase)){R.Message=TEXT("Duplicate template identity in ")+Peer+TEXT(". Keep one exported package for this template.");return R;}}
 auto Existing=ScreenPassImport::FindExisting(D->TemplateGuid,File);
 const FString Target=GetDefault<UScreenPassSettings>()->AssetFolder.Path/AssetNameFor(File);
 if(!Existing.IsValid()&&FPackageName::DoesPackageExist(Target)){R.Message=TEXT("Template name is already assigned to another identity: ")+Target;return R;}
 auto* Candidate=NewObject<UScreenPassAsset>();if(!Candidate->SetDocument(Json,File,Error)){Candidate->MarkAsGarbage();R.Message=Error;return R;}
 ScreenPassImport::AssignFonts(Candidate,R.MissingFonts);Candidate->MarkAsGarbage();
 if(!R.MissingFonts.IsEmpty()){R.Message=TEXT("Missing embedded Unreal fonts: ")+FString::Join(R.MissingFonts,TEXT(", "));return R;}
 FString Hash;R.Action=Existing.IsValid()?(Existing.GetTagValue(GET_MEMBER_NAME_CHECKED(UScreenPassAsset,SourceHash),Hash)&&Hash==UScreenPassAsset::HashSource(Json)?EScreenPassImportAction::UpToDate:EScreenPassImportAction::Updated):EScreenPassImportAction::Created;
 if(Existing.IsValid()){R.AssetPath=Existing.GetObjectPathString();if(auto* Old=Cast<UScreenPassAsset>(Existing.GetAsset()))if(auto OldDoc=Old->GetDocument()){TArray<FString> Removed;for(const auto& L:OldDoc->Layers)if(!D->Layers.ContainsByPredicate([&](const auto& Next){return Next.Id==L.Id;}))Removed.Add(L.Name);if(!Removed.IsEmpty()){R.Action=EScreenPassImportAction::Failed;R.Message=TEXT("Layers removed or recreated: ")+FString::Join(Removed,TEXT(", "))+TEXT(". Review layer IDs and local edits before updating.");}else R.Message=TEXT("Local overrides and references will be retained.");}}
 return R;
}
FString UScreenPassImportLibrary::AssetNameFor(const FString& PackageFile){
 const FString Base=FPaths::GetBaseFilename(PackageFile);
 const FRegexPattern Template(TEXT("^(T\\d{5}_.+?)_MASTER_\\d+x\\d+_\\d+_v\\d+$"));FRegexMatcher Match(Template,Base);
 return ObjectTools::SanitizeObjectName(TEXT("SP_")+(Match.FindNext()?Match.GetCaptureGroup(1):Base));
}
FScreenPassImportResult UScreenPassImportLibrary::ImportPackage(const FString& PackageFile,const FString& AssetFolder,bool bSave){
 FString Json;
 if(!FFileHelper::LoadFileToString(Json,*PackageFile)){FScreenPassImportResult R;R.SourceFile=ScreenPassImport::FullPath(PackageFile);R.Message=TEXT("Cannot read the package.");return R;}
 return ScreenPassImport::Import(PackageFile,Json,AssetFolder,bSave);
}
TArray<FScreenPassImportResult> UScreenPassImportLibrary::SyncExportFolder(bool bNotify){
 const auto* Settings=GetDefault<UScreenPassSettings>();const FString Dir=Settings->ExportFolderOnDisk();
 TArray<FScreenPassImportResult> Results;
 if(!IFileManager::Get().DirectoryExists(*Dir)){UE_LOG(LogScreenPassImport,Warning,TEXT("ScreenPass export folder does not exist: %s (Project Settings > Plugins > venue4D ScreenPass)."),*Dir);return Results;}
 TArray<FString> Files;IFileManager::Get().FindFiles(Files,*(Dir/TEXT("*.v4do")),true,false);
 Files.RemoveAll([](const FString& File){return !FPaths::GetExtension(File).Equals(TEXT("v4do"),ESearchCase::IgnoreCase);});Files.Sort();
 TMap<FString,FString> Owners;
 for(const FString& File:Files){
  const FString Path=Dir/File;FString Json;
  if(!FFileHelper::LoadFileToString(Json,*Path)){FScreenPassImportResult R;R.SourceFile=Path;R.Message=TEXT("Cannot read the package.");Results.Add(R);continue;}
  // Two packages of one template would take turns overwriting its asset.
  const FString Guid=ScreenPassImport::QuickGuid(Json).ToLower();
  if(const FString* First=Guid.IsEmpty()?nullptr:Owners.Find(Guid)){FScreenPassImportResult R;R.SourceFile=Path;R.Message=FString::Printf(TEXT("Same template as %s. Delete one of the two packages."),**First);Results.Add(R);continue;}
  if(!Guid.IsEmpty())Owners.Add(Guid,File);
  Results.Add(ScreenPassImport::Import(Path,Json,Settings->AssetFolder.Path,true));
 }
 if(bNotify)Notify(Results);
 return Results;
}
TArray<FString> UScreenPassImportLibrary::AssignFonts(UScreenPassAsset* Asset){TArray<FString> Missing;ScreenPassImport::AssignFonts(Asset,Missing);return Missing;}
void UScreenPassImportLibrary::Notify(const TArray<FScreenPassImportResult>& Results){
 TArray<TWeakObjectPtr<UObject>> Changed;TArray<FString> Lines,Fonts;
 for(const auto& R:Results){
  const FString Name=R.Asset?R.Asset->GetName():FPaths::GetBaseFilename(R.SourceFile);
  if(R.Action==EScreenPassImportAction::Failed){
   UE_LOG(LogScreenPassImport,Error,TEXT("%s was not imported: %s"),*R.SourceFile,*R.Message);
   FNotificationInfo Info(FText::FromString(FString::Printf(TEXT("ScreenPass: %s was not imported"),*FPaths::GetCleanFilename(R.SourceFile))));
   Info.SubText=FText::FromString(R.Message);Info.ExpireDuration=15.f;Info.bFireAndForget=true;
   const FString Folder=FPaths::GetPath(R.SourceFile);Info.Hyperlink=FSimpleDelegate::CreateLambda([Folder]{FPlatformProcess::ExploreFolder(*Folder);});Info.HyperlinkText=NSLOCTEXT("Venue4DScreenPass","OpenExports","Open export folder");
   if(auto Item=FSlateNotificationManager::Get().AddNotification(Info))Item->SetCompletionState(SNotificationItem::CS_Fail);
   continue;
  }
  for(const FString& Font:R.MissingFonts)Fonts.AddUnique(Font);
  if(R.Action==EScreenPassImportAction::UpToDate)continue;
  const FString Line=FString::Printf(TEXT("%s %s (revision %d)%s"),R.Action==EScreenPassImportAction::Created?TEXT("Created"):TEXT("Updated"),*Name,R.Asset?R.Asset->SourceRevision:0,R.Message.IsEmpty()?TEXT(""):*(TEXT(" - ")+R.Message));
  UE_LOG(LogScreenPassImport,Log,TEXT("%s from %s"),*Line,*R.SourceFile);Lines.Add(Line);Changed.Add(R.Asset);
 }
 if(!Fonts.IsEmpty())UE_LOG(LogScreenPassImport,Warning,TEXT("No Font asset in the font folders for: %s. Their text uses the AE machine's font file in the editor and does not render in a packaged build."),*FString::Join(Fonts,TEXT(", ")));
 if(Lines.IsEmpty())return;
 if(!Fonts.IsEmpty())Lines.Add(TEXT("No Font asset yet for: ")+FString::Join(Fonts,TEXT(", ")));
 FNotificationInfo Info(FText::FromString(Changed.Num()==1?TEXT("ScreenPass: asset updated from After Effects"):FString::Printf(TEXT("ScreenPass: %d assets updated from After Effects"),Changed.Num())));
 Info.SubText=FText::FromString(FString::Join(Lines,TEXT("\n")));Info.ExpireDuration=8.f;Info.bFireAndForget=true;
 Info.Hyperlink=FSimpleDelegate::CreateLambda([Changed]{TArray<UObject*> Objects;for(const auto& Weak:Changed)if(UObject* Object=Weak.Get())Objects.Add(Object);if(GEditor&&Objects.Num())GEditor->SyncBrowserToObjects(Objects);});
 Info.HyperlinkText=NSLOCTEXT("Venue4DScreenPass","ShowAssets","Show in Content Browser");
 if(auto Item=FSlateNotificationManager::Get().AddNotification(Info))Item->SetCompletionState(SNotificationItem::CS_Success);
}
static FAutoConsoleCommand GScreenPassSyncCommand(TEXT("ScreenPass.Sync"),TEXT("Import every After Effects package in the ScreenPass export folder now."),FConsoleCommandDelegate::CreateLambda([]{UScreenPassImportLibrary::SyncExportFolder(true);}));
