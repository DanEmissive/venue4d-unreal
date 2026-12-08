#include "ScreenPassAnimation.h"
#include "ClipboardTypes.h"
#include "Channels/BuiltInChannelEditors.h"
#include "ISequencerModule.h"
#include "SequencerChannelInterface.h"
#include "CurveEditorScreenSpace.h"
#include "CurveModel.h"
#include "ISequencer.h"
#include "ScopedTransaction.h"
#include "Widgets/Input/SNumericEntryBox.h"

// Retain Unreal's key/tangent editing and drawing affordances. Only curve evaluation
// and its plotted line use AE-compatible overlapping handles.
class FScreenPassCurveModel : public FCurveModel {
 TUniquePtr<FCurveModel> Native;
 TMovieSceneChannelHandle<FScreenPassFloatChannel> Channel;
public:
 FScreenPassCurveModel(TUniquePtr<FCurveModel> InNative,TMovieSceneChannelHandle<FScreenPassFloatChannel> InChannel):Native(MoveTemp(InNative)),Channel(InChannel){Native->OnCurveModified().AddRaw(this,&FScreenPassCurveModel::Changed);}
 void Changed(){OnCurveModified().Broadcast();}
 virtual bool Evaluate(double T,double& V) const override{auto* C=Channel.Get();float F=0;if(!C||!C->Evaluate(C->GetTickResolution().AsFrameTime(T),F))return false;V=F;return true;}
 virtual void DrawCurve(const FCurveEditor&,const FCurveEditorScreenSpace& Space,TArray<TTuple<double,double>>& Points) const override{
  const double Min=Space.GetInputMin(),Max=Space.GetInputMax();const int32 N=FMath::Clamp(FMath::CeilToInt(Space.GetPhysicalWidth()*2),32,8192);
  TArray<double> Times;for(int32 I=0;I<=N;++I)Times.Add(FMath::Lerp(Min,Max,double(I)/N));
  if(auto* C=Channel.Get())for(auto T:C->GetData().GetTimes()){double S=C->GetTickResolution().AsSeconds(T);if(S>=Min&&S<=Max){Times.Add(S);Times.Add(FMath::Max(Min,S-1.e-8));}}
  Times.Sort();for(double T:Times){double V;if(Evaluate(T,V))Points.Emplace(T,V);}
 }
 virtual const void* GetCurve() const override{return Native->GetCurve();}
 virtual void Modify() override{Native->Modify();}
 virtual void GetKeys(double A,double B,double C,double D,TArray<FKeyHandle>& Out) const override{Native->GetKeys(A,B,C,D,Out);}
 virtual void AddKeys(TArrayView<const FKeyPosition> P,TArrayView<const FKeyAttributes> A,TArrayView<TOptional<FKeyHandle>>* Out) override{Native->AddKeys(P,A,Out);}
 virtual void RemoveKeys(TArrayView<const FKeyHandle> K,double T) override{Native->RemoveKeys(K,T);}
 virtual void GetKeyPositions(TArrayView<const FKeyHandle> K,TArrayView<FKeyPosition> P) const override{Native->GetKeyPositions(K,P);}
 virtual void SetKeyPositions(TArrayView<const FKeyHandle> K,TArrayView<const FKeyPosition> P,EPropertyChangeType::Type T) override{Native->SetKeyPositions(K,P,T);}
 virtual void GetKeyDrawInfo(ECurvePointType T,const FKeyHandle K,FKeyDrawInfo& Out) const override{Native->GetKeyDrawInfo(T,K,Out);}
 virtual void GetTimeRange(double& A,double& B) const override{Native->GetTimeRange(A,B);}
 virtual void GetValueRange(double& A,double& B) const override{Native->GetValueRange(A,B);}
 virtual int32 GetNumKeys() const override{return Native->GetNumKeys();}
 virtual void GetNeighboringKeys(const FKeyHandle K,TOptional<FKeyHandle>& A,TOptional<FKeyHandle>& B) const override{Native->GetNeighboringKeys(K,A,B);}
 virtual void GetKeyAttributes(TArrayView<const FKeyHandle> K,TArrayView<FKeyAttributes> A) const override{Native->GetKeyAttributes(K,A);}
 virtual void GetKeyAttributesExcludingAutoComputed(TArrayView<const FKeyHandle> K,TArrayView<FKeyAttributes> A) const override{Native->GetKeyAttributesExcludingAutoComputed(K,A);}
 virtual void SetKeyAttributes(TArrayView<const FKeyHandle> K,TArrayView<const FKeyAttributes> A,EPropertyChangeType::Type T) override{Native->SetKeyAttributes(K,A,T);}
 virtual void GetCurveAttributes(FCurveAttributes& A) const override{Native->GetCurveAttributes(A);}
 virtual void SetCurveAttributes(const FCurveAttributes& A) override{Native->SetCurveAttributes(A);}
 virtual void CreateKeyProxies(TWeakPtr<FCurveEditor> E,FCurveModelID ID,TArrayView<const FKeyHandle> K,TArrayView<UObject*> Out) override{Native->CreateKeyProxies(E,ID,K,Out);}
 virtual bool IsReadOnly() const override{return Native->IsReadOnly();}
 virtual bool HasDefaultValue() const override{return Native->HasDefaultValue();}
 virtual double GetDefaultValue() const override{return Native->GetDefaultValue();}
 virtual UObject* GetOwningObject() const override{return Native->GetOwningObject();}
 virtual bool HasChangedAndResetTest() override{return Native->HasChangedAndResetTest();}
};
class FScreenPassChannelInterface : public TSequencerChannelInterface<FMovieSceneFloatChannel> {
 virtual TSharedRef<SWidget> CreateKeyEditor_Raw(const FMovieSceneChannelHandle& InHandle,const UE::Sequencer::FCreateKeyEditorParams& Params) const override{
  const auto Handle=InHandle.Cast<FScreenPassFloatChannel>();TWeakPtr<ISequencer> Sequencer=Params.Sequencer;TWeakObjectPtr<UMovieSceneSection> Section=Params.OwningSection;
  return SNew(SNumericEntryBox<float>).AllowSpin(false)
   .Value_Lambda([Handle,Sequencer]()->TOptional<float>{auto S=Sequencer.Pin();auto* C=Handle.Get();float V=0;if(S&&C&&C->Evaluate(S->GetLocalTime().Time,V))return V;return {};})
   .OnValueCommitted_Lambda([Handle,Sequencer,Section](float V,ETextCommit::Type){auto S=Sequencer.Pin();auto* C=Handle.Get();if(!S||!C||!Section.IsValid())return;
    const FScopedTransaction Transaction(FText::FromString("Edit overlay curve value"));Section->Modify();const auto T=S->GetLocalTime().Time.RoundToFrame();
    auto Data=C->GetData();int32 Index=Data.FindKey(T);FMovieSceneFloatValue Key(V);if(Index!=INDEX_NONE){Key=Data.GetValues()[Index];Key.Value=V;}else{Key.InterpMode=RCIM_Cubic;Key.TangentMode=RCTM_Auto;}
    Data.UpdateOrAddKey(T,Key);C->AutoSetTangents();Section->MarkAsChanged();S->NotifyMovieSceneDataChanged(EMovieSceneDataChangeType::TrackValueChanged);
   });
 }

