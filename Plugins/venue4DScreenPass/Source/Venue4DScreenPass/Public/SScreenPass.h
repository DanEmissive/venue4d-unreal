#pragma once
#include "CoreMinimal.h"
#include "Widgets/SLeafWidget.h"
class AScreenPassActor;
class FScreenPassMatteRenderer;
class FScreenPassImageEffectRenderer;
class FScreenPassTextStrokeRenderer;
class VENUE4DSCREENPASS_API SScreenPass : public SLeafWidget {
public:
 SLATE_BEGIN_ARGS(SScreenPass):_EditorGuides(false){} SLATE_ARGUMENT(TWeakObjectPtr<AScreenPassActor>,Actor) SLATE_ATTRIBUTE(FString,GuideLayer) SLATE_ATTRIBUTE(TOptional<FSlateRect>,ViewportFrame) SLATE_ARGUMENT(bool,EditorGuides) SLATE_ARGUMENT(FString,OnlyLayer) SLATE_END_ARGS()
 void Construct(const FArguments& Args);
 virtual FVector2D ComputeDesiredSize(float) const override {return FVector2D(2048,2048);}
 virtual int32 OnPaint(const FPaintArgs&,const FGeometry&,const FSlateRect&,FSlateWindowElementList&,int32,const FWidgetStyle&,bool) const override;
private:
 int32 PaintOverlay(const FGeometry&,FSlateWindowElementList&,int32,bool SelectionOnly) const;
 TWeakObjectPtr<AScreenPassActor> Actor;
 TAttribute<FString> GuideLayer;
 TAttribute<TOptional<FSlateRect>> ViewportFrame;
 bool EditorGuides=false;
 mutable TSharedPtr<FScreenPassImageEffectRenderer> ImageEffects;
 mutable TSharedPtr<FScreenPassTextStrokeRenderer> TextStrokes;
 FString OnlyLayer;
 mutable TSharedPtr<FScreenPassMatteRenderer> MatteRenderer;
 mutable TMap<FString,TSharedPtr<FCompositeFont>> LocalFonts;
};


