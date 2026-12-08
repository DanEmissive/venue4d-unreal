#pragma once
#include "MovieSceneTrackEditor.h"
class FScreenPassAnimationTrackEditor : public FMovieSceneTrackEditor {
public:
 FScreenPassAnimationTrackEditor(TSharedRef<ISequencer> Sequencer):FMovieSceneTrackEditor(Sequencer){}
 static TSharedRef<ISequencerTrackEditor> Create(TSharedRef<ISequencer> Sequencer);
 virtual bool SupportsType(TSubclassOf<UMovieSceneTrack> Class) const override;
 virtual bool SupportsSequence(UMovieSceneSequence* Sequence) const override;
 virtual TSharedRef<ISequencerSection> MakeSectionInterface(UMovieSceneSection& Section,UMovieSceneTrack&,FGuid) override;
};

