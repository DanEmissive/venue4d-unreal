#pragma once
#include "CoreMinimal.h"
#include "UObject/GCObject.h"
#include "Styling/SlateBrush.h"
class UFont;class UTexture2D;
struct FScreenPassStrokeGlyph {TObjectPtr<UTexture2D> Texture;FSlateBrush Brush;FVector2D Origin,Size;};
// Centered glyph strokes, cached independently of animation and text substitutions.
class FScreenPassTextStrokeRenderer final:public FGCObject {
public:
 // FontName is the AE PostScript name: with a family Font asset it picks the matching typeface.
 const FScreenPassStrokeGlyph* Glyph(UFont* Font,const FString& FontName,const FString& LocalPath,TCHAR Character,double Size,double Width);
 virtual void AddReferencedObjects(FReferenceCollector& C) override;
 virtual FString GetReferencerName() const override{return TEXT("ScreenPassTextStrokes");}
private:
 TMap<FString,TSharedPtr<FScreenPassStrokeGlyph>> Cache;
 int64 Bytes=0;
};
