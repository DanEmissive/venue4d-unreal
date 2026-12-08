#pragma once
#include "CoreMinimal.h"
#include "Subsystems/EngineSubsystem.h"
#include "ScreenPassImageCache.generated.h"
class UTexture2D;class UScreenPassImageSource;
USTRUCT()
struct FScreenPassCachedImage {
 GENERATED_BODY()
 UPROPERTY() TObjectPtr<UScreenPassImageSource> Prepared;
 UPROPERTY() FString Error;
 bool Pending=false;
 uint64 LastUsed=0;
};
// Shared per engine. CPU distance-field preparation never runs on the game/render thread.
UCLASS()
class VENUE4DSCREENPASS_API UScreenPassImageCache : public UEngineSubsystem {
 GENERATED_BODY()
public:
 UScreenPassImageSource* Request(UTexture2D* Texture,FString& Status);
private:
 UPROPERTY() TMap<TObjectPtr<UTexture2D>,FScreenPassCachedImage> Entries;
 int32 ActiveJobs=0;
};
