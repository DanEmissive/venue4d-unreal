#pragma once
#include "CoreMinimal.h"
#include "ScreenPassTextFit.generated.h"

UENUM(BlueprintType)
enum class EScreenPassTextAlignment : uint8 { Left, Center, Right };

UENUM(BlueprintType)
enum class EScreenPassTextFitMode : uint8 {
 None UMETA(DisplayName="Original size"),
 Shrink UMETA(DisplayName="Shrink to fit"),
 GrowShrink UMETA(DisplayName="Grow or shrink to fit"),
 Stretch UMETA(DisplayName="Stretch to width")
};

USTRUCT(BlueprintType)
struct VENUE4DSCREENPASS_API FScreenPassTextFitSettings {
 GENERATED_BODY()
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Text fitting")
 EScreenPassTextFitMode Mode=EScreenPassTextFitMode::None;
 // Zero leaves this dimension unconstrained. Sizes are before the layer's animated scale.
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Text fitting",meta=(ClampMin="0",UIMin="0",EditCondition="Mode != EScreenPassTextFitMode::None",ToolTip="Maximum line width in layer pixels. Zero means no width limit."))
 double MaxWidth=0;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Text fitting",meta=(ClampMin="0",UIMin="0",EditCondition="Mode != EScreenPassTextFitMode::None",ToolTip="Maximum font line height, including ascenders and descenders. Zero means no height limit. Letter animation may move outside these bounds."))
 double MaxHeight=0;
 FVector2D CalculateScale(FVector2D NaturalSize) const;
};


