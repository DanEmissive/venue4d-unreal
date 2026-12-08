#include "ScreenPassImageSource.h"
#include "Engine/Texture2D.h"
#include "Misc/SecureHash.h"
#if WITH_EDITOR
#include "ImageUtils.h"
#include "TextureCompiler.h"
#endif
namespace {
// Exact separable squared Euclidean distance transform; finite sentinel avoids inf-inf.
void Transform1D(const TArray<float>& F,int32 N,TArray<float>& D){
 TArray<int32> V;V.SetNumUninitialized(N);TArray<double>Z;Z.SetNumUninitialized(N+1);
 int32 K=0;V[0]=0;Z[0]=-1.e30;Z[1]=1.e30;
 for(int32 Q=1;Q<N;++Q){double S;do{const int32 R=V[K];S=((double(F[Q])+double(Q)*Q)-(double(F[R])+double(R)*R))/(2.*(Q-R));if(S>Z[K])break;--K;}while(K>=0);
  ++K;V[K]=Q;Z[K]=S;Z[K+1]=1.e30;}
 K=0;for(int32 Q=0;Q<N;++Q){while(Z[K+1]<Q)++K;const double Delta=Q-V[K];D[Q]=Delta*Delta+F[V[K]];}
}
TArray<float> Distance(const TArray<uint8>& Mask,int32 W,int32 H,bool ToInside){
 TArray<float> Result;Result.SetNumUninitialized(W*H);
 const int32 N=FMath::Max(W,H);TArray<float> F,D;F.SetNumUninitialized(N);D.SetNumUninitialized(N);
 for(int32 Y=0;Y<H;++Y){for(int32 X=0;X<W;++X)F[X]=(bool(Mask[Y*W+X])==ToInside)?0.f:1.e12f;Transform1D(F,W,D);for(int32 X=0;X<W;++X)Result[Y*W+X]=D[X];}
 for(int32 X=0;X<W;++X){for(int32 Y=0;Y<H;++Y)F[Y]=Result[Y*W+X];Transform1D(F,H,D);for(int32 Y=0;Y<H;++Y)Result[Y*W+X]=D[Y];}
 return Result;
}
TArray<uint16> Signed(const TArray<uint8>& Mask,int32 W,int32 H){
 auto In=Distance(Mask,W,H,true);auto Out=Distance(Mask,W,H,false);TArray<uint16> Result;Result.SetNumUninitialized(W*H);
 for(int32 I=0;I<Result.Num();++I){float D=Mask[I]?-(FMath::Sqrt(Out[I])-.5f):(FMath::Sqrt(In[I])-.5f);Result[I]=uint16(FMath::RoundToInt(32768.f+16.f*FMath::Clamp(D,-128.f,128.f)));}return Result;
}
}
bool PrepareOverlayImageDistance(int32 Width,int32 Height,const TArray<FColor>& Pixels,TArray<FColor>& Field,FIntPoint& Min,FIntPoint& Max,FString& Error){
 if(Width<1||Height<1||Width>2048||Height>2048||Pixels.Num()!=Width*Height){Error=TEXT("Image effects require a PNG no larger than 2048 pixels per axis.");return false;}
 constexpr int32 P=UScreenPassImageSource::Padding;const int32 W=Width+2*P,H=Height+2*P;
 TArray<uint8> Mask;Mask.Init(0,W*H);Min=FIntPoint(Width,Height);Max=FIntPoint(-1,-1);bool HasBackground=false;
 for(int32 Y=0;Y<Height;++Y)for(int32 X=0;X<Width;++X){const auto A=Pixels[Y*Width+X].A;if(A<128)HasBackground=true;if(A>0){Min.X=FMath::Min(Min.X,X);Min.Y=FMath::Min(Min.Y,Y);Max.X=FMath::Max(Max.X,X);Max.Y=FMath::Max(Max.Y,Y);}Mask[(Y+P)*W+X+P]=A>=128;}
 if(Max.X<0||!HasBackground){Error=TEXT("Image effects require nonempty alpha and a transparent background.");return false;}
 bool HasContour=false;for(auto V:Mask)HasContour|=V!=0;if(!HasContour){Error=TEXT("Image alpha never reaches the 0.5 contour threshold.");return false;}
 auto All=Signed(Mask,W,H);
 // Flood only outside empty pixels; filling unreachable holes affects outlines, never source alpha.
 TArray<uint8> Outside;Outside.Init(0,W*H);TArray<int32> Queue;Queue.Reserve(W*H);Queue.Add(0);Outside[0]=1;
 for(int32 Head=0;Head<Queue.Num();++Head){int32 I=Queue[Head],X=I%W,Y=I/W;for(int32 J:{X>0?I-1:-1,X+1<W?I+1:-1,Y>0?I-W:-1,Y+1<H?I+W:-1})if(J>=0&&!Mask[J]&&!Outside[J]){Outside[J]=1;Queue.Add(J);}}
 for(int32 I=0;I<Mask.Num();++I)Mask[I]=!Outside[I];auto Exterior=Signed(Mask,W,H);
 Field.SetNumUninitialized(W*H);for(int32 I=0;I<Field.Num();++I)Field[I]=FColor(All[I]>>8,All[I]&255,Exterior[I]>>8,Exterior[I]&255);
 ++Max.X;++Max.Y;Error.Reset();return true;
}
#if WITH_EDITOR
bool UScreenPassImageSource::PreparePixels(int32 W,int32 H,const TArray<FColor>& Pixels,FString& Error){
 if(W<1||H<1||W>2048||H>2048||Pixels.Num()!=W*H){Error=TEXT("Invalid image dimensions or pixel count.");return false;}
 TArray<FColor> Field;FIntPoint Min,Max;
 FMD5 Hash;Hash.Update(reinterpret_cast<const uint8*>(Pixels.GetData()),Pixels.Num()*sizeof(FColor));Hash.Update(reinterpret_cast<const uint8*>(&W),sizeof(W));Hash.Update(reinterpret_cast<const uint8*>(&H),sizeof(H));uint8 Digest[16];Hash.Final(Digest);const FString Key=TEXT("alpha-distance-v1-")+BytesToHex(Digest,16);
 if(IsReady()&&Key==ContentHash){Error.Reset();return true;}
 if(!PrepareOverlayImageDistance(W,H,Pixels,Field,Min,Max,Error))return false;
 FCreateTexture2DParameters Params;Params.bUseAlpha=true;Params.CompressionSettings=TC_EditorIcon;Params.MipGenSettings=TMGS_NoMipmaps;Params.TextureGroup=TEXTUREGROUP_UI;
 auto* NewImage=FImageUtils::CreateTexture2D(W,H,Pixels,this,MakeUniqueObjectName(this,UTexture2D::StaticClass(),TEXT("Original")).ToString(),RF_Transactional,Params);
 Params.bSRGB=false;Params.CompressionSettings=TC_VectorDisplacementmap;
 auto* NewField=FImageUtils::CreateTexture2D(W+2*Padding,H+2*Padding,Field,this,MakeUniqueObjectName(this,UTexture2D::StaticClass(),TEXT("AlphaDistance")).ToString(),RF_Transactional,Params);
 FTextureCompilingManager::Get().FinishCompilation({NewImage,NewField});
 NewField->CompressionNone=true;NewField->Filter=TF_Bilinear;NewField->AddressX=TA_Clamp;NewField->AddressY=TA_Clamp;NewField->PostEditChange();
 FTextureCompilingManager::Get().FinishCompilation({NewImage,NewField});
 Modify();Image=NewImage;DistanceField=NewField;Size=FIntPoint(W,H);AlphaMin=Min;AlphaMax=Max;ContentHash=Key;PreparationError.Reset();MarkPackageDirty();return true;
}
void UScreenPassImageSource::Prepare(){
 if(!SourceTexture){PreparationError=TEXT("Choose Source Texture first; the last prepared image is retained.");return;}
 FImage Input;if(!SourceTexture->Source.GetMipImage(Input,0)){PreparationError=TEXT("Source texture pixels are unavailable; use a source PNG texture.");return;}
 FImage Converted;Input.CopyTo(Converted,ERawImageFormat::BGRA8,EGammaSpace::sRGB);TArray<FColor> Pixels;Pixels.Append(reinterpret_cast<const FColor*>(Converted.RawData.GetData()),Converted.SizeX*Converted.SizeY);
 FString Error;if(!PreparePixels(Converted.SizeX,Converted.SizeY,Pixels,Error))PreparationError=Error;
}
void UScreenPassImageSource::PostEditChangeProperty(FPropertyChangedEvent& Event){Super::PostEditChangeProperty(Event);if(Event.GetPropertyName()==GET_MEMBER_NAME_CHECKED(UScreenPassImageSource,SourceTexture))Prepare();}
#endif

