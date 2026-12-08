#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "ScreenPassFontLibrary.generated.h"
UCLASS()
class UScreenPassFontLibrary : public UBlueprintFunctionLibrary {
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable,Category="ScreenPass|Fonts") static FString AuditFonts(const FString& Folder);
 UFUNCTION(BlueprintCallable,Category="ScreenPass|Fonts") static bool RepairApprovedFonts(const FString& SourceFolder,const FString& AssetFolder);
};
