#include "ScreenPassAnimation.h"
#include "MovieScene.h"
#include "ScreenPassDocument.h"
#include "Channels/MovieSceneChannelProxy.h"

UScreenPassAnimationSection::UScreenPassAnimationSection(const FObjectInitializer& Init):Super(Init){
 if(auto* Scene=GetTypedOuter<UMovieScene>()){PositionX.SetTickResolution(Scene->GetTickResolution());PositionY.SetTickResolution(Scene->GetTickResolution());Opacity.SetTickResolution(Scene->GetTickResolution());}
 AnchorX.SetDefault(0);AnchorY.SetDefault(0);ScaleX.SetDefault(100);ScaleY.SetDefault(100);Rotation.SetDefault(0);SelectorStart.SetDefault(100);
 PositionX.SetDefault(0);PositionY.SetDefault(0);Opacity.SetDefault(100);
 RebuildChannelProxy();
}
void UScreenPassAnimationSection::RebuildChannelProxy(){
 FMovieSceneChannelProxyData Data;
 if(OriginalChannels.Num()==9){
  const TCHAR* Names[]={TEXT("Position X"),TEXT("Position Y"),TEXT("Opacity (%)"),TEXT("Anchor X"),TEXT("Anchor Y"),TEXT("Scale X (%)"),TEXT("Scale Y (%)"),TEXT("Rotation (degrees)"),TEXT("Text reveal (%)")};
  for(int32 I=0;I<9;++I){
#if WITH_EDITOR
   FMovieSceneChannelMetaData Meta;Meta.SetIdentifiers(FName(Names[I]),FText::FromString(Names[I]));Meta.SortOrder=I;Meta.bCanCollapseToTrack=false;
   Data.Add(OriginalChannels[I],Meta,TMovieSceneExternalValue<float>());
#else
   Data.Add(OriginalChannels[I]);
#endif
  }
  ChannelProxy=MakeShared<FMovieSceneChannelProxy>(MoveTemp(Data));return;
 }
#if WITH_EDITOR
 auto Add=[&](FMovieSceneFloatChannel& Channel,FName Id,const TCHAR* Label,int32 Order){
  FMovieSceneChannelMetaData Meta;Meta.SetIdentifiers(Id,FText::FromString(Label));Meta.SortOrder=Order;Meta.bCanCollapseToTrack=false;
  Data.Add(Channel,Meta,TMovieSceneExternalValue<float>());
 };
 Add(PositionX,"PositionX",TEXT("Position X"),0);
 Add(PositionY,"PositionY",TEXT("Position Y"),1);
 Add(Opacity,"Opacity",TEXT("Opacity (%)"),2);
 Add(AnchorX,"AnchorX",TEXT("Anchor X"),3);Add(AnchorY,"AnchorY",TEXT("Anchor Y"),4);
 Add(ScaleX,"ScaleX",TEXT("Scale X (%)"),5);Add(ScaleY,"ScaleY",TEXT("Scale Y (%)"),6);
 Add(Rotation,"Rotation",TEXT("Rotation (degrees)"),7);Add(SelectorStart,"SelectorStart",TEXT("Text reveal (%)"),8);
#else
 for(auto* Channel:Channels())Data.Add(*Channel);
#endif
 ChannelProxy=MakeShared<FMovieSceneChannelProxy>(MoveTemp(Data));
}
bool UScreenPassAnimationTrack::SupportsType(TSubclassOf<UMovieSceneSection> Class) const{return Class==UScreenPassAnimationSection::StaticClass();}
UMovieSceneSection* UScreenPassAnimationTrack::CreateNewSection(){return NewObject<UScreenPassAnimationSection>(this,NAME_None,RF_Transactional);}
UScreenPassAnimation::UScreenPassAnimation(const FObjectInitializer& Init):Super(Init){
 MovieScene=CreateDefaultSubobject<UMovieScene>(TEXT("MovieScene"));
 MovieScene->SetFlags(RF_Transactional);
}
void UScreenPassAnimation::Initialize(double Duration,double Rate){
 MovieScene->SetTickResolutionDirectly(FFrameRate(60000,1));
 FFrameRate Display(FMath::RoundToInt(Rate),1);
 for(int32 Nominal:{24,30,60,120})if(FMath::Abs(Rate-Nominal*1000./1001.)<.001)Display=FFrameRate(Nominal*1000,1001);
 MovieScene->SetDisplayRate(Display);
 MovieScene->SetPlaybackRange(0,FMath::Max(1,FMath::CeilToInt(Duration*60000)));
#if WITH_EDITOR
 MovieScene->SetWorkingRange(0,Duration+1);MovieScene->SetViewRange(0,Duration);
#endif
}
FScreenPassLayerPose UScreenPassAnimation::Evaluate(const FString& Id,double Seconds) const{
 FScreenPassLayerPose Result;if(!MovieScene||!FMath::IsFinite(Seconds))return Result;
 const FFrameTime Time=MovieScene->GetTickResolution().AsFrameTime(Seconds);
 for(auto* Base:MovieScene->GetTracks())if(auto* Track=Cast<UScreenPassAnimationTrack>(Base)){
  if(Track->LayerId!=Id||Track->IsEvalDisabled())continue;
  for(auto* BaseSection:Track->GetAllSections())if(auto* Section=Cast<UScreenPassAnimationSection>(BaseSection)){
   if(!Section->IsActive()||!Section->GetRange().Contains(Time.FloorToFrame()))continue;
   if(Section->Imported){
    Result.HasSource=true;
    const auto Channels=Section->Channels();float V[9]={0,0,100,0,0,100,100,0,100};
    for(int32 C=0;C<9;++C)FScreenPassFloatChannel::EvaluateExact(*Channels[C],Time,V[C]);
    Result.Position=FVector2D(V[0],V[1]);Result.SourceOpacity=V[2];Result.Anchor=FVector2D(V[3],V[4]);Result.Scale=FVector2D(V[5],V[6]);Result.Rotation=V[7];Result.SelectorStart=V[8];
    continue;
   }
   float X=0,Y=0,Alpha=100;
   Section->PositionX.Evaluate(Time,X);Section->PositionY.Evaluate(Time,Y);Section->Opacity.Evaluate(Time,Alpha);
   if(FMath::IsFinite(X)&&FMath::IsFinite(Y))Result.Offset+=FVector2D(X,Y);
   if(FMath::IsFinite(Alpha))Result.Opacity*=FMath::Clamp(Alpha/100.f,0.f,1.f);
  }
 }
 return Result;
}
UScreenPassAnimationSection* UScreenPassAnimation::FindOrAddLayer(const FString& Id,const FString& Name,bool Imported){
 UScreenPassAnimationTrack* Track=nullptr;
 for(auto* Base:MovieScene->GetTracks())if(auto* Candidate=Cast<UScreenPassAnimationTrack>(Base))if(Candidate->LayerId==Id && !Candidate->GetAllSections().IsEmpty() && CastChecked<UScreenPassAnimationSection>(Candidate->GetAllSections()[0])->Imported==Imported){Track=Candidate;break;}
 if(Track)for(auto* S:Track->GetAllSections())if(auto* Section=Cast<UScreenPassAnimationSection>(S))return Section;
 MovieScene->Modify();
 if(!Track){Track=MovieScene->AddTrack<UScreenPassAnimationTrack>();Track->LayerId=Id;}
 Track->Modify();
#if WITH_EDITORONLY_DATA
 Track->SetDisplayName(FText::FromString(Name));
#endif
 auto* Section=CastChecked<UScreenPassAnimationSection>(Track->CreateNewSection());
 Section->Imported=Imported;Section->SetRange(MovieScene->GetPlaybackRange());Track->AddSection(*Section);
 return Section;
}



