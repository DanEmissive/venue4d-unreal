#include "ScreenPassImageEffectRenderer.h"
#include "UObject/Package.h"
#include "ScreenPassImageSource.h"
#include "ScreenPassDocument.h"
#include "ScreenPassMaterialPreparation.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/Texture2D.h"
void FScreenPassImageEffectRenderer::AddReferencedObjects(FReferenceCollector& Collector){for(auto& Pair:Entries)Collector.AddReferencedObject(Pair.Value.Material);}
const FSlateBrush* FScreenPassImageEffectRenderer::Brush(const FScreenPassLayer& L,UScreenPassImageSource* Source,UMaterialInterface* Base,double PixelScale,const FLinearColor& Color){
 if(!Source||!Source->IsReady()||!Base||PixelScale<=0)return nullptr;
 if(L.ImageMode==TEXT("outline")&&L.OutlineWidth/PixelScale>126)return nullptr;
 auto& E=Entries.FindOrAdd(L.Id);if(!E.Material){PrepareOverlayMaterial(Base);E.Material=UMaterialInstanceDynamic::Create(Base,GetTransientPackage());E.Brush.SetResourceObject(E.Material);E.Brush.DrawAs=ESlateBrushDrawType::Image;}
 E.Material->SetTextureParameterValue(TEXT("Original"),Source->Image);E.Material->SetTextureParameterValue(TEXT("Distance"),Source->DistanceField);
 E.Material->SetVectorParameterValue(TEXT("SourceSize"),FLinearColor(Source->Size.X,Source->Size.Y,UScreenPassImageSource::Padding,0));
 E.Material->SetVectorParameterValue(TEXT("EffectColor"),Color);
 E.Material->SetScalarParameterValue(TEXT("Mode"),L.ImageMode==TEXT("outline")?2:L.ImageMode==TEXT("silhouette")?1:0);
 E.Material->SetScalarParameterValue(TEXT("Width"),L.OutlineWidth/PixelScale);
 E.Material->SetScalarParameterValue(TEXT("Alignment"),L.OutlineAlignment==TEXT("inside")?-1:L.OutlineAlignment==TEXT("outside")?1:0);
 E.Material->SetScalarParameterValue(TEXT("Exterior"),L.OutlineContours==TEXT("exterior")?1:0);
 return &E.Brush;
}
