#include "ScreenPassMatteRenderer.h"
#include "UObject/Package.h"
#include "ScreenPassMaterialPreparation.h"
#include "SScreenPass.h"
#include "ScreenPassActor.h"
#include "Slate/WidgetRenderer.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "RenderDeferredCleanup.h"
FScreenPassMatteRenderer::FScreenPassMatteRenderer(){Renderer=new FWidgetRenderer(false,true);Renderer->SetApplyColorDeficiencyCorrection(false);}
FScreenPassMatteRenderer::~FScreenPassMatteRenderer(){if(Renderer)BeginCleanup(Renderer);}
void FScreenPassMatteRenderer::AddReferencedObjects(FReferenceCollector& Collector){
 for(auto& Pair:Surfaces)Collector.AddReferencedObject(Pair.Value.Target);
 for(auto& Pair:Composites)Collector.AddReferencedObject(Pair.Value.Material);
}
void FScreenPassMatteRenderer::BeginFrame(AScreenPassActor* InActor,TSharedPtr<const FScreenPassDocument> InDocument){
 if(Actor.Get()!=InActor||Document!=InDocument){Surfaces.Reset();Composites.Reset();}
 Actor=InActor;Document=MoveTemp(InDocument);Rendered.Reset();
}
UTextureRenderTarget2D* FScreenPassMatteRenderer::RenderLayer(const FString& Id,bool Matte){
 const int32 Samples=Matte?(FScreenPassDocument::MatteRasterScale(Document->Size)):1;
 const FVector2D DrawSize=Document->Size*Samples;
 auto& Surface=Surfaces.FindOrAdd(Id);
 if(!Surface.Target){
  Surface.Target=NewObject<UTextureRenderTarget2D>();Surface.Target->ClearColor=FLinearColor::Transparent;
  Surface.Target->Filter=TF_Bilinear;Surface.Target->AddressX=TA_Clamp;Surface.Target->AddressY=TA_Clamp;
  Surface.Target->InitCustomFormat(int32(DrawSize.X),int32(DrawSize.Y),PF_B8G8R8A8,true);
  Surface.Target->UpdateResourceImmediate(true);
  Surface.Widget=SNew(SScreenPass).Actor(Actor).OnlyLayer(Id);
 }
 if(!Rendered.Contains(Id)){
  Renderer->DrawWidget(Surface.Target,Surface.Widget.ToSharedRef(),DrawSize,0.f);
  Rendered.Add(Id);
 }
 return Surface.Target;
}
const FSlateBrush* FScreenPassMatteRenderer::Composite(const FScreenPassLayer& Layer){
 auto* Owner=Actor.Get();if(!Owner||!Owner->MatteMaterial||!Document)return nullptr;
 auto& Entry=Composites.FindOrAdd(Layer.Id);
 if(!Entry.Material){
  PrepareOverlayMaterial(Owner->MatteMaterial);
  Entry.Material=UMaterialInstanceDynamic::Create(Owner->MatteMaterial,GetTransientPackage());
  Entry.Brush.SetResourceObject(Entry.Material);Entry.Brush.ImageSize=FVector2f(Document->Size);Entry.Brush.DrawAs=ESlateBrushDrawType::Image;
 }
 Entry.Material->SetTextureParameterValue(TEXT("Foreground"),RenderLayer(Layer.Id));
 Entry.Material->SetTextureParameterValue(TEXT("MatteTex"),RenderLayer(Layer.MatteId,true));
 Entry.Material->SetVectorParameterValue(TEXT("PixelSize"),FLinearColor(1.f/Document->Size.X,1.f/Document->Size.Y,0,0));
 Entry.Material->SetScalarParameterValue(TEXT("Samples"),FScreenPassDocument::MatteRasterScale(Document->Size));
 Entry.Material->SetScalarParameterValue(TEXT("Inverted"),Layer.MatteInverted?1.f:0.f);
 return &Entry.Brush;
}