namespace {
bool BuildOriginalChannel(const FScreenPassCurve& Curve,FFrameRate Rate,FMovieSceneFloatChannel& Out,FString& Error){
 Out.SetTickResolution(Rate);Out.SetDefault(Curve.DefaultValue);
 int32 Previous=MIN_int32;
 for(const auto& K:Curve.Keys){
  const FFrameNumber Time=Rate.AsFrameTime(K.Time).RoundToFrame();
  if(Time.Value<=Previous){Error=TEXT("Original keys collide at the timeline tick resolution.");return false;}Previous=Time.Value;
  FMovieSceneFloatValue V(K.Value);V.InterpMode=K.Mode==TEXT("hold")?RCIM_Constant:K.Mode==TEXT("linear")?RCIM_Linear:RCIM_Cubic;
  V.TangentMode=RCTM_Break;V.Tangent.TangentWeightMode=RCTWM_WeightedBoth;
  V.Tangent.ArriveTangent=K.InSlope/Rate.AsDecimal();V.Tangent.LeaveTangent=K.OutSlope/Rate.AsDecimal();
  V.Tangent.ArriveTangentWeight=K.InWeight;V.Tangent.LeaveTangentWeight=K.OutWeight;
  Out.GetData().UpdateOrAddKey(Time,V);
 }
 for(auto Ref:Curve.Checks){
  float Actual=0;
  if(!FScreenPassFloatChannel::EvaluateExact(Out,Rate.AsFrameTime(Ref.X),Actual)||!FMath::IsFinite(Actual)||FMath::Abs(Actual-Ref.Y)>.02){
   Error=FString::Printf(TEXT("Curve parity failed at %.6fs: AE %.6f, Unreal %.6f. Import stopped; no sampled fallback."),Ref.X,Ref.Y,Actual);return false;
  }
 }
 return true;
}
}
bool UScreenPassAnimation::ValidateSource(const FScreenPassDocument& Document,FString& Error){
 for(const auto& L:Document.Layers)for(int32 C=0;C<L.Curves.Num();++C){
  FMovieSceneFloatChannel Channel;
  if(!BuildOriginalChannel(L.Curves[C],FFrameRate(60000,1),Channel,Error)){Error=L.Name+FString::Printf(TEXT(" channel %d: "),C)+Error;return false;}
 }
 return true;
}
TArray<FMovieSceneFloatChannel*> UScreenPassAnimationSection::Channels(){if(OriginalChannels.Num()==9){TArray<FMovieSceneFloatChannel*> Result;for(auto& C:OriginalChannels)Result.Add(&C);return Result;}return {&PositionX,&PositionY,&Opacity,&AnchorX,&AnchorY,&ScaleX,&ScaleY,&Rotation,&SelectorStart};}
void UScreenPassAnimation::ImportSource(const FScreenPassDocument& Document){
 Modify();MovieScene->Modify();
 const auto Rate=MovieScene->GetTickResolution();const auto OldRange=MovieScene->GetPlaybackRange();
 const int32 End=FMath::CeilToInt(Document.Duration*Rate.AsDecimal());MovieScene->SetPlaybackRange(0,End);

 for(const auto& L:Document.Layers){
  auto* Section=FindOrAddLayer(L.Id,L.Name+TEXT(" [AE]"),true);Section->Modify();if(Section->GetRange()==OldRange)Section->SetRange(MovieScene->GetPlaybackRange());
  TArray<TArray<double>> Samples;Samples.SetNum(9);
  for(auto V:L.Position){Samples[0].Add(V.X);Samples[1].Add(V.Y);}
  Samples[2]=L.Opacity;
  for(auto V:L.Anchor){Samples[3].Add(V.X);Samples[4].Add(V.Y);}
  for(auto V:L.Scale){Samples[5].Add(V.X);Samples[6].Add(V.Y);}
  Samples[7]=L.Rotation;Samples[8]=L.SelectorStart;
  if(L.Curves.Num()==9 && Section->OriginalChannels.Num()!=9){
   const auto Previous=Section->Channels();Section->OriginalChannels.SetNum(9);
   for(int32 C=0;C<9;++C)static_cast<FMovieSceneFloatChannel&>(Section->OriginalChannels[C])=*Previous[C];
   Section->RebuildChannelProxy();
  }
  Section->RebuildChannelProxy();
  const auto Channels=Section->Channels();
  for(int32 C=0;C<Channels.Num();++C){
   FMovieSceneFloatChannel Incoming;Incoming.SetTickResolution(Rate);
   Incoming.SetDefault(C==2||C==5||C==6||C==8?100:0);
   for(int32 I=0;I<Samples[C].Num();++I){
    FMovieSceneFloatValue V(Samples[C][I]);V.InterpMode=RCIM_Linear;
    Incoming.GetData().UpdateOrAddKey(Rate.AsFrameTime(I/Document.FrameRate).RoundToFrame(),V);
   }
   if(L.Curves.IsValidIndex(C)){
    Incoming=FMovieSceneFloatChannel();FString Error;
    if(!BuildOriginalChannel(L.Curves[C],Rate,Incoming,Error))continue; // Validated before SetDocument commits.
   }
   // Compare with the last imported channel so untouched channels can update independently.
   const bool Untouched=!Section->ImportBaseline.IsValidIndex(C)||FMovieSceneFloatChannel::StaticStruct()->CompareScriptStruct(Channels[C],&Section->ImportBaseline[C],0);
   if(Untouched)*Channels[C]=Incoming;
   if(!Section->ImportBaseline.IsValidIndex(C))Section->ImportBaseline.Add(Incoming);else Section->ImportBaseline[C]=Incoming;
  }
 }
}

