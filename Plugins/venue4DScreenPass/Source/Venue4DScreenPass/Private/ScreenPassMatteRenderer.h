#pragma once
#include "CoreMinimal.h"
#include "UObject/GCObject.h"
#include "Styling/SlateBrush.h"
#include "ScreenPassDocument.h"
class AScreenPassActor;
class SScreenPass;
class FWidgetRenderer;
class UTextureRenderTarget2D;
class UMaterialInstanceDynamic;
// Full-canvas alpha compositing keeps text, PNG transparency and disjoint polygons on one path.
// One intermediate per participating layer; a shared matte is rendered only once per paint.
class FScreenPassMatteRenderer final : public FGCObject {
public:
 FScreenPassMatteRenderer();
 virtual ~FScreenPassMatteRenderer() override;
 void BeginFrame(AScreenPassActor* Actor,TSharedPtr<const FScreenPassDocument> Document);
 const FSlateBrush* Composite(const FScreenPassLayer& Layer);
 virtual void AddReferencedObjects(FReferenceCollector& Collector) override;
 virtual FString GetReferencerName() const override {return TEXT("FScreenPassMatteRenderer");}
private:
 struct FLayerSurface {TObjectPtr<UTextureRenderTarget2D> Target;TSharedPtr<SScreenPass> Widget;};
 struct FComposite {TObjectPtr<UMaterialInstanceDynamic> Material;FSlateBrush Brush;};
 UTextureRenderTarget2D* RenderLayer(const FString& Id,bool Matte=false);
 FWidgetRenderer* Renderer=nullptr;
 TWeakObjectPtr<AScreenPassActor> Actor;
 TSharedPtr<const FScreenPassDocument> Document;
 TMap<FString,FLayerSurface> Surfaces;
 TMap<FString,FComposite> Composites;
 TSet<FString> Rendered;
};
