#include "ScreenPassAutoImport.h"
#include "ScreenPassImportLibrary.h"
#include "ScreenPassSettings.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "DirectoryWatcherModule.h"
#include "IDirectoryWatcher.h"
#include "Interfaces/IMainFrameModule.h"
#include "Editor.h"
#include "HAL/FileManager.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
void FScreenPassAutoImport::Start(){
 if(IsRunningCommandlet()||FApp::IsUnattended()||FParse::Param(FCommandLine::Get(),TEXT("ScreenPassNoAutoImport")))return;
 SettingsHandle=GetMutableDefault<UScreenPassSettings>()->OnSettingChanged().AddLambda([this](UObject*,FPropertyChangedEvent&){Unwatch();bSynced=false;});
 TickHandle=FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateRaw(this,&FScreenPassAutoImport::Tick),0.25f);
}
void FScreenPassAutoImport::Stop(){
 if(TickHandle.IsValid())FTSTicker::GetCoreTicker().RemoveTicker(TickHandle);
 TickHandle.Reset();
 if(SettingsHandle.IsValid()&&UObjectInitialized())GetMutableDefault<UScreenPassSettings>()->OnSettingChanged().Remove(SettingsHandle);
 SettingsHandle.Reset();
 Unwatch();
}
bool FScreenPassAutoImport::Tick(float){
 if(!GetDefault<UScreenPassSettings>()->bAutoImport){Unwatch();bSynced=false;bPending=false;return true;}
 // Wait for the editor window and the asset registry scan; never import during PIE, a save or garbage collection.
 if(!GEditor||GEditor->PlayWorld||UE::IsSavingPackage()||IsGarbageCollecting()||IAssetRegistry::GetChecked().IsLoadingAssets())return true;
 if(!FModuleManager::Get().IsModuleLoaded("MainFrame")||!FModuleManager::GetModuleChecked<IMainFrameModule>("MainFrame").IsWindowInitialized())return true;
 if(!bSynced){bSynced=true;bPending=false;Watch();UScreenPassImportLibrary::SyncExportFolder(true);return true;}
 // AE publishes a package by renaming a finished file into place. A short quiet period lets a whole Export All land
 // before one sync picks up every changed package.
 if(bPending&&FPlatformTime::Seconds()-LastChange>0.75){bPending=false;UScreenPassImportLibrary::SyncExportFolder(true);}
 return true;
}
void FScreenPassAutoImport::Watch(){
 const FString Dir=GetDefault<UScreenPassSettings>()->ExportFolderOnDisk();
 if(WatchHandle.IsValid()&&Dir==WatchedDir)return;
 Unwatch();
 if(!IFileManager::Get().DirectoryExists(*Dir))return;   // SyncExportFolder reports the missing folder
 if(IDirectoryWatcher* Watcher=FModuleManager::LoadModuleChecked<FDirectoryWatcherModule>("DirectoryWatcher").Get();Watcher&&
    Watcher->RegisterDirectoryChangedCallback_Handle(Dir,IDirectoryWatcher::FDirectoryChanged::CreateRaw(this,&FScreenPassAutoImport::OnChanged),WatchHandle,IDirectoryWatcher::WatchOptions::IgnoreChangesInSubtree))
  WatchedDir=Dir;
}
void FScreenPassAutoImport::Unwatch(){
 if(WatchHandle.IsValid()&&FModuleManager::Get().IsModuleLoaded("DirectoryWatcher"))
  if(IDirectoryWatcher* Watcher=FModuleManager::GetModuleChecked<FDirectoryWatcherModule>("DirectoryWatcher").Get())Watcher->UnregisterDirectoryChangedCallback_Handle(WatchedDir,WatchHandle);
 WatchHandle.Reset();WatchedDir.Reset();
}
void FScreenPassAutoImport::OnChanged(const TArray<FFileChangeData>& Changes){
 for(const FFileChangeData& Change:Changes)
  if(Change.Action==FFileChangeData::FCA_RescanRequired||(Change.Action!=FFileChangeData::FCA_Removed&&FPaths::GetExtension(Change.Filename).Equals(TEXT("v4do"),ESearchCase::IgnoreCase))){bPending=true;LastChange=FPlatformTime::Seconds();}
}
