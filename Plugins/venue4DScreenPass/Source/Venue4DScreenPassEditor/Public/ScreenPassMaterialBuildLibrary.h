#pragma once
#include "Kismet/BlueprintFunctionLibrary.h"
#include "ScreenPassMaterialBuildLibrary.generated.h"
class UMaterial;
UCLASS()
class UScreenPassMaterialBuildLibrary : public UBlueprintFunctionLibrary {
 GENERATED_BODY()
public:
 // Python-authored graphs need their cached expressions refreshed before saving.
 UFUNCTION(BlueprintCallable,Category="venue4D ScreenPass|Development")
 static bool FinalizeGeneratedMaterial(UMaterial* Material);
};
