#pragma once
#include "Kismet/BlueprintFunctionLibrary.h"
#include "ScreenPassWorkflowLibrary.generated.h"
class UScreenPassAsset;class AScreenPassActor;class ULevelSequence;
UCLASS()
class UScreenPassWorkflowLibrary:public UBlueprintFunctionLibrary {
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintCallable,Category="venue4D ScreenPass|Editor") static FString Validate(UScreenPassAsset* Asset);
 UFUNCTION(BlueprintCallable,Category="venue4D ScreenPass|Editor") static FString DescribeSourceChanges(UScreenPassAsset* Asset);
 UFUNCTION(BlueprintCallable,Category="venue4D ScreenPass|Editor") static bool TakeSourceCurves(UScreenPassAsset* Asset,FString& Error);
 UFUNCTION(BlueprintCallable,Category="venue4D ScreenPass|Editor") static bool UpdateFromSource(UScreenPassAsset* Asset,FString& Error);
 UFUNCTION(BlueprintCallable,Category="venue4D ScreenPass|Editor") static AScreenPassActor* AddToScene(UScreenPassAsset* Asset,FString& Error);
 UFUNCTION(BlueprintCallable,Category="venue4D ScreenPass|Editor") static bool AddToSequence(UScreenPassAsset* Asset,ULevelSequence* Sequence,double StartSeconds,FString& Error);
};
void AddScreenPassWorkflowActions(class FMenuBuilder& Menu,UScreenPassAsset* Asset);
