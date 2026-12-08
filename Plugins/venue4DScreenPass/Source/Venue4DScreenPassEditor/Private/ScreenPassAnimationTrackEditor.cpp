#include "ScreenPassAnimationTrackEditor.h"
#include "ScreenPassAnimation.h"
#include "ISequencerSection.h"
TSharedRef<ISequencerTrackEditor> FScreenPassAnimationTrackEditor::Create(TSharedRef<ISequencer> Sequencer){return MakeShared<FScreenPassAnimationTrackEditor>(Sequencer);}
bool FScreenPassAnimationTrackEditor::SupportsType(TSubclassOf<UMovieSceneTrack> Class) const{return Class==UScreenPassAnimationTrack::StaticClass();}
bool FScreenPassAnimationTrackEditor::SupportsSequence(UMovieSceneSequence* Sequence) const{return Sequence->IsA<UScreenPassAnimation>();}
TSharedRef<ISequencerSection> FScreenPassAnimationTrackEditor::MakeSectionInterface(UMovieSceneSection& Section,UMovieSceneTrack&,FGuid){return MakeShared<FSequencerSection>(Section);}

