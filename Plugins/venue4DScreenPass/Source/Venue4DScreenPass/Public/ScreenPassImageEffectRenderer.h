#pragma once
#include "CoreMinimal.h"
#include "UObject/GCObject.h"
#include "Styling/SlateBrush.h"
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UScreenPassImageSource;
struct FScreenPassLayer;
class FScreenPassImageEffectRenderer : public FGCObject {
 struct FEntry {TObjectPtr<UMaterialInstanceDynamic> Material;FSlateBrush Brush;};
 TMap<FString,FEntry> Entries;
public:
 const FSlateBrush* Brush(const FScreenPassLayer& Layer,UScreenPassImageSource* Source,UMaterialInterface* Base,double PixelsPerSourcePixel,const FLinearColor& Color);
 virtual void AddReferencedObjects(FReferenceCollector& Collector) override;
 virtual FString GetReferencerName() const override {return TEXT("ScreenPassImageEffects");}
};