 virtual TUniquePtr<FCurveModel> CreateCurveEditorModel_Raw(const FMovieSceneChannelHandle& Handle,const UE::Sequencer::FCreateCurveEditorModelParams& Params) const override{
  auto Native=::CreateCurveEditorModel(Handle.Cast<FMovieSceneFloatChannel>(),Params);
  return Native?MakeUnique<FScreenPassCurveModel>(MoveTemp(Native),Handle.Cast<FScreenPassFloatChannel>()):nullptr;
 }
 virtual FKeyHandle AddOrUpdateKey_Raw(FMovieSceneChannel* Raw,UMovieSceneSection* Section,const void*,FFrameNumber Time,ISequencer&,const FGuid&,FTrackInstancePropertyBindings*) const override{
  auto* Channel=static_cast<FScreenPassFloatChannel*>(Raw);float Value=0;Channel->Evaluate(Time,Value);Section->Modify();
  FMovieSceneFloatValue Key(Value);Key.InterpMode=RCIM_Cubic;Key.TangentMode=RCTM_Auto;
  auto Result=Channel->GetData().UpdateOrAddKey(Time,Key);Channel->AutoSetTangents();return Result;
 }
};
void RegisterOverlayOriginalCurveEditor(ISequencerModule& Module){Module.RegisterChannelInterface<FScreenPassFloatChannel>(MakeUnique<FScreenPassChannelInterface>());}
