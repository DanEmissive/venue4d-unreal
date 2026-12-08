#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "ScreenPassContent.generated.h"
class UFont;class UTexture2D;class UScreenPassImageSource;
USTRUCT(BlueprintType)
struct VENUE4DSCREENPASS_API FScreenPassContent {
 GENERATED_BODY()
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Content") TMap<FString,FString> Text;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Content") TMap<FString,FLinearColor> Colors;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Content") TMap<FString,TObjectPtr<UFont>> Fonts;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Content") TMap<FString,TObjectPtr<UTexture2D>> Images;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Content") TMap<FString,TObjectPtr<UScreenPassImageSource>> SharedImages;
};
