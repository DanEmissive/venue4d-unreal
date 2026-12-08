#pragma once
#include "CoreMinimal.h"
#include "Factories/Factory.h"
#include "EditorReimportHandler.h"
#include "ScreenPassFactory.generated.h"
UCLASS()
class UScreenPassFactory : public UFactory, public FReimportHandler {
 GENERATED_BODY()
public:
 UScreenPassFactory();
 virtual UObject* FactoryCreateFile(UClass*,UObject*,FName,EObjectFlags,const FString&,const TCHAR*,FFeedbackContext*,bool&) override;
 virtual bool CanReimport(UObject*,TArray<FString>&) override;
 virtual void SetReimportPaths(UObject*,const TArray<FString>&) override;
 virtual EReimportResult::Type Reimport(UObject*) override;
};
