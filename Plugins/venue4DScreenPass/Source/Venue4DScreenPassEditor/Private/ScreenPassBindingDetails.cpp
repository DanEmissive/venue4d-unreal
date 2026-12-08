#include "ScreenPassBindingValidation.h"
#include "IDetailCustomization.h"
#include "DetailLayoutBuilder.h"
#include "DetailCategoryBuilder.h"
#include "DetailWidgetRow.h"
#include "PropertyHandle.h"
#include "PropertyEditorModule.h"
#include "Modules/ModuleManager.h"
#include "ScopedTransaction.h"
#include "ScreenPassActor.h"
#include "ScreenPassAsset.h"
#include "ScreenPassDataProvider.h"
#include "ScreenPassRuntimeSettings.h"
#include "Materials/MaterialParameterCollection.h"
#include "Widgets/Input/SComboBox.h"
#include "Widgets/Text/STextBlock.h"

namespace {
class FScreenPassAssetBindingDetails : public IDetailCustomization {
public:
 static TSharedRef<IDetailCustomization> Make(){return MakeShared<FScreenPassAssetBindingDetails>();}
 virtual void CustomizeDetails(IDetailLayoutBuilder& Builder) override {
  TArray<TWeakObjectPtr<UObject>> Objects;Builder.GetObjectsBeingCustomized(Objects);if(Objects.Num()!=1)return;
  auto* Asset=Cast<UScreenPassAsset>(Objects[0].Get());if(!Asset)return;
  TArray<FString> Warnings;auto Rows=DescribeScreenPassBindings(Asset,Warnings);auto& C=Builder.EditCategory(TEXT("Effective bindings"));
  for(const auto& Row:Rows)C.AddCustomRow(FText::FromString(Row)).WholeRowContent()[SNew(STextBlock).AutoWrapText(true).Text(FText::FromString(Row))];
  for(const auto& Row:Warnings)C.AddCustomRow(FText::FromString(Row)).WholeRowContent()[SNew(STextBlock).AutoWrapText(true).ColorAndOpacity(FLinearColor(1,.6f,0)).Text(FText::FromString(TEXT("Warning: ")+Row))];
 }
};
class FScreenPassBindingDetails : public IDetailCustomization {
 TArray<TSharedPtr<TArray<TSharedPtr<FString>>>> Choices;
public:
 static TSharedRef<IDetailCustomization> Make(){return MakeShared<FScreenPassBindingDetails>();}
 virtual void CustomizeDetails(IDetailLayoutBuilder& Builder) override {
  TArray<TWeakObjectPtr<UObject>> Objects;Builder.GetObjectsBeingCustomized(Objects);
  if(Objects.Num()!=1)return;
  auto* Actor=Cast<AScreenPassActor>(Objects[0].Get());if(!Actor)return;
  Builder.HideCategory(TEXT("Branding"));
  Builder.GetProperty(GET_MEMBER_NAME_CHECKED(AScreenPassActor,Overlay))->SetOnPropertyValueChanged(FSimpleDelegate::CreateLambda([&Builder]{Builder.ForceRefreshDetails();}));
  auto D=Actor->Overlay?Actor->Overlay->GetDocument():nullptr;
  auto& Category=Builder.EditCategory(TEXT("Graphic Bindings"),FText::FromString(TEXT("Graphic Bindings")),ECategoryPriority::Important);
  if(!D){Category.AddCustomRow(FText::FromString(TEXT("Overlay"))).WholeRowContent()[SNew(STextBlock).Text(FText::FromString(TEXT("Choose a ScreenPass asset to see its fields.")))];return;}
  Category.AddCustomRow(FText::FromString(TEXT("Help"))).WholeRowContent()[SNew(STextBlock).AutoWrapText(true).Text(FText::FromString(TEXT("Bindings apply to this actor only. Template default inherits AE/asset bindings; Unbound uses authored content. Explicit content overrides still win.")))];
  auto* Settings=GetDefault<UScreenPassRuntimeSettings>();auto* ProviderClass=Settings->DataProviderClass.LoadSynchronous();
  auto* Provider=ProviderClass&&ProviderClass->ImplementsInterface(UScreenPassDataProvider::StaticClass())?ProviderClass->GetDefaultObject():nullptr;
  auto* MPC=Settings->TeamColors.LoadSynchronous();
  for(const auto& L:D->Layers){
   if(L.MatteOnly)continue;
   TArray<EScreenPassBindingKind> Kinds;if(L.IsText)Kinds.Add(EScreenPassBindingKind::Text);if(L.IsImage)Kinds.Add(EScreenPassBindingKind::Image);Kinds.Add(EScreenPassBindingKind::Color);
   for(auto Kind:Kinds){
    auto Options=MakeShared<TArray<TSharedPtr<FString>>>();Choices.Add(Options);
    Options->Add(MakeShared<FString>(TEXT("Template default")));Options->Add(MakeShared<FString>(TEXT("Unbound")));
    TArray<FString> Paths;
    if(Kind==EScreenPassBindingKind::Color){if(MPC)for(auto& P:MPC->VectorParameters)Paths.Add(P.ParameterName.ToString());}
    else if(Provider)Paths=IScreenPassDataProvider::Execute_GetBindablePaths(Provider,Kind);
    Paths.Sort();for(const auto& Path:Paths)Options->Add(MakeShared<FString>(Path));
    const FString Id=L.Id;
    auto GetSelection=[Weak=TWeakObjectPtr<AScreenPassActor>(Actor),Id,Kind]()->FString{
     auto* A=Weak.Get();if(!A)return TEXT("Template default");
     if(Kind==EScreenPassBindingKind::Color){const auto* P=A->ColorBindingOverrides.Find(Id);return P?(P->IsNone()?TEXT("Unbound"):P->ToString()):TEXT("Template default");}
     const auto* P=(Kind==EScreenPassBindingKind::Text?A->TextBindingOverrides:A->ImageBindingOverrides).Find(Id);return P?(P->IsEmpty()?TEXT("Unbound"):*P):TEXT("Template default");
    };
    FString Current=GetSelection();TSharedPtr<FString> Selected;for(auto& P:*Options)if(*P==Current)Selected=P;
    if(!Selected){Selected=MakeShared<FString>(Current);Options->Add(Selected);}
    FString Default=Kind==EScreenPassBindingKind::Color?L.ColorParameter:L.DataPath;
    if(Kind==EScreenPassBindingKind::Color){if(auto* P=Actor->Overlay->ColorBindings.Find(Id))Default=P->ToString();}
    else if(auto* P=(Kind==EScreenPassBindingKind::Text?Actor->Overlay->TextBindings:Actor->Overlay->ImageBindings).Find(Id))Default=*P;
    const FString Type=Kind==EScreenPassBindingKind::Text?TEXT("Text"):Kind==EScreenPassBindingKind::Image?TEXT("Image / Logo"):TEXT("Color");
    Category.AddCustomRow(FText::FromString(L.Name+Type)).NameContent()[SNew(STextBlock).Text(FText::FromString(L.Name+TEXT(" - ")+Type)).ToolTipText(FText::FromString(TEXT("Template: ")+(Default.IsEmpty()?TEXT("Unbound"):Default)))].ValueContent().MinDesiredWidth(280)[
     SNew(SComboBox<TSharedPtr<FString>>).OptionsSource(&Options.Get()).InitiallySelectedItem(Selected)
     .OnGenerateWidget_Lambda([](TSharedPtr<FString> P){return SNew(STextBlock).Text(FText::FromString(*P));})
     .OnSelectionChanged_Lambda([Weak=TWeakObjectPtr<AScreenPassActor>(Actor),Id,Kind,Options](TSharedPtr<FString> P,ESelectInfo::Type Select){
      auto* A=Weak.Get();if(!A||!P||Select==ESelectInfo::Direct)return;
      const FScopedTransaction Transaction(FText::FromString(TEXT("Change ScreenPass binding")));A->Modify();const bool Inherit=*P==TEXT("Template default");const FString Value=*P==TEXT("Unbound")?FString():*P;
      if(Kind==EScreenPassBindingKind::Color){if(Inherit)A->ColorBindingOverrides.Remove(Id);else A->ColorBindingOverrides.Add(Id,FName(*Value));}
      else{auto& Map=Kind==EScreenPassBindingKind::Text?A->TextBindingOverrides:A->ImageBindingOverrides;if(Inherit)Map.Remove(Id);else Map.Add(Id,Value);}
      A->RefreshBindings();A->UpdateOutput();A->MarkPackageDirty();
     })[SNew(STextBlock).Text_Lambda([GetSelection]{return FText::FromString(GetSelection());})]
    ];
   }
  }
 }
};
}
void RegisterScreenPassBindingDetails(){auto& Module=FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor");Module.RegisterCustomClassLayout("ScreenPassAsset",FOnGetDetailCustomizationInstance::CreateStatic(&FScreenPassAssetBindingDetails::Make));Module.RegisterCustomClassLayout("ScreenPassActor",FOnGetDetailCustomizationInstance::CreateStatic(&FScreenPassBindingDetails::Make));Module.RegisterCustomClassLayout("ScreenPassTextureActor",FOnGetDetailCustomizationInstance::CreateStatic(&FScreenPassBindingDetails::Make));}
void UnregisterScreenPassBindingDetails(){if(auto* Module=FModuleManager::GetModulePtr<FPropertyEditorModule>("PropertyEditor")){Module->UnregisterCustomClassLayout("ScreenPassAsset");Module->UnregisterCustomClassLayout("ScreenPassActor");Module->UnregisterCustomClassLayout("ScreenPassTextureActor");}}
