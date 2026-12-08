#pragma once
#include "MovieSceneTrackEditor.h"
class FScreenPassClipTrackEditor : public FMovieSceneTrackEditor {
public:
 FScreenPassClipTrackEditor(TSharedRef<ISequencer> S):FMovieSceneTrackEditor(S){}
 static TSharedRef<ISequencerTrackEditor> Create(TSharedRef<ISequencer> S){return MakeShared<FScreenPassClipTrackEditor>(S);}
 virtual bool SupportsType(TSubclassOf<UMovieSceneTrack> Class) const override;
 virtual bool SupportsSequence(UMovieSceneSequence* Sequence) const override;
 virtual void BuildObjectBindingTrackMenu(FMenuBuilder&,const TArray<FGuid>&,const UClass*) override;
 virtual TSharedRef<ISequencerSection> MakeSectionInterface(UMovieSceneSection&,UMovieSceneTrack&,FGuid) override;
 void AddClips(TArray<FGuid> Bindings);
};
