#include "ScreenPassImportDialog.h"
#include "ScreenPassImportLibrary.h"
#include "ScreenPassSettings.h"
#include "Framework/Application/SlateApplication.h"
#include "Widgets/SWindow.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Views/SListView.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SSearchBox.h"
#include "Widgets/Text/STextBlock.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "DesktopPlatformModule.h"
#include "IDesktopPlatform.h"
#include "Misc/ScopedSlowTask.h"
namespace {
struct FImportRow {FString File;FScreenPassImportResult Check;bool Selected=false;};
class SScreenPassImportDialog : public SCompoundWidget {
public:
 SLATE_BEGIN_ARGS(SScreenPassImportDialog){}SLATE_END_ARGS()
 void Construct(const FArguments&){
  Folder=GetDefault<UScreenPassSettings>()->ExportFolderOnDisk();
  ChildSlot[SNew(SVerticalBox)
   +SVerticalBox::Slot().AutoHeight().Padding(8)[SNew(STextBlock).Text_Lambda([this]{return FText::FromString(TEXT("Packages: ")+Folder);})]
   +SVerticalBox::Slot().AutoHeight().Padding(8)[SNew(STextBlock).Text(FText::FromString(TEXT("Unreal assets: ")+GetDefault<UScreenPassSettings>()->AssetFolder.Path))]
   +SVerticalBox::Slot().AutoHeight().Padding(8)[SNew(SHorizontalBox)
    +SHorizontalBox::Slot().AutoWidth()[SNew(SButton).Text(FText::FromString("Choose export folder")).OnClicked_Lambda([this]{FString Next;if(FDesktopPlatformModule::Get()->OpenDirectoryDialog(nullptr,TEXT("ScreenPass export folder"),Folder,Next)){Folder=Next;Scan();}return FReply::Handled();})]
    +SHorizontalBox::Slot().AutoWidth().Padding(8,0)[SNew(SButton).Text(FText::FromString("Refresh")).OnClicked_Lambda([this]{Scan();return FReply::Handled();})]
    +SHorizontalBox::Slot().FillWidth(1)[SNew(SSearchBox).OnTextChanged_Lambda([this](const FText& T){Search=T.ToString();Filter();})]]
   +SVerticalBox::Slot().FillHeight(1).Padding(8)[SAssignNew(List,SListView<TSharedPtr<FImportRow>>).ListItemsSource(&Visible).OnGenerateRow_Lambda([](TSharedPtr<FImportRow> R,const TSharedRef<STableViewBase>& Owner){
    const auto A=R->Check.Action;const FString State=A==EScreenPassImportAction::Failed?TEXT("Needs attention"):A==EScreenPassImportAction::Created?TEXT("New"):A==EScreenPassImportAction::Updated?TEXT("Update available"):TEXT("Unchanged");
    return SNew(STableRow<TSharedPtr<FImportRow>>,Owner)[SNew(SCheckBox).IsEnabled(A!=EScreenPassImportAction::Failed).IsChecked_Lambda([R]{return R->Selected?ECheckBoxState::Checked:ECheckBoxState::Unchecked;}).OnCheckStateChanged_Lambda([R](ECheckBoxState S){R->Selected=S==ECheckBoxState::Checked;})[SNew(STextBlock).Text(FText::FromString(State+TEXT("  |  ")+FPaths::GetBaseFilename(R->File))).ToolTipText(FText::FromString(R->Check.Message))]];
   })]
   +SVerticalBox::Slot().AutoHeight().Padding(8)[SNew(STextBlock).AutoWrapText(true).Text_Lambda([this]{return FText::FromString(Summary);})]
   +SVerticalBox::Slot().AutoHeight().Padding(8)[SNew(SHorizontalBox)
    +SHorizontalBox::Slot().AutoWidth()[SNew(SButton).Text(FText::FromString("Select new / changed")).OnClicked_Lambda([this]{for(auto R:Visible)R->Selected=R->Check.Action==EScreenPassImportAction::Created||R->Check.Action==EScreenPassImportAction::Updated;return FReply::Handled();})]
    +SHorizontalBox::Slot().AutoWidth().Padding(8,0)[SNew(SButton).Text(FText::FromString("Clear selection")).OnClicked_Lambda([this]{for(auto R:Rows)R->Selected=false;return FReply::Handled();})]
    +SHorizontalBox::Slot().AutoWidth()[SNew(SButton).Text(FText::FromString("Import / Update Selected")).OnClicked_Lambda([this]{Import();return FReply::Handled();})]]];Scan();
 }
private:
 FString Folder,Search,Summary;TArray<TSharedPtr<FImportRow>> Rows,Visible;TSharedPtr<SListView<TSharedPtr<FImportRow>>> List;
 void Filter(){Visible.Reset();for(auto R:Rows)if(R->File.Contains(Search))Visible.Add(R);if(List)List->RequestListRefresh();}
 void Scan(){Rows.Reset();TArray<FString> Files;IFileManager::Get().FindFiles(Files,*(Folder/TEXT("*.v4do"))),Files.Sort();Summary=TEXT("Select packages, then import. Hover over a row for details. Existing local edits are retained.");
  for(const FString& File:Files){auto R=MakeShared<FImportRow>();R->File=Folder/File;R->Check=UScreenPassImportLibrary::InspectPackage(R->File);R->Selected=R->Check.Action==EScreenPassImportAction::Created||R->Check.Action==EScreenPassImportAction::Updated;if(R->Check.Action==EScreenPassImportAction::Failed)Summary+=TEXT("\n")+File+TEXT(": ")+R->Check.Message;Rows.Add(R);}if(Rows.IsEmpty())Summary=TEXT("No .v4do packages found in this folder.");Filter();
 }
 void Import(){TArray<FScreenPassImportResult> Results;int32 Count=0;for(auto R:Rows)if(R->Selected)Count++;if(!Count){Summary=TEXT("Select at least one package.");return;}FScopedSlowTask Task(Count,FText::FromString("Importing ScreenPass templates"));Task.MakeDialog(true);
  for(auto R:Rows)if(R->Selected){if(Task.ShouldCancel())break;Task.EnterProgressFrame(1,FText::FromString(FPaths::GetBaseFilename(R->File)));auto Check=UScreenPassImportLibrary::InspectPackage(R->File);Results.Add(Check.Action==EScreenPassImportAction::Failed?Check:UScreenPassImportLibrary::ImportPackage(R->File,GetDefault<UScreenPassSettings>()->AssetFolder.Path,true));}
  UScreenPassImportLibrary::Notify(Results);Scan();int32 New=0,Changed=0,Same=0,Failed=0;FString Errors;for(const auto& R:Results){if(R.Action==EScreenPassImportAction::Created)New++;else if(R.Action==EScreenPassImportAction::Updated)Changed++;else if(R.Action==EScreenPassImportAction::UpToDate)Same++;else{Failed++;Errors+=TEXT("\n")+R.Message;}}
  Summary=FString::Printf(TEXT("Created: %d | Updated: %d | Unchanged: %d | Failed: %d"),New,Changed,Same,Failed)+Errors;
 }
};
}
void OpenScreenPassImportDialog(){auto W=SNew(SWindow).Title(FText::FromString("ScreenPass — Import / Update Templates")).ClientSize(FVector2D(1000,650));W->SetContent(SNew(SScreenPassImportDialog));FSlateApplication::Get().AddWindow(W);}
