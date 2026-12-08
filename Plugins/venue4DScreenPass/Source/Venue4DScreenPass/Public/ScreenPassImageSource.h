#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "ScreenPassImageSource.generated.h"
class UTexture2D;
// Prepared once, shared by every image, silhouette, matte and outline using a binding.
UCLASS(BlueprintType)
class VENUE4DSCREENPASS_API UScreenPassImageSource : public UDataAsset {
 GENERATED_BODY()
public:
 UPROPERTY(EditAnywhere,Category="Source") TObjectPtr<UTexture2D> SourceTexture;
 UPROPERTY(VisibleAnywhere,Category="Prepared") TObjectPtr<UTexture2D> Image;
 UPROPERTY(VisibleAnywhere,Category="Prepared") TObjectPtr<UTexture2D> DistanceField;
 UPROPERTY(VisibleAnywhere,Category="Prepared") FIntPoint Size=FIntPoint::ZeroValue;
 UPROPERTY(VisibleAnywhere,Category="Prepared") FIntPoint AlphaMin=FIntPoint::ZeroValue;
 UPROPERTY(VisibleAnywhere,Category="Prepared") FIntPoint AlphaMax=FIntPoint::ZeroValue;
 UPROPERTY(VisibleAnywhere,Category="Prepared") FString ContentHash;
 UPROPERTY(VisibleAnywhere,Category="Prepared") FString PreparationError;
 static constexpr int32 Padding=128;
 bool IsReady() const {return Image&&DistanceField&&Size.X>0&&Size.Y>0;}
#if WITH_EDITOR
 bool PreparePixels(int32 Width,int32 Height,const TArray<FColor>& Pixels,FString& Error);
 UFUNCTION(CallInEditor,Category="Source") void Prepare();
 virtual void PostEditChangeProperty(FPropertyChangedEvent& Event) override;
#endif
};
// Pure preparation algorithm also used by regression tests. Positive distance is outside.
VENUE4DSCREENPASS_API bool PrepareOverlayImageDistance(int32 Width,int32 Height,const TArray<FColor>& Pixels,TArray<FColor>& Field,FIntPoint& Min,FIntPoint& Max,FString& Error);
