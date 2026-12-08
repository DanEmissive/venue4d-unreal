#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "ScreenPassImportLibrary.generated.h"
class UScreenPassAsset;
UENUM(BlueprintType)
enum class EScreenPassImportAction : uint8 { Created,Updated,UpToDate,Failed };
USTRUCT(BlueprintType)
struct FScreenPassImportResult {
 GENERATED_BODY()
 UPROPERTY(BlueprintReadOnly,Category="venue4D ScreenPass") FString SourceFile;
 UPROPERTY(BlueprintReadOnly,Category="venue4D ScreenPass") EScreenPassImportAction Action=EScreenPassImportAction::Failed;
 UPROPERTY(BlueprintReadOnly,Category="venue4D ScreenPass") FString AssetPath;
 // Loaded only when the asset was created or changed; an up-to-date asset stays unloaded.
 UPROPERTY(BlueprintReadOnly,Category="venue4D ScreenPass") TObjectPtr<UScreenPassAsset> Asset;
 UPROPERTY(BlueprintReadOnly,Category="venue4D ScreenPass") FString Message;
 UPROPERTY(BlueprintReadOnly,Category="venue4D ScreenPass") TArray<FString> MissingFonts;
};
// The After Effects to Unreal step: each package (.v4do) in the export folder becomes one asset, SP_<Template>,
// matched by template GUID (then by source file) so a re-export updates the same asset and keeps its local edits.
UCLASS()
class UScreenPassImportLibrary : public UBlueprintFunctionLibrary {
 GENERATED_BODY()
public:
 // Creates or updates the asset for one package. Empty AssetFolder uses the project setting.
 UFUNCTION(BlueprintCallable,Category="venue4D ScreenPass|Import") static FScreenPassImportResult ImportPackage(const FString& PackageFile,const FString& AssetFolder,bool bSave=true);
 // Imports every package in the export folder (Project Settings > Plugins > venue4D ScreenPass).
 UFUNCTION(BlueprintCallable,Category="venue4D ScreenPass|Import") static TArray<FScreenPassImportResult> SyncExportFolder(bool bNotify=true);
 // Assigns Font assets from the font folders to AE fonts that have none. Returns the AE fonts still missing.
 UFUNCTION(BlueprintCallable,Category="venue4D ScreenPass|Import") static TArray<FString> AssignFonts(UScreenPassAsset* Asset);
 UFUNCTION(BlueprintCallable,Category="venue4D ScreenPass|Import") static FScreenPassImportResult InspectPackage(const FString& PackageFile);
 static FString AssetNameFor(const FString& PackageFile);
 static void Notify(const TArray<FScreenPassImportResult>& Results);
};
