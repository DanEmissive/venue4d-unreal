#include "ScreenPassAnimation.h"
#include "ScreenPassAssetEditor.h"
#include "Slate/WidgetRenderer.h"
#include "Engine/TextureRenderTarget2D.h"
#include "ImageUtils.h"
#include "RenderingThread.h"
#include "MovieScene.h"
#include "UObject/SavePackage.h"
#include "Misc/PackageName.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "ScreenPassTestPaths.h"
#include "ScreenPassAsset.h"
#include "ScreenPassLayerDetails.h"
#include "Editor.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "ScopedTransaction.h"
#include "UObject/UnrealType.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

bool ValidateOverlayCurveTab(UScreenPassAsset* Asset);
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScreenPassNativeEditorTest,"Venue4DScreenPass.NativeEditor",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FScreenPassNativeEditorTest::RunTest(const FString&){
 // Native property customizations require a fully initialized editor, not a commandlet.
 FString Json,Error;
 FFileHelper::LoadFileToString(Json,*(ScreenPassFixtureDir()/TEXT("screenpass.v4do")));
 auto* Asset=NewObject<UScreenPassAsset>(GetTransientPackage(),NAME_None,RF_Transactional);
 if(!Asset->SetDocument(Json,TEXT("Transient validation"),Error))return false;
 auto* Selection=NewObject<UScreenPassLayerDetails>(GetTransientPackage(),NAME_None,RF_Transactional);
 auto Document=Asset->GetDocument();
 FString Id;
 for(const auto& L:Document->Layers)if(L.IsText){Id=L.Id;break;}
 Selection->SetLayer(Asset,Id);
 FProperty* Property=FindFProperty<FProperty>(UScreenPassLayerDetails::StaticClass(),GET_MEMBER_NAME_CHECKED(UScreenPassLayerDetails,TextFit));
 {
  const FScopedTransaction Transaction(FText::FromString("Test overlay fitting edit"));
  Selection->Modify();Selection->PreEditChange(Property);
  Selection->TextFit.Mode=EScreenPassTextFitMode::Stretch;Selection->TextFit.MaxWidth=750;
  FPropertyChangedEvent Change(Property,EPropertyChangeType::ValueSet);Selection->PostEditChangeProperty(Change);
 }
 TestEqual(TEXT("Native Details writes asset"),Asset->LayerTextFit.FindRef(Id).MaxWidth,750.);
 GEditor->UndoTransaction();
 TestFalse(TEXT("Undo removes fitting override"),Asset->LayerTextFit.Contains(Id));
 GEditor->RedoTransaction();
 TestEqual(TEXT("Redo restores fitting override"),Asset->LayerTextFit.FindRef(Id).MaxWidth,750.);
 // The asset editor opens on the fixture asset itself (no project content needed).
 UScreenPassAsset* Example=Asset;
 auto* Editors=GEditor->GetEditorSubsystem<UAssetEditorSubsystem>();
 TestTrue(TEXT("Open native overlay editor"),Editors->OpenEditorForAssets({Example}));
 TestEqual(TEXT("Close native overlay editor"),Editors->CloseAllEditorsForAsset(Example),1);
 TestTrue(TEXT("Reopen native overlay editor"),Editors->OpenEditorForAssets({Example}));
 TestEqual(TEXT("Close reopened native overlay editor"),Editors->CloseAllEditorsForAsset(Example),1);
 TestTrue(TEXT("Curve toolbar opens a populated native tab and closes it"),ValidateOverlayCurveTab(Example));
 return !HasAnyErrors();
}



IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScreenPassAnimationTest,"Venue4DScreenPass.Animation",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FScreenPassAnimationTest::RunTest(const FString&){
 FString Json,Error;
 FFileHelper::LoadFileToString(Json,*(ScreenPassFixtureDir()/TEXT("screenpass.v4do")));
 auto* Asset=NewObject<UScreenPassAsset>(GetTransientPackage(),NAME_None,RF_Transactional);
 if(!Asset->SetDocument(Json,TEXT("Transient animation validation"),Error))return false;
 Asset->Animation=NewObject<UScreenPassAnimation>(Asset,NAME_None,RF_Transactional);
 Asset->Animation->Initialize(8.008,60000./1001.);
 auto* Section=Asset->Animation->FindOrAddLayer(TEXT("validation"),TEXT("Animation validation"));
 auto Rate=Asset->Animation->GetMovieScene()->GetTickResolution();
 auto Key=[&](FMovieSceneFloatChannel& Channel,double Seconds,float Value){
  FMovieSceneFloatValue V(Value);V.InterpMode=RCIM_Linear;
  Channel.GetData().UpdateOrAddKey(Rate.AsFrameNumber(Seconds),V);
 };
 Key(Section->PositionX,0,0);Key(Section->PositionX,2,200);
 Key(Section->PositionY,0,0);Key(Section->PositionY,2,-100);
 Key(Section->Opacity,0,100);Key(Section->Opacity,2,0);
 auto AtOne=Asset->Animation->Evaluate(TEXT("validation"),1);
 TestTrue(TEXT("Linear native position"),AtOne.Offset.Equals(FVector2D(100,-50),.001));
 TestTrue(TEXT("Linear native opacity"),FMath::IsNearlyEqual(AtOne.Opacity,.5f));
 Asset->Animation->Evaluate(TEXT("validation"),1.75);
 TestTrue(TEXT("Evaluation order does not mutate shared animation"),Asset->Animation->Evaluate(TEXT("validation"),1).Offset.Equals(AtOne.Offset,.001));
 TestTrue(TEXT("Unknown layer is unchanged"),Asset->Animation->Evaluate(TEXT("missing"),1).Offset.IsZero());
 TestEqual(TEXT("Outside section restores opacity"),Asset->Animation->Evaluate(TEXT("validation"),9).Opacity,1.f);
 Section->SetIsActive(false);
 TestEqual(TEXT("Inactive section ignored"),Asset->Animation->Evaluate(TEXT("validation"),1).Opacity,1.f);
 Section->SetIsActive(true);
 auto* Track=CastChecked<UScreenPassAnimationTrack>(Section->GetOuter());
 Track->SetEvalDisabled(true);
 TestEqual(TEXT("Muted track ignored"),Asset->Animation->Evaluate(TEXT("validation"),1).Opacity,1.f);
 Track->SetEvalDisabled(false);
 {
  const FScopedTransaction Transaction(FText::FromString("Test overlay animation key"));
  Section->Modify();Key(Section->PositionX,1,300);
 }
 TestEqual(TEXT("Key editing"),Asset->Animation->Evaluate(TEXT("validation"),1).Offset.X,300.);
 GEditor->UndoTransaction();
 TestEqual(TEXT("Undo key"),Asset->Animation->Evaluate(TEXT("validation"),1).Offset.X,100.);
 GEditor->RedoTransaction();
 TestEqual(TEXT("Redo key"),Asset->Animation->Evaluate(TEXT("validation"),1).Offset.X,300.);
 // Restore the expected disk-roundtrip fixture.
 Section->PositionX.GetData().Reset();Key(Section->PositionX,0,0);Key(Section->PositionX,2,200);
 TestTrue(TEXT("Valid reimport"),Asset->SetDocument(Json,TEXT("Reimported"),Error));
 TestEqual(TEXT("Reimport preserves keys"),Asset->Animation->Evaluate(TEXT("validation"),1).Offset.X,100.);
 TestFalse(TEXT("Invalid reimport rejected"),Asset->SetDocument(TEXT("{}"),TEXT("Invalid"),Error));
 TestEqual(TEXT("Failed reimport preserves keys"),Asset->Animation->Evaluate(TEXT("validation"),1).Offset.X,100.);
 const FString Directory=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Validation/Animation/"));
 IFileManager::Get().MakeDirectory(*Directory,true);
 FPackageName::RegisterMountPoint(TEXT("/ScreenPassValidation/"),Directory);
 auto* Package=LoadPackage(nullptr,TEXT("/ScreenPassValidation/DA_Animation"),LOAD_None);if(!Package)Package=CreatePackage(TEXT("/ScreenPassValidation/DA_Animation"));Package->FullyLoad();
 auto* Saved=DuplicateObject<UScreenPassAsset>(Asset,Package,TEXT("DA_Animation"));Saved->SetFlags(RF_Public|RF_Standalone);
 FSavePackageArgs Args;Args.TopLevelFlags=RF_Public|RF_Standalone;
 TestTrue(TEXT("Save nested animation package"),UPackage::SavePackage(Package,Saved,*(Directory/TEXT("DA_Animation.uasset")),Args));
 return !HasAnyErrors();
}



IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScreenPassImportedAnimationTest,"Venue4DScreenPass.ImportedAnimation",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FScreenPassImportedAnimationTest::RunTest(const FString&){
 FString Json,Error;FFileHelper::LoadFileToString(Json,*(ScreenPassFixtureDir()/TEXT("screenpass.v4do")));
 auto* Asset=NewObject<UScreenPassAsset>(GetTransientPackage(),NAME_None,RF_Transactional);
 if(!TestTrue(TEXT("Import source"),Asset->SetDocument(Json,TEXT("Test"),Error)))return false;
 auto D=Asset->GetDocument();
 TestEqual(TEXT("Each imported layer has a visible track"),Asset->Animation->GetMovieScene()->GetTracks().Num(),D->Layers.Num());
 for(const auto& L:D->Layers){
  auto* Section=Asset->Animation->FindOrAddLayer(L.Id,L.Name,true);
  TestEqual(TEXT("Imported position keys"),Section->PositionX.GetNumKeys(),L.Position.Num());
  for(double T:{0.,.5,1.25,3.5,7.0}){
   auto Pose=Asset->Animation->Evaluate(L.Id,T);
   TestTrue(TEXT("Imported source evaluated"),Pose.HasSource);
   TestTrue(TEXT("Position matches source"),Pose.Position.Equals(FScreenPassDocument::Sample(L.Position,T*D->FrameRate),.05));
   TestTrue(TEXT("Scale matches source"),Pose.Scale.Equals(FScreenPassDocument::Sample(L.Scale,T*D->FrameRate),.05));
   TestTrue(TEXT("Opacity matches source"),FMath::Abs(Pose.SourceOpacity-FScreenPassDocument::Sample(L.Opacity,T*D->FrameRate))<.05);
  }
 }
 const auto& L=D->Layers[0];auto* Section=Asset->Animation->FindOrAddLayer(L.Id,L.Name,true);
 const auto Time=Asset->Animation->GetMovieScene()->GetTickResolution().AsFrameNumber(1);
 const auto Before=Asset->Animation->Evaluate(L.Id,1).Position;
 {
  const FScopedTransaction Transaction(FText::FromString("Edit imported key"));Section->Modify();
  FMovieSceneFloatValue Value(12345);Value.InterpMode=RCIM_Linear;Section->PositionX.GetData().UpdateOrAddKey(Time,Value);
 }
 TestEqual(TEXT("Imported key changes evaluated position"),Asset->Animation->Evaluate(L.Id,1).Position.X,12345.);
 GEditor->UndoTransaction();TestTrue(TEXT("Imported key undo"),Asset->Animation->Evaluate(L.Id,1).Position.Equals(Before,.001));
 GEditor->RedoTransaction();TestEqual(TEXT("Imported key redo"),Asset->Animation->Evaluate(L.Id,1).Position.X,12345.);
 FScreenPassDocument Updated=*D;Updated.Layers[0].Position={FVector2D(20,30)};
 Asset->Animation->ImportSource(Updated);
 TestEqual(TEXT("Reimport retains edited X"),Asset->Animation->Evaluate(L.Id,1).Position.X,12345.);
 TestEqual(TEXT("Reimport updates untouched Y"),Asset->Animation->Evaluate(L.Id,1).Position.Y,30.);
 Asset->Animation->ImportSource(Updated);
 TestEqual(TEXT("Repeated reimport keeps local edit"),Asset->Animation->Evaluate(L.Id,1).Position.X,12345.);
 return !HasAnyErrors();
}