void UScreenPassAnimationSection::PostLoad(){Super::PostLoad();RebuildChannelProxy();}
#if WITH_EDITOR
void UScreenPassAnimationSection::PostEditUndo(){Super::PostEditUndo();RebuildChannelProxy();}
#endif
bool FScreenPassFloatChannel::EvaluateExact(const FMovieSceneFloatChannel& Channel,FFrameTime Time,float& Value){
 const auto Data=Channel.GetData();const auto Times=Data.GetTimes();const auto Values=Data.GetValues();
 if(Times.Num()<2||Time<=FFrameTime(Times[0])||Time>=FFrameTime(Times.Last()))return Channel.Evaluate(Time,Value);
 int32 Lo=0,Hi=Times.Num()-1;while(Hi-Lo>1){const int32 Mid=(Lo+Hi)/2;if(Time<FFrameTime(Times[Mid]))Hi=Mid;else Lo=Mid;}
 const auto& A=Values[Lo];const auto& B=Values[Hi];
 const double U=(Time.AsDecimal()-Times[Lo].Value)/(Times[Hi].Value-Times[Lo].Value);
 if(A.InterpMode==RCIM_Constant){Value=A.Value;return true;}
 if(A.InterpMode==RCIM_Linear){Value=FMath::Lerp(A.Value,B.Value,U);return true;}
 const double Rate=Channel.GetTickResolution().AsDecimal(),Duration=(Times[Hi].Value-Times[Lo].Value)/Rate;
 const double SA=A.Tangent.LeaveTangent*Rate,SB=B.Tangent.ArriveTangent*Rate;
 const bool WA=A.Tangent.TangentWeightMode==RCTWM_WeightedBoth||A.Tangent.TangentWeightMode==RCTWM_WeightedLeave;
 const bool WB=B.Tangent.TangentWeightMode==RCTWM_WeightedBoth||B.Tangent.TangentWeightMode==RCTWM_WeightedArrive;
 const double DXA=WA?A.Tangent.LeaveTangentWeight/FMath::Sqrt(1+SA*SA):Duration/3;
 const double DXB=WB?B.Tangent.ArriveTangentWeight/FMath::Sqrt(1+SB*SB):Duration/3;
 auto Bezier=[](double P0,double P1,double P2,double P3,double T){double R=1-T;return R*R*R*P0+3*R*R*T*P1+3*R*T*T*P2+T*T*T*P3;};
 double Left=0,Right=1;for(int32 I=0;I<48;++I){double T=(Left+Right)*.5;if(Bezier(0,DXA/Duration,1-DXB/Duration,1,T)<U)Left=T;else Right=T;}
 Value=Bezier(A.Value,A.Value+SA*DXA,B.Value-SB*DXB,B.Value,(Left+Right)*.5);return FMath::IsFinite(Value);
}
