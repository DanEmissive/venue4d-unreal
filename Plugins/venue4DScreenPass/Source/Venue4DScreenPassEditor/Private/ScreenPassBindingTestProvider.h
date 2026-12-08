#pragma once
#include "CoreMinimal.h"
#include "ScreenPassDataProvider.h"
#include "ScreenPassBindingTestProvider.generated.h"
UCLASS()
class UScreenPassBindingTestProvider : public UObject, public IScreenPassDataProvider {
 GENERATED_BODY()
public:
 TMap<FString,FString> Values;
 virtual bool ResolveText_Implementation(const UObject*,const FString& Path,FString& Value) const override {const auto* P=Values.Find(Path);if(!P)return false;Value=*P;return true;}
 virtual bool ResolveImage_Implementation(const UObject*,const FString&,UTexture2D*& Value) const override {Value=nullptr;return false;}
 virtual TArray<FString> GetBindablePaths_Implementation(EScreenPassBindingKind Kind) const override {TArray<FString> Paths;if(Kind==EScreenPassBindingKind::Text)Values.GetKeys(Paths);return Paths;}
};