bool ExerciseOverlayKeyUndo(UScreenPassAsset* Asset,bool Legacy);
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScreenPassKeyUndoTest,"Venue4DScreenPass.KeyButtonUndo",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FScreenPassKeyUndoTest::RunTest(const FString&){
 FString Json,Error;FFileHelper::LoadFileToString(Json,*(ScreenPassFixtureDir()/TEXT("screenpass.v4do")));
 auto* Asset=NewObject<UScreenPassAsset>(GetTransientPackage(),NAME_None,RF_Transactional);
 if(!Asset->SetDocument(Json,TEXT("Undo regression"),Error))return false;
 TestTrue(TEXT("Legacy first key undo redo in live Sequencer"),ExerciseOverlayKeyUndo(Asset,true));
 auto* Existing=NewObject<UScreenPassAsset>(GetTransientPackage(),NAME_None,RF_Transactional);
 if(!Existing->SetDocument(Json,TEXT("Existing timeline"),Error))return false;
 TestTrue(TEXT("Imported timeline key undo redo in live Sequencer"),ExerciseOverlayKeyUndo(Existing,false));
 return !HasAnyErrors();
}

bool ValidateOverlayOriginalCurveEditor(UScreenPassAsset* Asset);
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FScreenPassOriginalCurvesTest,"Venue4DScreenPass.OriginalCurves",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FScreenPassOriginalCurvesTest::RunTest(const FString&){
 FString Json,Error;
 const FString File=ScreenPassFixtureDir()/TEXT("OriginalKeys/screenpass.v4do");
 if(!TestTrue(TEXT("AE original-key fixture exported"),FFileHelper::LoadFileToString(Json,*File)))return false;
 auto* Asset=NewObject<UScreenPassAsset>(GetTransientPackage(),NAME_None,RF_Transactional);
 if(!TestTrue(TEXT("Original-key import"),Asset->SetDocument(Json,File,Error))){AddError(Error);return false;}
 auto D=Asset->GetDocument();int32 KeyCount=0,ReferenceCount=0;
 for(const auto& L:D->Layers){
  auto* Section=Asset->Animation->FindOrAddLayer(L.Id,L.Name,true);auto Channels=Section->Channels();
  if(!TestEqual(TEXT("Original curves present"),L.Curves.Num(),9))return false;
  for(int32 C=0;C<9;++C){
   TestEqual(TEXT("AE key count preserved"),Channels[C]->GetNumKeys(),L.Curves[C].Keys.Num());KeyCount+=Channels[C]->GetNumKeys();
   for(auto Ref:L.Curves[C].Checks){float Actual=0;FScreenPassFloatChannel::EvaluateExact(*Channels[C],Asset->Animation->GetMovieScene()->GetTickResolution().AsFrameTime(Ref.X),Actual);if(!TestTrue(TEXT("Quarter-frame AE parity"),FMath::Abs(Actual-Ref.Y)<=.02))return false;++ReferenceCount;}
  }
 }
 // The mixed-curve case file is exported by running Tools/Tests/OriginalCurves.jsx in After Effects.
 FString Cases;UScreenPassAsset* CaseAsset=nullptr;
 if(FFileHelper::LoadFileToString(Cases,*(ScreenPassFixtureDir()/TEXT("Generated/OriginalKeys/curve-cases.v4do")))){
  CaseAsset=NewObject<UScreenPassAsset>();if(!TestTrue(TEXT("Hold, linear, separated dimensions, nonzero asymmetric easing"),CaseAsset->SetDocument(Cases,TEXT("Curve cases"),Error))){AddError(Error);return false;}
 }else AddWarning(TEXT("Mixed-curve AE cases not checked: run Tools/Tests/OriginalCurves.jsx in After Effects to export Fixtures/Generated/OriginalKeys/curve-cases.v4do."));
 auto* EditProbe=DuplicateObject<UScreenPassAsset>(Asset,GetTransientPackage());
 auto* EditSection=EditProbe->Animation->FindOrAddLayer(D->Layers[0].Id,D->Layers[0].Name,true);
 const float Before=EditSection->OriginalChannels[5].GetData().GetValues()[0].Value;
 {const FScopedTransaction Transaction(FText::FromString("Edit authored AE key"));EditSection->Modify();EditSection->OriginalChannels[5].GetData().GetValues()[0].Value=Before+3;}
 float Changed=0;EditSection->OriginalChannels[5].Evaluate(0,Changed);TestEqual(TEXT("Original key edit"),Changed,Before+3);
 GEditor->UndoTransaction();EditSection->OriginalChannels[5].Evaluate(0,Changed);TestEqual(TEXT("Original key undo"),Changed,Before);
 GEditor->RedoTransaction();EditSection->OriginalChannels[5].Evaluate(0,Changed);TestEqual(TEXT("Original key redo"),Changed,Before+3);
 TestTrue(TEXT("Original-key reimport"),EditProbe->SetDocument(Json,File,Error));EditSection->OriginalChannels[5].Evaluate(0,Changed);TestEqual(TEXT("Reimport preserves original-key edit"),Changed,Before+3);
 TestTrue(TEXT("Native curve-editor models match AE"),ValidateOverlayOriginalCurveEditor(Asset));
 if(CaseAsset)TestTrue(TEXT("Separate-dimension curve-editor models"),ValidateOverlayOriginalCurveEditor(CaseAsset));
 const FString Directory=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Validation/OriginalKeys/"));
 FPackageName::RegisterMountPoint(TEXT("/ScreenPassCurveValidation/"),Directory);
 auto* Package=LoadPackage(nullptr,TEXT("/ScreenPassCurveValidation/DA_Original"),LOAD_None);if(!Package)Package=CreatePackage(TEXT("/ScreenPassCurveValidation/DA_Original"));Package->FullyLoad();
 auto* Saved=DuplicateObject<UScreenPassAsset>(Asset,Package,TEXT("DA_Original"));Saved->SetFlags(RF_Public|RF_Standalone);
 FSavePackageArgs Args;Args.TopLevelFlags=RF_Public|RF_Standalone;TestTrue(TEXT("Save original curve channels"),UPackage::SavePackage(Package,Saved,*(Directory/TEXT("DA_Original.uasset")),Args));
 auto Invalid=*D;Invalid.Layers[0].Curves[0].Checks[0].Y+=10;
 TestFalse(TEXT("Mismatched source is rejected"),UScreenPassAnimation::ValidateSource(Invalid,Error));
 FWidgetRenderer Renderer(true,false);auto Widget=MakeScreenPassEditorPanel(Asset);const FVector2D Size(1600,1100);
 Renderer.DrawWidget(Widget,Size);FlushRenderingCommands();auto* Target=Renderer.DrawWidget(Widget,Size);FlushRenderingCommands();
 if(Target){TArray<FColor> Pixels;FReadSurfaceDataFlags Flags(RCM_UNorm);Flags.SetLinearToGamma(false);if(Target->GameThread_GetRenderTargetResource()->ReadPixels(Pixels,Flags)){TArray64<uint8> PNG;FImageUtils::PNGCompressImageArray(1600,1100,Pixels,PNG);TestTrue(TEXT("Original-key editor capture"),FFileHelper::SaveArrayToFile(PNG,*(Directory/TEXT("UE-OriginalKeys.png"))));}}
 UE_LOG(LogTemp,Display,TEXT("ORIGINAL CURVES PASS: %d authored keys; %d AE reference values checked."),KeyCount,ReferenceCount);
 return !HasAnyErrors();
}
