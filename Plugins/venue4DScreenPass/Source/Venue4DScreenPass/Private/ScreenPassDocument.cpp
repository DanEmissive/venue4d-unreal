#include "ScreenPassDocument.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
namespace {
using Obj=TSharedPtr<FJsonObject>;
bool Num(const Obj& O,const TCHAR* Key,double& V){return O->TryGetNumberField(Key,V)&&FMath::IsFinite(V);}
bool Vec(const TSharedPtr<FJsonValue>& V,FVector2D& Out){
 const TArray<TSharedPtr<FJsonValue>>* A=nullptr;
 if(!V||!V->TryGetArray(A)||A->Num()<2)return false;
 double X,Y;if(!(*A)[0]->TryGetNumber(X)||!(*A)[1]->TryGetNumber(Y)||!FMath::IsFinite(X)||!FMath::IsFinite(Y))return false;
 Out=FVector2D(X,Y);return true;
}
bool Color(const Obj& O,const TCHAR* Key,FLinearColor& C){
 const TArray<TSharedPtr<FJsonValue>>* A=nullptr;if(!O->TryGetArrayField(Key,A)||A->Num()<3)return false;
 double R,G,B;if(!(*A)[0]->TryGetNumber(R)||!(*A)[1]->TryGetNumber(G)||!(*A)[2]->TryGetNumber(B))return false;
 if(!FMath::IsFinite(R)||!FMath::IsFinite(G)||!FMath::IsFinite(B))return false;
 C=FLinearColor(R,G,B,1);return true;
}
bool Scalars(const Obj& O,const TCHAR* Key,int32 Count,TArray<double>& Out){
 const TArray<TSharedPtr<FJsonValue>>* A=nullptr;if(!O->TryGetArrayField(Key,A)||A->Num()!=Count)return false;
 for(auto& V:*A){double N;if(!V->TryGetNumber(N)||!FMath::IsFinite(N))return false;Out.Add(N);}return true;
}
bool Vectors(const Obj& O,const TCHAR* Key,int32 Count,TArray<FVector2D>& Out){
 const TArray<TSharedPtr<FJsonValue>>* A=nullptr;if(!O->TryGetArrayField(Key,A)||A->Num()!=Count)return false;
 for(auto& V:*A){FVector2D P;if(!Vec(V,P))return false;Out.Add(P);}return true;
}
double Cross(FVector2D A,FVector2D B,FVector2D C){return (B.X-A.X)*(C.Y-A.Y)-(B.Y-A.Y)*(C.X-A.X);}
bool Triangulate(FScreenPassPath& P){
 TArray<int32> Remaining;double Area=0;
 for(int32 I=0;I<P.Points.Num();I++){auto A=P.Points[I],B=P.Points[(I+1)%P.Points.Num()];Area+=A.X*B.Y-B.X*A.Y;Remaining.Add(I);}
 if(FMath::Abs(Area)<0.00001)return false;
 double Sign=Area>0?1:-1;
 while(Remaining.Num()>2){
  bool Found=false;
  for(int32 I=0;I<Remaining.Num();I++){
   int32 A=Remaining[(I+Remaining.Num()-1)%Remaining.Num()],B=Remaining[I],C=Remaining[(I+1)%Remaining.Num()];
   if(Cross(P.Points[A],P.Points[B],P.Points[C])*Sign<=0.000001)continue;
   bool Contains=false;
   for(int32 V:Remaining){if(V==A||V==B||V==C)continue;
    auto Q=P.Points[V];if(Cross(P.Points[A],P.Points[B],Q)*Sign>=0&&Cross(P.Points[B],P.Points[C],Q)*Sign>=0&&Cross(P.Points[C],P.Points[A],Q)*Sign>=0){Contains=true;break;}}
   if(Contains)continue;
   P.Indices.Append({(uint32)A,(uint32)B,(uint32)C});Remaining.RemoveAt(I);Found=true;break;
  }
  if(!Found)return false;
 }
 return true;
}
}
TSharedPtr<FScreenPassDocument> FScreenPassDocument::Parse(const FString& Json,FString& Error){
 Error.Reset();
 auto Fail=[&](const FString& Why)->TSharedPtr<FScreenPassDocument>{Error=Why;return nullptr;};
 if(Json.Len()>16*1024*1024)return Fail(TEXT("Package exceeds 16 MiB."));
 Obj Root;
 if(!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json),Root)||!Root)return Fail(TEXT("Malformed JSON."));
 double Version,W,H,FPS,Duration,Aspect;FString Profile;
 if(!Num(Root,TEXT("schemaVersion"),Version)||(Version!=1&&Version!=2&&Version!=3)||!Root->TryGetStringField(TEXT("profile"),Profile)||Profile!=TEXT("venue-overlay-prototype-1"))return Fail(TEXT("Unsupported overlay schema/profile."));
 if(!Num(Root,TEXT("width"),W)||!Num(Root,TEXT("height"),H)||W<1||H<1||W>8192||H>8192||!Num(Root,TEXT("pixelAspect"),Aspect)||Aspect!=1)return Fail(TEXT("Invalid canvas or pixel aspect."));
 if(!Num(Root,TEXT("frameRate"),FPS)||FPS<1||FPS>240||!Num(Root,TEXT("duration"),Duration)||Duration<=0||Duration>120)return Fail(TEXT("Invalid frame rate or duration."));
 TSet<FString> Capabilities;
 if(Version==3){const TArray<TSharedPtr<FJsonValue>>* Caps=nullptr;
  if(!Root->TryGetArrayField(TEXT("requiredCapabilities"),Caps)||Caps->IsEmpty())return Fail(TEXT("Missing required capabilities."));
  for(auto& V:*Caps){FString Cap;if(!V->TryGetString(Cap)||(Cap!=TEXT("shared-image-effects-v1")&&Cap!=TEXT("centered-text-stroke-v1")&&Cap!=TEXT("text-alignment-v1"))||Capabilities.Contains(Cap))return Fail(TEXT("Unsupported or duplicate required capability."));Capabilities.Add(Cap);}
 }
 int32 Count=FMath::CeilToInt(Duration*FPS)+1;
 const TArray<TSharedPtr<FJsonValue>>* Layers=nullptr;
 if(!Root->TryGetArrayField(TEXT("layers"),Layers)||Layers->Num()>256)return Fail(TEXT("Invalid layers (maximum 256)."));
 auto D=MakeShared<FScreenPassDocument>();D->Size=FVector2D(W,H);D->FrameRate=FPS;D->Duration=Duration;Root->TryGetStringField(TEXT("name"),D->Name);
 if(Root->HasField(TEXT("templateGuid"))){FGuid Guid;double Revision;
  if(!Root->TryGetStringField(TEXT("templateGuid"),D->TemplateGuid)||!FGuid::Parse(D->TemplateGuid,Guid)||!Num(Root,TEXT("revision"),Revision)||Revision<1||Revision>MAX_int32||Revision!=FMath::FloorToDouble(Revision))return Fail(TEXT("Invalid template identity/revision."));D->Revision=int32(Revision);
 }
 TSet<FString> Ids;
 for(auto& Value:*Layers){
  const Obj* OP=nullptr;if(!Value->TryGetObject(OP))return Fail(TEXT("Layer must be an object."));auto O=*OP;
  FScreenPassLayer L;FString Kind;
  if(!O->TryGetStringField(TEXT("id"),L.Id)||L.Id.IsEmpty()||Ids.Contains(L.Id)||!O->TryGetStringField(TEXT("name"),L.Name)||!O->TryGetStringField(TEXT("kind"),Kind))return Fail(TEXT("Invalid or duplicate layer identity."));
  Ids.Add(L.Id);
  // Preserve free-text names; only bracket tokens carry binding semantics.
  int32 TokenStart=0;
  while((TokenStart=L.Name.Find(TEXT("["),ESearchCase::CaseSensitive,ESearchDir::FromStart,TokenStart))!=INDEX_NONE){
   int32 End=L.Name.Find(TEXT("]"),ESearchCase::CaseSensitive,ESearchDir::FromStart,TokenStart+1);if(End==INDEX_NONE)break;
   FString Token=L.Name.Mid(TokenStart+1,End-TokenStart-1).TrimStartAndEnd();
   if(Token.StartsWith(TEXT("data.")))L.DataPath=Token;
   else if(Token.StartsWith(TEXT("fill=")))L.ColorParameter=Token.Mid(5).TrimStartAndEnd();
   TokenStart=End+1;
  }
  if(L.DataPath.IsEmpty()&&L.Name.StartsWith(TEXT("data.")))L.DataPath=L.Name.TrimStartAndEnd();
  if(O->HasField(TEXT("matteOnly"))&&!O->TryGetBoolField(TEXT("matteOnly"),L.MatteOnly))return Fail(TEXT("Invalid matte visibility."));
  if(O->HasField(TEXT("matte"))){
   const Obj* Matte=nullptr;FString Mode;
   if(!O->TryGetObjectField(TEXT("matte"),Matte)||!(*Matte)->TryGetStringField(TEXT("layerId"),L.MatteId)||L.MatteId.IsEmpty()||!(*Matte)->TryGetStringField(TEXT("mode"),Mode)||(Mode!=TEXT("alpha")&&Mode!=TEXT("alphaInverted")))return Fail(TEXT("Only alpha and inverted alpha track mattes are supported."));
   L.MatteInverted=Mode==TEXT("alphaInverted");
  }
  if(Kind!=TEXT("text")&&Kind!=TEXT("shape")&&Kind!=TEXT("image")&&Kind!=TEXT("backgroundExposure"))return Fail(L.Name+TEXT(": unsupported layer kind."));
  // AE colour grades / lens are not part of ScreenPass (venue4D grades in Unreal); older exports still import.
  if(Kind==TEXT("backgroundExposure"))continue;
  L.IsText=Kind==TEXT("text");L.IsImage=Kind==TEXT("image");
  if(!Num(O,TEXT("inTime"),L.InTime)||!Num(O,TEXT("outTime"),L.OutTime)||L.OutTime<L.InTime)return Fail(L.Name+TEXT(": invalid timing."));
  if(!Vectors(O,TEXT("position"),Count,L.Position)||!Vectors(O,TEXT("anchor"),Count,L.Anchor)||!Vectors(O,TEXT("scale"),Count,L.Scale)||!Scalars(O,TEXT("rotation"),Count,L.Rotation)||!Scalars(O,TEXT("opacity"),Count,L.Opacity))return Fail(L.Name+TEXT(": malformed sample channels."));
  if(O->HasField(TEXT("imageEffect"))){
   const Obj* FX=nullptr;
   if(Version!=3||!Capabilities.Contains(TEXT("shared-image-effects-v1"))||!L.IsImage||!O->TryGetObjectField(TEXT("imageEffect"),FX))return Fail(L.Name+TEXT(": image effects require schema 3 image layers."));
   if(!(*FX)->TryGetStringField(TEXT("binding"),L.ImageBinding)||L.ImageBinding.IsEmpty()||L.ImageBinding.Len()>64)return Fail(L.Name+TEXT(": invalid shared image binding."));
   for(auto Ch:L.ImageBinding)if(!FChar::IsAlnum(Ch)&&Ch!='_'&&Ch!='-'&&Ch!='.')return Fail(L.Name+TEXT(": binding must use letters, numbers, underscore, dash or dot."));
   if(!(*FX)->TryGetStringField(TEXT("mode"),L.ImageMode)||(L.ImageMode!=TEXT("original")&&L.ImageMode!=TEXT("silhouette")&&L.ImageMode!=TEXT("outline"))||!Color(*FX,TEXT("color"),L.Color)||!Num(*FX,TEXT("width"),L.OutlineWidth)||L.OutlineWidth<0||L.OutlineWidth>64||!(*FX)->TryGetStringField(TEXT("alignment"),L.OutlineAlignment)||(L.OutlineAlignment!=TEXT("inside")&&L.OutlineAlignment!=TEXT("center")&&L.OutlineAlignment!=TEXT("outside"))||!(*FX)->TryGetStringField(TEXT("contours"),L.OutlineContours)||(L.OutlineContours!=TEXT("all")&&L.OutlineContours!=TEXT("exterior")))return Fail(L.Name+TEXT(": invalid image effect settings."));
   for(const auto& S:L.Scale)if(S.X<=0||!FMath::IsNearlyEqual(S.X,S.Y,.0001))return Fail(L.Name+TEXT(": image effects require positive uniform scale."));
  }
  if(O->HasField(TEXT("textStroke"))){
   const Obj* Stroke=nullptr;
   if(!L.IsText||!Capabilities.Contains(TEXT("centered-text-stroke-v1"))||!O->TryGetObjectField(TEXT("textStroke"),Stroke)||!Num(*Stroke,TEXT("width"),L.TextStrokeWidth)||L.TextStrokeWidth<=0||L.TextStrokeWidth>64||!Color(*Stroke,TEXT("color"),L.TextStrokeColor)||!(*Stroke)->TryGetBoolField(TEXT("fill"),L.TextFill)||!(*Stroke)->TryGetBoolField(TEXT("overFill"),L.StrokeOverFill))return Fail(L.Name+TEXT(": invalid centered text stroke."));
  }
  if(O->HasField(TEXT("textAlignment"))||O->HasField(TEXT("textAdvance"))){
   FString Alignment;
   if(!L.IsText||!Capabilities.Contains(TEXT("text-alignment-v1"))||!O->TryGetStringField(TEXT("textAlignment"),Alignment)||!Num(O,TEXT("textAdvance"),L.TextAdvance)||L.TextAdvance<0||(Alignment!=TEXT("left")&&Alignment!=TEXT("center")&&Alignment!=TEXT("right")))return Fail(L.Name+TEXT(": invalid text alignment or advance."));
   L.TextAlignment=Alignment==TEXT("center")?EScreenPassTextAlignment::Center:Alignment==TEXT("right")?EScreenPassTextAlignment::Right:EScreenPassTextAlignment::Left;
  }else if(L.IsText&&Capabilities.Contains(TEXT("text-alignment-v1")))return Fail(L.Name+TEXT(": missing text alignment."));
  if(L.IsText){
   if(!O->TryGetStringField(TEXT("text"),L.Text)||L.Text.Len()>512||!O->TryGetStringField(TEXT("font"),L.FontName)||!O->TryGetStringField(TEXT("fontPath"),L.FontPath)||!Num(O,TEXT("fontSize"),L.FontSize)||L.FontSize<=0||L.FontSize>4096||!Color(O,TEXT("color"),L.Color))return Fail(L.Name+TEXT(": invalid text."));
   const TArray<TSharedPtr<FJsonValue>>* Glyphs=nullptr; if(!O->TryGetArrayField(TEXT("glyphs"),Glyphs)||Glyphs->Num()!=L.Text.Len())return Fail(L.Name+TEXT(": missing measured glyph positions.")); for(auto& G:*Glyphs){const Obj* GO=nullptr;double X;if(!G->TryGetObject(GO)||!Num(*GO,TEXT("x"),X))return Fail(TEXT("Invalid glyph position."));L.GlyphPositions.Add(X);}
   for(TCHAR C:L.Text)if(C<32||C>126)return Fail(L.Name+TEXT(": profile supports single-line ASCII text only."));
   for(int32 F=0;F<Count;F++)if(!FMath::IsNearlyZero(L.Rotation[F])||!FMath::IsNearlyEqual(L.Scale[F].X,L.Scale[F].Y)||L.Scale[F].X<=0)return Fail(L.Name+TEXT(": rotated/nonuniform text scale unsupported."));
   if(O->HasField(TEXT("selectorStart"))){
    if(!Scalars(O,TEXT("selectorStart"),Count,L.SelectorStart)||!Vec(O->TryGetField(TEXT("animatorPosition")),L.AnimatorPosition)||!Num(O,TEXT("animatorOpacity"),L.AnimatorOpacity))return Fail(L.Name+TEXT(": invalid text animator."));
    const TArray<TSharedPtr<FJsonValue>>* Settings=nullptr;if(!O->TryGetArrayField(TEXT("selectorSettings"),Settings))return Fail(L.Name+TEXT(": missing selector settings."));
    TMap<FString,double> Expected={{TEXT("ADBE Text Range Units"),1},{TEXT("ADBE Text Range Type2"),1},{TEXT("ADBE Text Selector Mode"),1},{TEXT("ADBE Text Selector Max Amount"),100},{TEXT("ADBE Text Range Shape"),1},{TEXT("ADBE Text Selector Smoothness"),100},{TEXT("ADBE Text Levels Max Ease"),0},{TEXT("ADBE Text Levels Min Ease"),0},{TEXT("ADBE Text Randomize Order"),0},{TEXT("ADBE Text Random Seed"),0}};
    for(auto& S:*Settings){const Obj* SO=nullptr;FString N;double V;if(!S->TryGetObject(SO)||!(*SO)->TryGetStringField(TEXT("name"),N)||!Num(*SO,TEXT("value"),V)||!Expected.Contains(N)||Expected[N]!=V)return Fail(L.Name+TEXT(": unsupported selector configuration."));Expected.Remove(N);}
    if(Expected.Num())return Fail(L.Name+TEXT(": incomplete selector configuration."));
   }
  }else if(L.IsImage){
   if(!O->TryGetStringField(TEXT("imageFile"),L.ImageFile)||L.ImageFile.IsEmpty()||!L.ImageFile.EndsWith(TEXT(".png"),ESearchCase::IgnoreCase)||!Vec(O->TryGetField(TEXT("imageSize")),L.ImageSize)||L.ImageSize.X<1||L.ImageSize.Y<1||L.ImageSize.X>8192||L.ImageSize.Y>8192)return Fail(L.Name+TEXT(": invalid PNG image layer."));
  }else{
   const TArray<TSharedPtr<FJsonValue>>* Paths=nullptr;if(!O->TryGetArrayField(TEXT("paths"),Paths)||Paths->Num()>1024)return Fail(L.Name+TEXT(": invalid paths."));
   for(auto& PV:*Paths){
    const Obj* PO=nullptr;if(!PV->TryGetObject(PO))return Fail(TEXT("Invalid path object."));
    auto PObj=*PO;FScreenPassPath P;double Opacity,Stroke;
    if(!Color(PObj,TEXT("color"),P.Color)||!Num(PObj,TEXT("opacity"),Opacity)||!Num(PObj,TEXT("strokeWidth"),Stroke)||Opacity<0||Opacity>1||Stroke<0||Stroke>1024||!PObj->TryGetBoolField(TEXT("closed"),P.Closed))return Fail(L.Name+TEXT(": invalid path paint."));
    P.Opacity=Opacity;P.StrokeWidth=Stroke;
    const TArray<TSharedPtr<FJsonValue>>* Points=nullptr;if(!PObj->TryGetArrayField(TEXT("points"),Points)||Points->Num()<2||Points->Num()>8192)return Fail(L.Name+TEXT(": invalid vertices."));
    for(auto& V:*Points){FVector2D Point;if(!Vec(V,Point))return Fail(TEXT("Invalid vertex."));P.Points.Add(Point);}
    if(Stroke==0&&(!P.Closed||!Triangulate(P)))return Fail(L.Name+TEXT(": polygon cannot be triangulated."));
    L.Paths.Add(MoveTemp(P));
   }
  }
  if(Version>=2){
   const TArray<TSharedPtr<FJsonValue>>* Curves=nullptr;
   if(!O->TryGetArrayField(TEXT("curves"),Curves)||Curves->Num()!=9)return Fail(L.Name+TEXT(": missing original curves."));
   for(auto& CV:*Curves){
    const Obj* CO=nullptr;FScreenPassCurve C;const TArray<TSharedPtr<FJsonValue>> *Keys=nullptr,*Checks=nullptr;
    if(!CV->TryGetObject(CO)||!Num(*CO,TEXT("defaultValue"),C.DefaultValue)||!(*CO)->TryGetArrayField(TEXT("keys"),Keys)||Keys->Num()>10000||!(*CO)->TryGetArrayField(TEXT("checks"),Checks)||Checks->IsEmpty()||Checks->Num()>120000)return Fail(L.Name+TEXT(": invalid curve."));
    double Previous=-DBL_MAX;
    for(auto& KV:*Keys){
     const Obj* KO=nullptr;FScreenPassCurveKey K;
     if(!KV->TryGetObject(KO)||!Num(*KO,TEXT("time"),K.Time)||FMath::Abs(K.Time)>36000||K.Time<=Previous||!Num(*KO,TEXT("value"),K.Value)||!Num(*KO,TEXT("inSlope"),K.InSlope)||!Num(*KO,TEXT("outSlope"),K.OutSlope)||!Num(*KO,TEXT("inWeight"),K.InWeight)||!Num(*KO,TEXT("outWeight"),K.OutWeight)||K.InWeight<0||K.OutWeight<0||!(*KO)->TryGetStringField(TEXT("mode"),K.Mode)||(K.Mode!=TEXT("hold")&&K.Mode!=TEXT("linear")&&K.Mode!=TEXT("bezier")))return Fail(L.Name+TEXT(": invalid original key."));
     Previous=K.Time;C.Keys.Add(K);
    }
    for(auto& Ref:*Checks){const Obj* RO=nullptr;double T,V;if(!Ref->TryGetObject(RO)||!Num(*RO,TEXT("time"),T)||!Num(*RO,TEXT("value"),V)||T<0||T>Duration+.001)return Fail(L.Name+TEXT(": invalid curve reference."));C.Checks.Add(FVector2D(T,V));}
    L.Curves.Add(MoveTemp(C));
   }
  }
  D->Layers.Add(MoveTemp(L));
 }
 TMap<FString,const FScreenPassLayer*> Bindings;
 for(const auto& L:D->Layers)if(!L.ImageBinding.IsEmpty()){
  if(L.ImageSize.X>2048||L.ImageSize.Y>2048)return Fail(L.Name+TEXT(": image effects support at most 2048 pixels per source axis."));
  if(const auto* Other=Bindings.Find(L.ImageBinding)){if((*Other)->ImageFile!=L.ImageFile||(*Other)->ImageSize!=L.ImageSize)return Fail(L.Name+TEXT(": shared binding has conflicting PNG sources."));}else Bindings.Add(L.ImageBinding,&L);
  if(L.ImageMode==TEXT("outline"))for(auto S:L.Scale)if(L.OutlineWidth/(S.X/100.)>126)return Fail(L.Name+TEXT(": outline exceeds prepared padding at this scale."));
 }
 if(Bindings.Num()>4)return Fail(TEXT("Image effects support at most four shared image bindings per overlay."));
 double PreparedBytes=0;for(const auto& B:Bindings){const auto S=B.Value->ImageSize;PreparedBytes+=4.*(S.X*S.Y+(S.X+256)*(S.Y+256));}
 if(PreparedBytes>128.*1024.*1024.)return Fail(TEXT("Prepared images exceed the 128 MiB per-overlay budget."));
 // Resolve after every layer is parsed: matte sources can appear anywhere in AE's stack.
 TSet<FString> OffscreenLayers,ReferencedMattes;
 for(const auto& L:D->Layers)if(!L.MatteId.IsEmpty()){
  const auto* M=D->Layers.FindByPredicate([&](const auto& Candidate){return Candidate.Id==L.MatteId;});
  if(!M||M==&L||!M->MatteId.IsEmpty())return Fail(L.Name+TEXT(": missing/self/chained matte is unsupported."));
  OffscreenLayers.Add(L.Id);OffscreenLayers.Add(M->Id);ReferencedMattes.Add(M->Id);
 }
 for(const auto& L:D->Layers)if(L.MatteOnly&&!ReferencedMattes.Contains(L.Id))return Fail(L.Name+TEXT(": orphan hidden matte source."));
 // RGBA8 full-canvas intermediates. Reject excessive allocations explicitly rather than dropping mattes.
 const int32 MatteSamples=MatteRasterScale(FVector2D(W,H));
 if(double(OffscreenLayers.Num()-ReferencedMattes.Num()+ReferencedMattes.Num()*MatteSamples*MatteSamples)*W*H>64.*1024.*1024.)return Fail(TEXT("Track matte buffers exceed the 256 MiB per-overlay budget; reduce canvas size or matte layer count."));
 return D;
}
double FScreenPassDocument::Sample(const TArray<double>& V,double Frame){
 if(V.IsEmpty())return 0;Frame=FMath::Clamp(Frame,0.,double(V.Num()-1));int32 I=FMath::FloorToInt(Frame);return FMath::Lerp(V[I],V[FMath::Min(I+1,V.Num()-1)],Frame-I);
}
FVector2D FScreenPassDocument::Sample(const TArray<FVector2D>& V,double Frame){
 if(V.IsEmpty())return FVector2D::ZeroVector;Frame=FMath::Clamp(Frame,0.,double(V.Num()-1));int32 I=FMath::FloorToInt(Frame);return FMath::Lerp(V[I],V[FMath::Min(I+1,V.Num()-1)],Frame-I);
}

