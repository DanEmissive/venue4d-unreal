#include "SScreenPass.h"
#include "ScreenPassTextStrokeRenderer.h"
#include "ScreenPassMatteRenderer.h"
#include "ScreenPassImageEffectRenderer.h"
#include "ScreenPassImageSource.h"
#include "ScreenPassFrameLayout.h"
#include "ScreenPassAnimation.h"
#include "ScreenPassActor.h"
#include "ScreenPassAsset.h"
#include "ScreenPassFonts.h"
#include "Framework/Application/SlateApplication.h"
#include "Fonts/FontMeasure.h"
#include "Fonts/FontCache.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "HAL/FileManager.h"
void SScreenPass::Construct(const FArguments& Args){OnlyLayer=Args._OnlyLayer;Actor=Args._Actor;GuideLayer=Args._GuideLayer;ViewportFrame=Args._ViewportFrame;EditorGuides=Args._EditorGuides;SetVisibility(EVisibility::HitTestInvisible);SetCanTick(false);}
int32 SScreenPass::OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,int32 Base,const FWidgetStyle&,bool) const {
 const int32 Art=PaintOverlay(G,Out,Base,false);
#if WITH_EDITOR
 // A separate final pass keeps selection visible above hidden mattes.
 if(EditorGuides&&!GuideLayer.Get(FString()).IsEmpty()&&OnlyLayer.IsEmpty())return PaintOverlay(G,Out,Art+1,true);
#endif
 return Art;
}
int32 SScreenPass::PaintOverlay(const FGeometry& G,FSlateWindowElementList& Out,int32 Base,bool SelectionOnly) const {
 auto* A=Actor.Get();if(!A||!A->Overlay)return Base;
 auto D=A->Overlay->GetDocument();if(!D)return Base;
 const FVector2D View=G.GetLocalSize();
 FSlateRect FrameRect(0,0,View.X,View.Y);
 if(auto External=ViewportFrame.Get(TOptional<FSlateRect>());External.IsSet()){
  const auto Min=G.AbsoluteToLocal(FVector2D(External->Left,External->Top));
  const auto Max=G.AbsoluteToLocal(FVector2D(External->Right,External->Bottom));
  FrameRect=FSlateRect(Min.X,Min.Y,Max.X,Max.Y);
 }
 const auto Layout=FScreenPassFrameLayout::Make(FrameRect,D->Size,FVector2D(A->TitleSafeSize),A->Fit==EScreenPassFit::Cover);
 const double Fit=Layout.Scale;const FVector2D Offset=Layout.Offset;if(Fit<=0)return Base;
 const auto FrameGeometry=G.MakeChild(FVector2D(FrameRect.Right-FrameRect.Left,FrameRect.Bottom-FrameRect.Top),FSlateLayoutTransform(FVector2D(FrameRect.Left,FrameRect.Top)));
 auto DrawGuides=[&](int32 Z){
  if(SelectionOnly||!EditorGuides||!A->ShowFrameGuides)return Z;
  Out.PushClip(FSlateClippingZone(FrameGeometry));
  auto Rect=[&](FSlateRect R){
   const float Inset=.5f/G.GetAccumulatedLayoutTransform().GetScale();
   R.Left+=Inset;R.Top+=Inset;R.Right-=Inset;R.Bottom-=Inset;
   TArray<FVector2f> Points={{R.Left,R.Top},{R.Right,R.Top},{R.Right,R.Bottom},{R.Left,R.Bottom},{R.Left,R.Top}};
   FSlateDrawElement::MakeLines(Out,++Z,G.ToPaintGeometry(),MoveTemp(Points),ESlateDrawEffect::NoGamma,FLinearColor::Red,true,1.f/G.GetAccumulatedLayoutTransform().GetScale());
  };
  // The outer outline marks the visible part of the composition after contain/cover cropping.
  Rect(FSlateRect(FMath::Max(Layout.Content.Left,FrameRect.Left),FMath::Max(Layout.Content.Top,FrameRect.Top),FMath::Min(Layout.Content.Right,FrameRect.Right),FMath::Min(Layout.Content.Bottom,FrameRect.Bottom)));
  Rect(Layout.TitleSafe);Out.PopClip();return Z;
 };
 if(!SelectionOnly&&(!A->Visible||A->Time<0||A->Time>=D->Duration))return DrawGuides(Base);
 const double Frame=A->Time*D->FrameRate;
 auto Measure=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
 auto Handle=FSlateApplication::Get().GetRenderer()->GetResourceHandle(*FCoreStyle::Get().GetBrush("WhiteBrush"));
 Out.PushClip(FSlateClippingZone(FrameGeometry));
 int32 Z=Base;
 if(!SelectionOnly&&OnlyLayer.IsEmpty()){
  bool HasMatte=false;for(const auto& Layer:D->Layers)HasMatte|=!Layer.MatteId.IsEmpty();
  if(HasMatte){if(!MatteRenderer)MatteRenderer=MakeShared<FScreenPassMatteRenderer>();MatteRenderer->BeginFrame(A,D);}
  else MatteRenderer.Reset();
 }
 const float Pixel=1.f/FMath::Max(.001f,G.GetAccumulatedLayoutTransform().GetScale());
 const FLinearColor SelectionColor(0,.65f,1,1);
 auto Line=[&](TArray<FVector2f> Points,FLinearColor Color,float Width=1.f){
  // Dark underlay keeps guides legible against both white artwork and dark scenes.
  FSlateDrawElement::MakeLines(Out,++Z,G.ToPaintGeometry(),Points,ESlateDrawEffect::NoGamma,FLinearColor(0,0,0,.9f),true,(Width+2)*Pixel);
  FSlateDrawElement::MakeLines(Out,++Z,G.ToPaintGeometry(),MoveTemp(Points),ESlateDrawEffect::NoGamma,Color,true,Width*Pixel);
 };
 auto Box=[&](const TArray<FVector2f>& Corners,FLinearColor Color){
  auto Closed=Corners;Closed.Add(Corners[0]);Line(Closed,Color);
  for(auto P:Corners){const float H=2.5f*Pixel;Line({P+FVector2f(-H,-H),P+FVector2f(H,-H),P+FVector2f(H,H),P+FVector2f(-H,H),P+FVector2f(-H,-H)},Color);}
 };
 for(const auto& L:D->Layers){
  if(!SelectionOnly&&A->DataOverlay==A->Overlay&&A->HiddenBoundLayers.Contains(L.Id))continue;
  if(SelectionOnly){
   if(L.Id!=GuideLayer.Get(FString()))continue;
  }
  if(!SelectionOnly&&((!OnlyLayer.IsEmpty()&&L.Id!=OnlyLayer)||(OnlyLayer.IsEmpty()&&L.MatteOnly)))continue;
  ++Z;if(!SelectionOnly&&(A->Time<L.InTime||A->Time>=L.OutTime))continue;
  if(!SelectionOnly&&OnlyLayer.IsEmpty()&&!L.MatteId.IsEmpty()){
   if(const auto* Brush=MatteRenderer->Composite(L)){
    FSlateDrawElement::MakeBox(Out,Z,G.ToPaintGeometry(FVector2f(D->Size*Fit),FSlateLayoutTransform(FVector2f(Offset))),Brush,ESlateDrawEffect::NoGamma);
   }
   continue;
  }
  const auto Pose=A->Overlay->Animation?A->Overlay->Animation->Evaluate(L.Id,A->Time):FScreenPassLayerPose();
  const double Opacity=Pose.Opacity*FMath::Clamp((Pose.HasSource?Pose.SourceOpacity:FScreenPassDocument::Sample(L.Opacity,Frame))/100,0.,1.);if(!SelectionOnly&&Opacity<=0)continue;
  const auto Position=Pose.HasSource?Pose.Position:FScreenPassDocument::Sample(L.Position,Frame);
  const auto Anchor=Pose.HasSource?Pose.Anchor:FScreenPassDocument::Sample(L.Anchor,Frame);
  const auto Scale=(Pose.HasSource?Pose.Scale:FScreenPassDocument::Sample(L.Scale,Frame))/100.;
  const double Angle=FMath::DegreesToRadians(Pose.HasSource?Pose.Rotation:FScreenPassDocument::Sample(L.Rotation,Frame));
  auto Transform=[&](FVector2D P){P=(P-Anchor)*Scale;return Offset+(Position+Pose.Offset+(A->Overlay->LayerOffsets.Contains(L.Id)?A->Overlay->LayerOffsets[L.Id]:FVector2D::ZeroVector)+FVector2D(P.X*FMath::Cos(Angle)-P.Y*FMath::Sin(Angle),P.X*FMath::Sin(Angle)+P.Y*FMath::Cos(Angle)))*Fit;};
  auto Bounds=[&](FVector2D Min,FVector2D Max,FLinearColor Color){
   Box({FVector2f(Transform(Min)),FVector2f(Transform(FVector2D(Max.X,Min.Y))),FVector2f(Transform(Max)),FVector2f(Transform(FVector2D(Min.X,Max.Y)))},Color);
  };
  if(SelectionOnly){
   const auto P=FVector2f(Transform(Anchor));const float H=5*Pixel;
   Line({P-FVector2f(H,0),P+FVector2f(H,0)},SelectionColor);
   Line({P-FVector2f(0,H),P+FVector2f(0,H)},SelectionColor);
  }
  if(L.IsText){
   FSlateFontInfo Font;
   auto* SelectedFont=A->FontOverrides.FindRef(L.Name).Get();if(!SelectedFont)SelectedFont=A->FontOverrides.FindRef(L.Id).Get();
   if(!SelectedFont)SelectedFont=A->Overlay->LayerFonts.FindRef(L.Id).Get();
   if(!SelectedFont)SelectedFont=A->Overlay->Fonts.FindRef(L.FontName).Get();
   const bool UseImportedMetrics=!SelectedFont;
   if(SelectedFont){const auto* Typeface=ScreenPassFonts::FindTypeface(SelectedFont,L.FontName);Font=FSlateFontInfo(SelectedFont,768.f,Typeface?Typeface->Name:NAME_None);}
#if WITH_EDITOR
   else if(IFileManager::Get().FileExists(*L.FontPath)){ auto& Composite=LocalFonts.FindOrAdd(L.FontPath);if(!Composite){Composite=MakeShared<FCompositeFont>();Composite->DefaultTypeface.Fonts.Emplace(NAME_None,L.FontPath,EFontHinting::None,EFontLoadingPolicy::LazyLoad);} Font=FSlateFontInfo(Composite,768.f); }
#endif
   else continue;
   const FString Text=A->ResolveLayerText(L.Id,L.Name,L.Text);
   const double DeviceScale=G.GetAccumulatedLayoutTransform().GetScale()*Fit*Scale.X;
   if(!FMath::IsFinite(DeviceScale)||DeviceScale<=0||Text.IsEmpty())continue;
   const double FontScale=L.FontSize/1024.;
   auto Shaped=FSlateApplication::Get().GetRenderer()->GetFontCache()->ShapeUnidirectionalText(Text,Font,DeviceScale*FontScale,TextBiDi::ETextDirection::LeftToRight,ETextShapingMethod::FullShaping);
   const double Reveal=L.SelectorStart.IsEmpty()?Text.Len():(Pose.HasSource?Pose.SelectorStart:FScreenPassDocument::Sample(L.SelectorStart,Frame))*Text.Len()/100.;
   const double Ascent=(Shaped->GetMaxTextHeight()+Shaped->GetTextBaseline())/DeviceScale;
   // Fitting uses the settled typographic line, independent of selector progress.
   double NaturalWidth=Shaped->GetMeasuredWidth()/DeviceScale;
   if(UseImportedMetrics && Text==L.Text && Text.Len()>0)NaturalWidth+=L.GlyphPositions.Last()-Shaped->GetMeasuredWidth(0,Text.Len()-1,false).Get(0)/DeviceScale;
   if(UseImportedMetrics&&Text==L.Text&&L.TextAdvance>=0)NaturalWidth=L.TextAdvance;
   const auto* AlignmentOverride=A->Overlay->LayerTextAlignment.Find(L.Id);
   const auto Alignment=AlignmentOverride?*AlignmentOverride:L.TextAlignment;
   const double TextOrigin=Alignment==EScreenPassTextAlignment::Center?-NaturalWidth*.5:Alignment==EScreenPassTextAlignment::Right?-NaturalWidth:0;
   const FVector2D NaturalSize(FMath::Max(0.,NaturalWidth),Shaped->GetMaxTextHeight()/DeviceScale);
   const auto* Settings=A->Overlay->LayerTextFit.Find(L.Id);
   const FVector2D TextScale=Settings?Settings->CalculateScale(NaturalSize):FVector2D(1,1);
   FLinearColor Color=A->ResolveLayerColor(L.Id,L.Name,L.Color);
   if(!SelectionOnly)for(int32 I=0;I<Text.Len();I++){
    const double Weight=L.SelectorStart.IsEmpty()?0:FMath::Clamp(I+1-Reveal,0.,1.);
    const double Alpha=Opacity*(1-Weight*(1-L.AnimatorOpacity/100.));
    if(Alpha<=0)continue;
    // Measure prefixes with the real font; this preserves advance widths and pair kerning.
    double X=(UseImportedMetrics&&Text==L.Text)?L.GlyphPositions[I]:(I?Shaped->GetMeasuredWidth(0,I,false).Get(0)/DeviceScale:0);
    X+=TextOrigin;
    auto Glyph=Shaped->GetSubSequence(I,I+1);if(!Glyph)continue;
    FVector2D P=Transform(FVector2D(X,-Ascent)*TextScale+L.AnimatorPosition*Weight);
    FLinearColor Tint=Color;Tint.A*=Alpha;
    auto Stroke=[&](){
     if(L.TextStrokeWidth<=0)return;if(!TextStrokes)TextStrokes=MakeShared<FScreenPassTextStrokeRenderer>();
     const auto* SG=TextStrokes->Glyph(SelectedFont,L.FontName,L.FontPath,Text[I],L.FontSize,L.TextStrokeWidth);if(!SG)return;
     const FVector2D Origin=(FVector2D(X,0)+SG->Origin)*TextScale+L.AnimatorPosition*Weight,Size=SG->Size*TextScale;
     FLinearColor StrokeTint=L.TextStrokeColor;
     if(!L.TextFill)StrokeTint=Color;StrokeTint.A*=Alpha;
     TArray<FSlateVertex> Vertices;const FVector2D Corners[]={Origin,Origin+FVector2D(Size.X,0),Origin+Size,Origin+FVector2D(0,Size.Y)};const FVector2f UVs[]={{0,0},{1,0},{1,1},{0,1}};
     for(int32 J=0;J<4;++J)Vertices.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(G.GetAccumulatedRenderTransform(),FVector2f(Transform(Corners[J])),UVs[J],StrokeTint.ToFColor(true)));
     TArray<SlateIndex> Indices={0,1,2,0,2,3};FSlateDrawElement::MakeCustomVerts(Out,++Z,FSlateApplication::Get().GetRenderer()->GetResourceHandle(SG->Brush),Vertices,Indices,nullptr,0,0,ESlateDrawEffect::NoGamma);
    };
    if(!L.StrokeOverFill)Stroke();
    if(L.TextFill){
    FSlateDrawElement::MakeShapedText(Out,++Z,G.ToPaintGeometry(FVector2f(1,1),FSlateLayoutTransform(Fit*Scale.X*FontScale,FVector2f(P)),FSlateRenderTransform(FScale2D(TextScale.X,TextScale.Y)),FVector2f::ZeroVector),Glyph.ToSharedRef(),ESlateDrawEffect::NoGamma,Tint,FLinearColor::Transparent);
    }
    if(L.StrokeOverFill)Stroke();
   }
   if(SelectionOnly){
    const FVector2D Top(TextOrigin*TextScale.X,-Ascent*TextScale.Y);
    Bounds(Top-FVector2D(L.TextStrokeWidth*.5)*TextScale,Top+(NaturalSize+FVector2D(L.TextStrokeWidth*.5))*TextScale,SelectionColor);
    if(Settings&&Settings->Mode!=EScreenPassTextFitMode::None){
     const double Width=Settings->MaxWidth>0?Settings->MaxWidth:NaturalSize.X*TextScale.X;
     const double Height=Settings->MaxHeight>0?Settings->MaxHeight:NaturalSize.Y*TextScale.Y;
     Bounds(Top,Top+FVector2D(Width,Height),FLinearColor(1,.65f,0,1));
    }
   }
  }else if(L.IsImage&&!L.ImageBinding.IsEmpty()&&!(A->DataOverlay==A->Overlay&&A->BoundImageFallbacks.Contains(L.ImageBinding)&&!A->SharedImageOverrides.FindRef(L.ImageBinding))){
   auto* Source=A->ResolveSharedImage(L.ImageBinding);auto* Imported=A->Overlay->ImportedImageSources.FindRef(L.ImageBinding).Get();
   if(!Source||!Imported||Scale.X<=0||!FMath::IsNearlyEqual(Scale.X,Scale.Y,.0001))continue;
   // Register replacement visible alpha into the authored source's visible-alpha box.
   const FVector2D TargetMin(Imported->AlphaMin),TargetSize(Imported->AlphaMax-Imported->AlphaMin);
   const FVector2D SourceMin(Source->AlphaMin),SourceSize(Source->AlphaMax-Source->AlphaMin);
   const double Registration=FMath::Min(TargetSize.X/SourceSize.X,TargetSize.Y/SourceSize.Y);
   const FVector2D VisibleOrigin=TargetMin+(TargetSize-SourceSize*Registration)*.5;
   const FVector2D Origin=VisibleOrigin-(SourceMin+FVector2D(UScreenPassImageSource::Padding))*Registration;
   const FVector2D Size=(FVector2D(Source->Size)+FVector2D(2*UScreenPassImageSource::Padding))*Registration;
   if(SelectionOnly){
    const double Expansion=L.ImageMode==TEXT("outline")?(L.OutlineAlignment==TEXT("inside")?0:L.OutlineWidth*(L.OutlineAlignment==TEXT("outside")?1:.5)/Scale.X):0;
    Bounds(VisibleOrigin-FVector2D(Expansion),VisibleOrigin+SourceSize*Registration+FVector2D(Expansion),SelectionColor);continue;
   }
   if(!ImageEffects)ImageEffects=MakeShared<FScreenPassImageEffectRenderer>();
   FLinearColor Color=A->ResolveLayerColor(L.Id,L.Name,L.Color);Color.A*=Opacity;
   const auto* Brush=ImageEffects->Brush(L,Source,A->ImageEffectMaterial,Registration*Scale.X,Color);if(!Brush)continue;
   auto Resource=FSlateApplication::Get().GetRenderer()->GetResourceHandle(*Brush);
   TArray<FSlateVertex> Vertices;const FVector2D Corners[]={Origin,Origin+FVector2D(Size.X,0),Origin+Size,Origin+FVector2D(0,Size.Y)};
   const FVector2f UVs[]={{0,0},{1,0},{1,1},{0,1}};
   for(int32 I=0;I<4;++I)Vertices.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(G.GetAccumulatedRenderTransform(),FVector2f(Transform(Corners[I])),UVs[I],FColor::White));
   TArray<SlateIndex> Indices={0,1,2,0,2,3};FSlateDrawElement::MakeCustomVerts(Out,Z,Resource,Vertices,Indices,nullptr,0,0,ESlateDrawEffect::NoGamma);
  }else if(L.IsImage){
   auto* Texture=A->ImageOverrides.FindRef(L.Name).Get();if(!Texture)Texture=A->ImageOverrides.FindRef(L.Id).Get();
   if(!Texture&&A->DataOverlay==A->Overlay)Texture=A->BoundImageFallbacks.FindRef(L.ImageBinding).Get();
   if(!Texture&&A->DataOverlay==A->Overlay)Texture=A->ResolvedData.Images.FindRef(L.Id).Get();
   if(!Texture)Texture=A->Overlay->LayerImages.FindRef(L.Id).Get();if(!Texture)Texture=A->Overlay->ImportedImages.FindRef(L.Id).Get();
   if(!Texture||Texture->GetSizeX()<=0||Texture->GetSizeY()<=0)continue;
   FVector2D Size=L.ImageSize,Origin=FVector2D::ZeroVector,UVMin=FVector2D::ZeroVector,UVMax(1,1);
   const double SourceAspect=double(Texture->GetSizeX())/Texture->GetSizeY(),TargetAspect=Size.X/Size.Y;
   const auto Mode=A->Overlay->LayerImageFit.FindRef(L.Id);
   if(Mode==EScreenPassImageFit::Contain){auto Old=Size;if(SourceAspect>TargetAspect)Size.Y=Size.X/SourceAspect;else Size.X=Size.Y*SourceAspect;Origin=(Old-Size)*.5;}
   else if(Mode==EScreenPassImageFit::Cover){if(SourceAspect>TargetAspect){double W=TargetAspect/SourceAspect;UVMin.X=(1-W)*.5;UVMax.X=1-UVMin.X;}else{double H=SourceAspect/TargetAspect;UVMin.Y=(1-H)*.5;UVMax.Y=1-UVMin.Y;}}
   if(SelectionOnly){Bounds(Origin,Origin+Size,SelectionColor);continue;}
   FSlateBrush Brush;Brush.SetResourceObject(Texture);Brush.ImageSize=FVector2f(Texture->GetSizeX(),Texture->GetSizeY());
   auto Resource=FSlateApplication::Get().GetRenderer()->GetResourceHandle(Brush);
   FLinearColor Tint=A->ResolveLayerColor(L.Id,L.Name,FLinearColor::White);Tint.A*=Opacity;
   TArray<FSlateVertex> Vertices;
   const FVector2D Corners[]={Origin,Origin+FVector2D(Size.X,0),Origin+Size,Origin+FVector2D(0,Size.Y)};
   const FVector2D UVs[]={UVMin,FVector2D(UVMax.X,UVMin.Y),UVMax,FVector2D(UVMin.X,UVMax.Y)};
   for(int32 I=0;I<4;++I)Vertices.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(G.GetAccumulatedRenderTransform(),FVector2f(Transform(Corners[I])),FVector2f(UVs[I]),Tint.ToFColor(true)));
   TArray<SlateIndex> Indices={0,1,2,0,2,3};FSlateDrawElement::MakeCustomVerts(Out,Z,Resource,Vertices,Indices,nullptr,0,0,ESlateDrawEffect::NoGamma);
  }else if(SelectionOnly){
   FBox2D Extent(ForceInit);
   for(const auto& P:L.Paths){
    TArray<FVector2f> Points;for(auto V:P.Points){Points.Add(FVector2f(Transform(V)));Extent+=V-FVector2D(P.StrokeWidth*.5);Extent+=V+FVector2D(P.StrokeWidth*.5);}
    if(Points.Num()>1){if(P.Closed)Points.Add(FVector2f(Points[0]));Line(Points,SelectionColor);}
   }
   if(Extent.bIsValid)Bounds(Extent.Min,Extent.Max,SelectionColor);
  }else for(const auto& P:L.Paths){
   FLinearColor Color=A->ResolveLayerColor(L.Id,L.Name,P.Color);Color.A*=Opacity*P.Opacity;
   TArray<FVector2f> Points;for(auto V:P.Points)Points.Add(FVector2f(Transform(V)));
   if(P.StrokeWidth>0){
    if(P.Closed)Points.Add(FVector2f(Points[0]));
    FSlateDrawElement::MakeLines(Out,Z,G.ToPaintGeometry(),MoveTemp(Points),ESlateDrawEffect::NoGamma,Color,true,P.StrokeWidth*Fit*(FMath::Abs(Scale.X)+FMath::Abs(Scale.Y))*0.5);
   }else{
    TArray<FSlateVertex> Vertices;TArray<SlateIndex> Indices;
    for(auto Point:Points)Vertices.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(G.GetAccumulatedRenderTransform(),Point,FVector2f(0.5,0.5),Color.ToFColor(true)));
    for(auto I:P.Indices)Indices.Add((SlateIndex)I);
    FSlateDrawElement::MakeCustomVerts(Out,Z,Handle,Vertices,Indices,nullptr,0,0,ESlateDrawEffect::NoGamma);
   }
  }
 }
 Out.PopClip();return DrawGuides(Z);
}












