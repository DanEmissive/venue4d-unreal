#pragma once
#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "ScreenPassDataProvider.generated.h"
class UTexture2D;
UENUM(BlueprintType)
enum class EScreenPassBindingKind : uint8 { Text, Image, Color };

// Host applications implement this interface. ScreenPass never depends on the host plugin.
UINTERFACE(BlueprintType)
class VENUE4DSCREENPASS_API UScreenPassDataProvider : public UInterface { GENERATED_BODY() };
class VENUE4DSCREENPASS_API IScreenPassDataProvider {
 GENERATED_BODY()
public:
 UFUNCTION(BlueprintNativeEvent,BlueprintCallable,Category="ScreenPass")
 TArray<FString> GetBindablePaths(EScreenPassBindingKind Kind) const;
 UFUNCTION(BlueprintNativeEvent,BlueprintCallable,Category="ScreenPass")
 bool ResolveText(const UObject* WorldContext,const FString& Path,FString& Value) const;
 UFUNCTION(BlueprintNativeEvent,BlueprintCallable,Category="ScreenPass")
 bool ResolveImage(const UObject* WorldContext,const FString& Path,UTexture2D*& Value) const;
};
