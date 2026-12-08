#include "ScreenPassClipEditing.h"
#include "ScreenPassClipTrack.h"
#include "ScreenPassAsset.h"
#include "MovieScene.h"
#include "ScopedTransaction.h"

bool EditOverlayClip(UScreenPassClipSection& Clip,UScreenPassAsset* Asset,bool FitDuration,FString& Error){
 Error.Reset();
 auto* Scene=Clip.GetTypedOuter<UMovieScene>();
 auto* Track=Clip.GetTypedOuter<UScreenPassClipTrack>();
 auto Document=Asset?Asset->GetDocument():nullptr;
 if(!Scene||!Track||!Document){Error=TEXT("Select a valid overlay clip and asset.");return false;}
 if(Scene->IsReadOnly()||Clip.IsLocked()){Error=TEXT("The sequence or clip is locked.");return false;}
 auto Range=Clip.GetRange();
 if(FitDuration){
  if(!Clip.HasStartFrame()||!FMath::IsFinite(Clip.SourceOffset)||Clip.SourceOffset<0||!FMath::IsFinite(Clip.PlayRate)||Clip.PlayRate<=0||Clip.SourceOffset>=Document->Duration){Error=TEXT("Fit requires a finite start, positive play rate and a source offset inside the animation.");return false;}
  const double Frames=(Document->Duration-Clip.SourceOffset)/Clip.PlayRate*Scene->GetTickResolution().AsDecimal();
  const double End=double(Clip.GetInclusiveStartFrame().Value)+FMath::CeilToDouble(Frames);
  if(!FMath::IsFinite(Frames)||Frames<=0||Frames>MAX_int32||End>MAX_int32||End<MIN_int32){Error=TEXT("Source duration exceeds the supported timeline range.");return false;}
  Range.SetUpperBound(TRangeBound<FFrameNumber>::Exclusive(FFrameNumber(int32(End))));
  for(auto* Other:Track->GetAllSections())if(Other!=&Clip&&Other->IsActive()&&Other->GetRange().Overlaps(Range)){Error=TEXT("The fitted clip would overlap another overlay clip. Move that clip or keep the existing timing.");return false;}
 }
 const FScopedTransaction Transaction(FText::FromString(FitDuration?"Replace or fit overlay clip":"Replace overlay clip"));
 Clip.Modify();Clip.Overlay=Asset;
 if(FitDuration)Clip.SetRange(Range);
 Clip.MarkAsChanged();Scene->MarkAsChanged();Clip.MarkPackageDirty();return true;
}
