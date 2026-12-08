#pragma once
#include "ScreenPassActor.h"
#include "ScreenPassTextureActor.generated.h"
class UMaterialInstance;
class UMeshComponent;
class UMaterialInstanceDynamic;
USTRUCT(BlueprintType)
struct FScreenPassMaterialTarget {
 GENERATED_BODY()
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Target") TSoftObjectPtr<UMaterialInstance> Material;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Target") FName TextureParameter=TEXT("OverlayTexture");
};
USTRUCT()
struct FScreenPassAppliedTarget {
 GENERATED_BODY()
 UPROPERTY() TWeakObjectPtr<UMeshComponent> Component;
 UPROPERTY() TObjectPtr<UMaterialInterface> Original;
 UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Dynamic;
 UPROPERTY() FName Parameter;
 int32 Slot=0;
};
class UTextureRenderTarget2D;
class FWidgetRenderer;
UCLASS()
class VENUE4DSCREENPASS_API AScreenPassTextureActor : public AScreenPassActor {
 GENERATED_BODY()
public:
 AScreenPassTextureActor();
 // An explicit target asset can be sampled by any surface material, with no mesh coupling.
 UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Texture Output") TObjectPtr<UTextureRenderTarget2D> RenderTarget;
 // Soft material references select mesh slots; only transient per-component instances are modified.
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Texture Output") TArray<FScreenPassMaterialTarget> MaterialTargets;
 UPROPERTY(Transient,VisibleAnywhere,Category="Texture Output") TArray<FString> TargetIssues;
 UFUNCTION(CallInEditor,BlueprintCallable,Category="Texture Output") void RebindMaterials();
 virtual void Destroyed() override;
 virtual void EndPlay(const EEndPlayReason::Type Reason) override;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Texture Output",meta=(ClampMin="64",ClampMax="4096")) FIntPoint Resolution=FIntPoint(2048,2048);
 UPROPERTY(Transient,VisibleAnywhere,BlueprintReadOnly,Category="Texture Output") TObjectPtr<UTextureRenderTarget2D> OutputTexture;
 UFUNCTION(BlueprintCallable,CallInEditor,Category="Texture Output") void RefreshTexture();
 virtual bool UsesScreenSpace() const override { return false; }
 virtual bool IsTextureOutput() const override { return true; }
 virtual void UpdateOutput() override;
 virtual bool ShouldTickIfViewportsOnly() const override { return true; }
 virtual void BeginDestroy() override;
#if WITH_EDITOR
 virtual void PreSaveFromRoot(FObjectPreSaveRootContext Context) override;
 virtual void PostSaveFromRoot(FObjectPostSaveRootContext Context) override;
 virtual void PostEditChangeProperty(FPropertyChangedEvent& Event) override;
#endif
private:
 void DrawTexture(bool Force);
 void RestoreMaterials();
 void ApplyTargetTexture();
 UPROPERTY(Transient) TArray<FScreenPassAppliedTarget> AppliedTargets;
 uint32 TargetSignature=0;
 int32 LastLevelCount=-1;
 int32 LastBindingRevision=-1;
 FWidgetRenderer* TextureRenderer=nullptr;
 TSharedPtr<SWidget> TextureWidget;
 uint64 LastFrame=MAX_uint64;
 float LastTime=-1;
 bool LastVisible=false;
 bool LastForceUppercase=true;
 TWeakObjectPtr<UScreenPassAsset> LastOverlay;
};
