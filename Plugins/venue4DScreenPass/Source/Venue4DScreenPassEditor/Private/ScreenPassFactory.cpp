#include "ScreenPassFactory.h"
#include "ScreenPassAsset.h"
#include "ScreenPassImportLibrary.h"
#include "Misc/FileHelper.h"
UScreenPassFactory::UScreenPassFactory(){SupportedClass=UScreenPassAsset::StaticClass();bEditorImport=true;Formats.Add(TEXT("v4do;venue4D ScreenPass Package"));}
UObject* UScreenPassFactory::FactoryCreateFile(UClass* Class,UObject* Parent,FName Name,EObjectFlags Flags,const FString& Filename,const TCHAR*,FFeedbackContext* Warn,bool& Canceled){
 Canceled=false;FString Json,Error;
 if(!FFileHelper::LoadFileToString(Json,*Filename)||!FScreenPassDocument::Parse(Json,Error)){Warn->Logf(ELogVerbosity::Error,TEXT("ScreenPass import stopped: %s"),*Error);return nullptr;}
 auto* Asset=NewObject<UScreenPassAsset>(Parent,Class,Name,Flags);
 if(!Asset->SetDocument(Json,Filename,Error)){Warn->Logf(ELogVerbosity::Error,TEXT("%s"),*Error);return nullptr;}
 UScreenPassImportLibrary::AssignFonts(Asset);return Asset;
}
bool UScreenPassFactory::CanReimport(UObject* Object,TArray<FString>& Paths){auto* A=Cast<UScreenPassAsset>(Object);if(!A)return false;Paths.Add(A->GetResolvedSourceFile());return true;}
void UScreenPassFactory::SetReimportPaths(UObject* Object,const TArray<FString>& Paths){if(auto* A=Cast<UScreenPassAsset>(Object);A&&Paths.Num()==1)A->SourceFile=Paths[0];}
EReimportResult::Type UScreenPassFactory::Reimport(UObject* Object){
 auto* A=Cast<UScreenPassAsset>(Object);if(!A)return EReimportResult::Failed;
 FString Json,Error;if(!FFileHelper::LoadFileToString(Json,*A->GetResolvedSourceFile())||!A->SetDocument(Json,A->GetResolvedSourceFile(),Error)){
 UE_LOG(LogTemp,Error,TEXT("ScreenPass reimport stopped; previous document retained: %s"),*Error);return EReimportResult::Failed;}
 UScreenPassImportLibrary::AssignFonts(A);return EReimportResult::Succeeded;
}
