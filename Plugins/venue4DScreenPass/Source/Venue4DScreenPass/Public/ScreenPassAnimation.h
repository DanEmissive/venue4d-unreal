#pragma once
#include "CoreMinimal.h"
#include "MovieSceneSequence.h"
#include "MovieSceneNameableTrack.h"
#include "MovieSceneSection.h"
#include "Channels/MovieSceneFloatChannel.h"
#include "ScreenPassAnimation.generated.h"

// A distinct channel type keeps AE handle semantics local to overlay curves.
USTRUCT()
struct VENUE4DSCREENPASS_API FScreenPassFloatChannel : public FMovieSceneFloatChannel {
 GENERATED_BODY()
 bool Evaluate(FFrameTime Time,float& Value) const{return EvaluateExact(*this,Time,Value);}
 static bool EvaluateExact(const FMovieSceneFloatChannel& Channel,FFrameTime Time,float& Value);
};
template<> struct TStructOpsTypeTraits<FScreenPassFloatChannel> : TStructOpsTypeTraitsBase2<FScreenPassFloatChannel> {
 enum {WithSerializer=true};
 static constexpr EPropertyObjectReferenceType WithSerializerObjectReferences=EPropertyObjectReferenceType::None;
};
template<> struct TMovieSceneChannelTraits<FScreenPassFloatChannel> : TMovieSceneChannelTraits<FMovieSceneFloatChannel> {};

struct FScreenPassDocument;
struct FScreenPassLayerPose {
 bool HasSource=false;
 FVector2D Position=FVector2D::ZeroVector,Anchor=FVector2D::ZeroVector,Scale=FVector2D(100,100);
 float Rotation=0,SourceOpacity=100,SelectorStart=100;
 FVector2D Offset=FVector2D::ZeroVector;
 float Opacity=1;
};

UCLASS()
class VENUE4DSCREENPASS_API UScreenPassAnimationSection : public UMovieSceneSection {
 GENERATED_BODY()
public:
 UScreenPassAnimationSection(const FObjectInitializer& Init);
 UPROPERTY() FMovieSceneFloatChannel PositionX;
 UPROPERTY() FMovieSceneFloatChannel PositionY;
 UPROPERTY() FMovieSceneFloatChannel Opacity;
 UPROPERTY() FMovieSceneFloatChannel AnchorX;
 UPROPERTY() FMovieSceneFloatChannel AnchorY;
 UPROPERTY() FMovieSceneFloatChannel ScaleX;
 UPROPERTY() FMovieSceneFloatChannel ScaleY;
 UPROPERTY() FMovieSceneFloatChannel Rotation;
 UPROPERTY() FMovieSceneFloatChannel SelectorStart;
 UPROPERTY() bool Imported=false;
 UPROPERTY() TArray<FScreenPassFloatChannel> OriginalChannels;
 void RebuildChannelProxy();
 virtual void PostLoad() override;
#if WITH_EDITOR
 virtual void PostEditUndo() override;
#endif
 UPROPERTY() TArray<FMovieSceneFloatChannel> ImportBaseline;
 TArray<FMovieSceneFloatChannel*> Channels();
};

UCLASS()
class VENUE4DSCREENPASS_API UScreenPassAnimationTrack : public UMovieSceneNameableTrack {
 GENERATED_BODY()
public:
 UPROPERTY() FString LayerId;
 virtual bool SupportsType(TSubclassOf<UMovieSceneSection> Class) const override;
 virtual UMovieSceneSection* CreateNewSection() override;
 virtual const TArray<UMovieSceneSection*>& GetAllSections() const override{return Sections;}
 virtual bool IsEmpty() const override{return Sections.IsEmpty();}
 virtual void AddSection(UMovieSceneSection& Section) override{Sections.Add(&Section);}
 virtual void RemoveSection(UMovieSceneSection& Section) override{Sections.Remove(&Section);}
 virtual void RemoveSectionAt(int32 Index) override{Sections.RemoveAt(Index);}
 virtual bool HasSection(const UMovieSceneSection& Section) const override{return Sections.Contains(&Section);}
 virtual void RemoveAllAnimationData() override{Sections.Reset();}
private:
 UPROPERTY() TArray<UMovieSceneSection*> Sections;
};

// Native MovieScene channels are the saved source of truth. Evaluation is stateless:
// two actors can render this same asset at different times without modifying shared objects.
UCLASS()
class VENUE4DSCREENPASS_API UScreenPassAnimation : public UMovieSceneSequence {
 GENERATED_BODY()
public:
 UScreenPassAnimation(const FObjectInitializer& Init);
 void Initialize(double Duration,double FrameRate);
 void ImportSource(const FScreenPassDocument& Document);
 static bool ValidateSource(const FScreenPassDocument& Document,FString& Error);
 FScreenPassLayerPose Evaluate(const FString& LayerId,double Seconds) const;
 UScreenPassAnimationSection* FindOrAddLayer(const FString& LayerId,const FString& DisplayName,bool Imported=false);
 virtual UMovieScene* GetMovieScene() const override{return MovieScene;}
 virtual void BindPossessableObject(const FGuid&,UObject&,UObject*) override{}
 virtual bool CanPossessObject(UObject&,UObject*) const override{return false;}
 virtual UObject* GetParentObject(UObject*) const override{return nullptr;}
 virtual void UnbindPossessableObjects(const FGuid&) override{}
 virtual void UnbindObjects(const FGuid&,const TArray<UObject*>&,UObject*) override{}
 virtual void UnbindInvalidObjects(const FGuid&,UObject*) override{}
#if WITH_EDITOR
 virtual ETrackSupport IsTrackSupportedImpl(TSubclassOf<UMovieSceneTrack> Class) const override{return Class==UScreenPassAnimationTrack::StaticClass()?ETrackSupport::Supported:ETrackSupport::NotSupported;}
#endif
private:
 UPROPERTY(Instanced) TObjectPtr<UMovieScene> MovieScene;
};


