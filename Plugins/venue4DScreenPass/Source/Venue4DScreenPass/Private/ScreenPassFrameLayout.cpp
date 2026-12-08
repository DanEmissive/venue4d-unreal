#include "ScreenPassFrameLayout.h"
FScreenPassFrameLayout FScreenPassFrameLayout::Make(const FSlateRect& Frame,FVector2D Source,FVector2D Safe,bool Cover){
 FScreenPassFrameLayout R;R.Frame=Frame;
 Source.X=FMath::Max(1.,Source.X);Source.Y=FMath::Max(1.,Source.Y);
 const FVector2D Size(FMath::Max(0.f,Frame.Right-Frame.Left),FMath::Max(0.f,Frame.Bottom-Frame.Top));
 R.Scale=Cover?FMath::Max(Size.X/Source.X,Size.Y/Source.Y):FMath::Min(Size.X/Source.X,Size.Y/Source.Y);
 R.Offset=FVector2D(Frame.Left,Frame.Top)+(Size-Source*R.Scale)*.5;
 R.Content=FSlateRect(R.Offset.X,R.Offset.Y,R.Offset.X+Source.X*R.Scale,R.Offset.Y+Source.Y*R.Scale);
 Safe.X=FMath::Clamp(Safe.X,0.,Source.X);Safe.Y=FMath::Clamp(Safe.Y,0.,Source.Y);
 const FVector2D P=R.Offset+(Source-Safe)*(.5*R.Scale);
 R.TitleSafe=FSlateRect(P.X,P.Y,P.X+Safe.X*R.Scale,P.Y+Safe.Y*R.Scale);return R;
}
