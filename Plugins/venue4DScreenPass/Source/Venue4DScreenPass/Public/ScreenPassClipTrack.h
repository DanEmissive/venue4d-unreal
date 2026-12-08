#pragma once
#include "CoreMinimal.h"
#include "MovieSceneNameableTrack.h"
#include "MovieSceneSection.h"
#include "Compilation/IMovieSceneTrackTemplateProducer.h"
#include "Evaluation/MovieSceneEvalTemplate.h"
#include "ScreenPassClipTrack.generated.h"
class UScreenPassAsset;

UCLASS()
class VENUE4DSCREENPASS_API UScreenPassClipSection : public UMovieSceneSection {
 GENERATED_BODY()
public:
 UScreenPassClipSection(const FObjectInitializer& Init);
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Overlay") TObjectPtr<UScreenPassAsset> Overlay;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Timing",meta=(ClampMin="0")) double SourceOffset=0;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Timing",meta=(ClampMin="0.001")) double PlayRate=1;
 double SourceTime(FFrameTime Time,FFrameRate Rate) const;
 virtual void TrimSection(FQualifiedFrameTime Time,bool Left,bool DeleteKeys) override;
 virtual UMovieSceneSection* SplitSection(FQualifiedFrameTime Time,bool DeleteKeys) override;
};

UCLASS()
class VENUE4DSCREENPASS_API UScreenPassClipTrack : public UMovieSceneNameableTrack,public IMovieSceneTrackTemplateProducer {
 GENERATED_BODY()
public:
 virtual bool SupportsType(TSubclassOf<UMovieSceneSection> Class) const override{return Class==UScreenPassClipSection::StaticClass();}
 virtual UMovieSceneSection* CreateNewSection() override;
 virtual const TArray<UMovieSceneSection*>& GetAllSections() const override{return Sections;}
 virtual bool IsEmpty() const override{return Sections.IsEmpty();}
 virtual void AddSection(UMovieSceneSection& Section) override{Sections.Add(&Section);}
 virtual void RemoveSection(UMovieSceneSection& Section) override{Sections.Remove(&Section);}
 virtual void RemoveSectionAt(int32 Index) override{Sections.RemoveAt(Index);}
 virtual bool HasSection(const UMovieSceneSection& Section) const override{return Sections.Contains(&Section);}
 virtual void RemoveAllAnimationData() override{Sections.Reset();}
 virtual FMovieSceneEvalTemplatePtr CreateTemplateForSection(const UMovieSceneSection& Section) const override;
 UScreenPassClipSection* AddClip(UScreenPassAsset* Asset,FFrameNumber Start,FFrameRate Rate);
private:
 UPROPERTY() TArray<UMovieSceneSection*> Sections;
};

USTRUCT()
struct VENUE4DSCREENPASS_API FScreenPassClipTemplate : public FMovieSceneEvalTemplate {
 GENERATED_BODY()
 FScreenPassClipTemplate()=default;
 explicit FScreenPassClipTemplate(const UScreenPassClipSection& Section);
 UPROPERTY() TObjectPtr<UScreenPassAsset> Overlay;
 UPROPERTY() FFrameNumber Start;
 UPROPERTY() double SourceOffset=0;
 UPROPERTY() double PlayRate=1;
 virtual UScriptStruct& GetScriptStructImpl() const override{return *StaticStruct();}
 virtual void Evaluate(const FMovieSceneEvaluationOperand&,const FMovieSceneContext&,const FPersistentEvaluationData&,FMovieSceneExecutionTokens&) const override;
};
