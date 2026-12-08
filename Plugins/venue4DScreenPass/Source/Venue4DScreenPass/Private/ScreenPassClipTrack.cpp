#include "ScreenPassClipTrack.h"
#include "ScreenPassActor.h"
#include "ScreenPassAsset.h"
#include "Evaluation/MovieSceneEvaluation.h"
#include "IMovieScenePlayer.h"
#include "MovieScene.h"

UScreenPassClipSection::UScreenPassClipSection(const FObjectInitializer& Init):Super(Init){EvalOptions.CompletionMode=EMovieSceneCompletionMode::RestoreState;}
double UScreenPassClipSection::SourceTime(FFrameTime Time,FFrameRate Rate) const{return SourceOffset+Rate.AsSeconds(Time-GetInclusiveStartFrame())*FMath::Max(.001,PlayRate);}
void UScreenPassClipSection::TrimSection(FQualifiedFrameTime Time,bool Left,bool DeleteKeys){
 const double Offset=SourceTime(FFrameRate::TransformTime(Time.Time,Time.Rate,GetTypedOuter<UMovieScene>()->GetTickResolution()),GetTypedOuter<UMovieScene>()->GetTickResolution());
 if(Left&&TryModify())SourceOffset=FMath::Max(0.,Offset);
 Super::TrimSection(Time,Left,DeleteKeys);
}
UMovieSceneSection* UScreenPassClipSection::SplitSection(FQualifiedFrameTime Time,bool DeleteKeys){
 const auto Rate=GetTypedOuter<UMovieScene>()->GetTickResolution();const double Offset=SourceTime(FFrameRate::TransformTime(Time.Time,Time.Rate,Rate),Rate);
 auto* Right=Cast<UScreenPassClipSection>(Super::SplitSection(Time,DeleteKeys));if(Right)Right->SourceOffset=Offset;return Right;
}
UMovieSceneSection* UScreenPassClipTrack::CreateNewSection(){return NewObject<UScreenPassClipSection>(this,NAME_None,RF_Transactional);}
UScreenPassClipSection* UScreenPassClipTrack::AddClip(UScreenPassAsset* Asset,FFrameNumber Start,FFrameRate Rate){
 if(!Asset||!Asset->GetDocument())return nullptr;
 Modify();auto* S=CastChecked<UScreenPassClipSection>(CreateNewSection());S->Overlay=Asset;
 S->SetRange(TRange<FFrameNumber>(Start,Start+FMath::Max(1,Rate.AsFrameNumber(Asset->GetDocument()->Duration).Value)));AddSection(*S);return S;
}
FMovieSceneEvalTemplatePtr UScreenPassClipTrack::CreateTemplateForSection(const UMovieSceneSection& Section) const{return FScreenPassClipTemplate(*CastChecked<UScreenPassClipSection>(&Section));}
FScreenPassClipTemplate::FScreenPassClipTemplate(const UScreenPassClipSection& S):Overlay(S.Overlay),Start(S.GetInclusiveStartFrame()),SourceOffset(S.SourceOffset),PlayRate(S.PlayRate){}
namespace {
struct FScreenPassRestore : IMovieScenePreAnimatedToken {
 TWeakObjectPtr<UScreenPassAsset> Asset;float Time;bool Visible,AutoPlay;
 explicit FScreenPassRestore(const AScreenPassActor& A):Asset(A.Overlay),Time(A.Time),Visible(A.Visible),AutoPlay(A.AutoPlay){}
 virtual void RestoreState(UObject& Object,const UE::MovieScene::FRestoreStateParams&) override{
  auto& A=*CastChecked<AScreenPassActor>(&Object);A.Overlay=Asset.Get();A.Time=Time;A.Visible=Visible;A.AutoPlay=AutoPlay;A.UpdateOutput();
 }
};
struct FScreenPassRestoreProducer : IMovieScenePreAnimatedTokenProducer {
 static FMovieSceneAnimTypeID TypeID(){return TMovieSceneAnimTypeID<FScreenPassRestoreProducer>();}
 virtual IMovieScenePreAnimatedTokenPtr CacheExistingState(UObject& Object) const override{return FScreenPassRestore(*CastChecked<AScreenPassActor>(&Object));}
};
struct FScreenPassClipToken : IMovieSceneExecutionToken {
 UScreenPassAsset* Asset;double Time;
 FScreenPassClipToken(UScreenPassAsset* InAsset,double InTime):Asset(InAsset),Time(InTime){}
 virtual void Execute(const FMovieSceneContext&,const FMovieSceneEvaluationOperand& Operand,FPersistentEvaluationData&,IMovieScenePlayer& Player) override{
  for(auto Object:Player.FindBoundObjects(Operand))if(auto* A=Cast<AScreenPassActor>(Object.Get())){
   Player.SavePreAnimatedState(*A,FScreenPassRestoreProducer::TypeID(),FScreenPassRestoreProducer());
   A->AutoPlay=false;A->Overlay=Asset;A->Time=Time;
   const auto D=Asset?Asset->GetDocument():nullptr;A->Visible=D&&Time>=0&&Time<D->Duration;A->UpdateOutput();
  }
 }
};
}
void FScreenPassClipTemplate::Evaluate(const FMovieSceneEvaluationOperand&,const FMovieSceneContext& Context,const FPersistentEvaluationData&,FMovieSceneExecutionTokens& Tokens) const{
 Tokens.Add(FScreenPassClipToken(Overlay,SourceOffset+Context.GetFrameRate().AsSeconds(Context.GetTime()-Start)*FMath::Max(.001,PlayRate)));
}
