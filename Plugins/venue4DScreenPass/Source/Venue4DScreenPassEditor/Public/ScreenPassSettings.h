#pragma once
#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "ScreenPassSettings.generated.h"
// Project Settings > Plugins > venue4D ScreenPass: where After Effects packages arrive and where their assets live.
UCLASS(config=Editor,defaultconfig,meta=(DisplayName="venue4D ScreenPass"))
class UScreenPassSettings : public UDeveloperSettings {
 GENERATED_BODY()
public:
 UScreenPassSettings();
 virtual FName GetCategoryName() const override{return TEXT("Plugins");}
 // Watch the export folder: every package After Effects writes there creates or updates its asset (SP_<Template>).
 UPROPERTY(config,EditAnywhere,Category="Import",meta=(DisplayName="Import Automatically")) bool bAutoImport=false;
 // Folder After Effects exports packages (.v4do) into, relative to the project folder.
 UPROPERTY(config,EditAnywhere,Category="Import",meta=(RelativeToGameDir)) FDirectoryPath ExportFolder;
 // Content folder for the imported assets.
 UPROPERTY(config,EditAnywhere,Category="Import",meta=(ContentDir,LongPackageName)) FDirectoryPath AssetFolder;
 // Content folders searched for Font assets that match the fonts used in After Effects. Empty searches /Game.
 UPROPERTY(config,EditAnywhere,Category="Import",meta=(ContentDir,LongPackageName)) TArray<FDirectoryPath> FontFolders;
 FString ExportFolderOnDisk() const;
 TArray<FString> FontFolderPaths() const;
};
