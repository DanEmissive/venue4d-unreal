#pragma once
#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "ScreenPassRuntimeSettings.generated.h"
class UMaterialParameterCollection;
class UScreenPassImageSource;
UCLASS(config=Game,defaultconfig,meta=(DisplayName="ScreenPass Playback"))
class VENUE4DSCREENPASS_API UScreenPassRuntimeSettings : public UDeveloperSettings {
 GENERATED_BODY()
public:
 virtual FName GetCategoryName() const override { return TEXT("Plugins"); }
 UPROPERTY(config,EditAnywhere,Category="Data",meta=(MustImplement="/Script/Venue4DScreenPass.ScreenPassDataProvider")) TSoftClassPtr<UObject> DataProviderClass;
 UPROPERTY(config,EditAnywhere,Category="Colors") TSoftObjectPtr<UMaterialParameterCollection> TeamColors;
};
