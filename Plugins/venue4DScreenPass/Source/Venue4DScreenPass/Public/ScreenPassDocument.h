#pragma once
#include "CoreMinimal.h"
#include "ScreenPassTextFit.h"
struct FScreenPassCurveKey {
 double Time=0,Value=0,InSlope=0,OutSlope=0,InWeight=0,OutWeight=0;
 FString Mode;
};
struct FScreenPassCurve {
 double DefaultValue=0;
 TArray<FScreenPassCurveKey> Keys;
 TArray<FVector2D> Checks;
};
struct FScreenPassPath {
 TArray<FVector2D> Points;
 TArray<uint32> Indices;
 FLinearColor Color=FLinearColor::White;
 float Opacity=1, StrokeWidth=0;
 bool Closed=true;
};
struct FScreenPassLayer {
 FString Id,Name,Text,FontName,FontPath;
 FString DataPath,ColorParameter; // AE tokens parsed once when loading the document.
 EScreenPassTextAlignment TextAlignment=EScreenPassTextAlignment::Left;
 double TextAdvance=-1;
 bool IsText=false,IsImage=false;
 // Disabled AE matte sources still participate in alpha evaluation, but do not draw normally.
 bool MatteOnly=false,MatteInverted=false;
 FString MatteId;
 FString ImageFile;
 FString ImageBinding,ImageMode=TEXT("original"),OutlineAlignment=TEXT("center"),OutlineContours=TEXT("all");
 double OutlineWidth=4;
 bool TextFill=true,StrokeOverFill=true;
 double TextStrokeWidth=0;
 FLinearColor TextStrokeColor=FLinearColor::White;
 FVector2D ImageSize=FVector2D::ZeroVector;
 double InTime=0,OutTime=0,FontSize=12,AnimatorOpacity=100;
 FLinearColor Color=FLinearColor::White;
 FVector2D AnimatorPosition=FVector2D::ZeroVector;
 TArray<FVector2D> Position,Anchor,Scale;
 TArray<double> Rotation,Opacity,SelectorStart,GlyphPositions;
 TArray<FScreenPassPath> Paths;
 TArray<FScreenPassCurve> Curves;
};
struct VENUE4DSCREENPASS_API FScreenPassDocument {
 FVector2D Size=FVector2D(1920,1080);
 double FrameRate=60,Duration=8;
 FString Name,TemplateGuid;
 int32 Revision=0;
 TArray<FScreenPassLayer> Layers;
 static int32 MatteRasterScale(FVector2D Size){const double Side=FMath::Max(Size.X,Size.Y);return Side<=1024?4:2;}
 static TSharedPtr<FScreenPassDocument> Parse(const FString& Json,FString& Error);
 static double Sample(const TArray<double>& Values,double Frame);
 static FVector2D Sample(const TArray<FVector2D>& Values,double Frame);
};

