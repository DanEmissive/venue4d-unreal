#include "ScreenPassTextFit.h"
FVector2D FScreenPassTextFitSettings::CalculateScale(FVector2D Size) const {
 if(Mode==EScreenPassTextFitMode::None || !FMath::IsFinite(Size.X) || !FMath::IsFinite(Size.Y) || Size.X<=0 || Size.Y<=0)return FVector2D(1,1);
 const bool Width=FMath::IsFinite(MaxWidth)&&MaxWidth>0;
 const bool Height=FMath::IsFinite(MaxHeight)&&MaxHeight>0;
 if(!Width&&!Height)return FVector2D(1,1);
 const double X=Width?MaxWidth/Size.X:TNumericLimits<double>::Max();
 const double Y=Height?MaxHeight/Size.Y:TNumericLimits<double>::Max();
 if(Mode==EScreenPassTextFitMode::Stretch){const double H=FMath::Min(1.,Y);return FVector2D(Width?X:H,H);}
 double Uniform=FMath::Min(X,Y);
 if(Mode==EScreenPassTextFitMode::Shrink)Uniform=FMath::Min(1.,Uniform);
 return FVector2D(Uniform,Uniform);
}

