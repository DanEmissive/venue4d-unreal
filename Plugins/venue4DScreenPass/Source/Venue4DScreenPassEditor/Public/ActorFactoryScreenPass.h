#pragma once
#include "CoreMinimal.h"
#include "ActorFactories/ActorFactory.h"
#include "ActorFactoryScreenPass.generated.h"
// Dragging a ScreenPass asset into a level places an overlay actor playing it.
UCLASS()
class UActorFactoryScreenPass : public UActorFactory {
 GENERATED_BODY()
public:
 UActorFactoryScreenPass();
 virtual bool CanCreateActorFrom(const FAssetData& AssetData,FText& OutErrorMsg) override;
 virtual void PostSpawnActor(UObject* Asset,AActor* NewActor) override;
 virtual UObject* GetAssetFromActorInstance(AActor* ActorInstance) override;
};
