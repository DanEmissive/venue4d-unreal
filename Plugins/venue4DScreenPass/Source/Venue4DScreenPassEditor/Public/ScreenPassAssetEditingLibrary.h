#pragma once
#include "Kismet/BlueprintFunctionLibrary.h"
#include "ScreenPassAssetEditingLibrary.generated.h"
class UScreenPassAsset;
UCLASS()
class UScreenPassAssetEditingLibrary : public UBlueprintFunctionLibrary {
 GENERATED_BODY()
public:
 // Copy local artwork overrides when a duplicate AE comp assigns new layer IDs.
 // Ambiguous layer names fail before modifying the destination. Animation and grading stay with its source.
 UFUNCTION(BlueprintCallable,Category="venue4D ScreenPass|Editor")
 static bool CopyPresentationOverrides(UScreenPassAsset* Source,UScreenPassAsset* Destination);
};
