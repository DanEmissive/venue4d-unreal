#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ScreenPassContent.h"
#include "ScreenPassActor.generated.h"
class UScreenPassAsset;
class SWidget;
class UFont;
class UTexture2D;
class UScreenPassImageSource;
class UMaterialInterface;
class UPostProcessComponent;
class UTextureRenderTarget2D;
class FWidgetRenderer;
class UMaterialInstanceDynamic;
class UMaterialParameterCollection;
UENUM(BlueprintType)
enum class EScreenPassFit : uint8 { Contain,Cover };
UCLASS()
class VENUE4DSCREENPASS_API AScreenPassActor : public AActor {
 GENERATED_BODY()
public:
 AScreenPassActor();
 UFUNCTION(BlueprintCallable,Category="Content") bool ApplyContent(const FScreenPassContent& Content,FString& Error);
 bool ValidateContent(const FScreenPassContent& Content,FString& Error) const;
 // Presentation only: preserve the original authored, bound and overridden strings.
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Content",meta=(DisplayName="Force Uppercase",ToolTip="Display all text in uppercase, including live bindings and manual overrides. Disable to preserve source casing.")) bool ForceUppercase=true;
 FString ResolveLayerText(const FString& Id,const FString& Name,const FString& Fallback) const;
 FLinearColor ResolveLayerColor(const FString& Id,const FString& Name,FLinearColor Fallback) const;
 UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Content") int32 ContentRevision=0;

 UPROPERTY(VisibleAnywhere,Category="Overlay") TObjectPtr<USceneComponent> Root;
 UPROPERTY() TObjectPtr<UMaterialInterface> MatteMaterial;
 UPROPERTY() TObjectPtr<UMaterialInterface> ImageEffectMaterial;
 UPROPERTY(EditAnywhere,BlueprintReadOnly,Category="Shared images",meta=(ToolTip="One prepared source replaces original, matte, silhouette and outlines for this binding. Per-layer image overrides do not apply to bound layers.")) TMap<FString,TObjectPtr<UScreenPassImageSource>> SharedImageOverrides;
 UFUNCTION(BlueprintCallable,Category="Shared images") bool SetSharedImage(FString Binding,UScreenPassImageSource* Source);
 UScreenPassImageSource* ResolveSharedImage(const FString& Binding) const;
 // Called whenever time, visibility or content may have changed (tick, clip evaluation, editor refresh).
 // The screen-space actor repaints its widget on tick; the texture actor redraws its render target here.
 UFUNCTION(BlueprintCallable,Category="Overlay") virtual void UpdateOutput();
 virtual bool UsesScreenSpace() const;
 virtual bool IsTextureOutput() const { return false; }
 virtual bool ShouldTickIfViewportsOnly() const override { return true; }
 virtual void BeginDestroy() override;
 // Explicit actor overrides win over the resolved snapshot; asset defaults are last.
 UPROPERTY(Transient) TObjectPtr<UObject> DataProvider;
 UPROPERTY(EditAnywhere,Category="Data bindings",meta=(ToolTip="Preview staged Venue4D data in the editor. Game and PIE always use live data.")) bool PreviewData=false;
 // Absence inherits the template; an empty entry explicitly disables its binding.
 UPROPERTY() TMap<FString,FString> TextBindingOverrides;
 UPROPERTY() TMap<FString,FString> ImageBindingOverrides;
 UPROPERTY() TMap<FString,FName> ColorBindingOverrides;
 UPROPERTY(Transient,VisibleAnywhere,Category="Data bindings") TArray<FString> BindingIssues;
 UPROPERTY(Transient) TSet<FString> HiddenBoundLayers;
 UPROPERTY(Transient) TMap<FString,TObjectPtr<UTexture2D>> BoundImageFallbacks;
 UPROPERTY(Transient,VisibleAnywhere,Category="Data bindings") int32 BindingRevision=0;
 UPROPERTY(Transient) FScreenPassContent ResolvedData;
 UPROPERTY(Transient) TObjectPtr<UScreenPassAsset> DataOverlay;
 bool RefreshBindings();
 virtual void PostRegisterAllComponents() override;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Overlay") TObjectPtr<UScreenPassAsset> Overlay;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Overlay") EScreenPassFit Fit=EScreenPassFit::Contain;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Interp,Category="Playback",meta=(ClampMin="0")) float Time=2;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Playback") bool AutoPlay=false;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Playback") bool Loop=false;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Overlay") bool Visible=true;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Guides",meta=(DisplayName="Show Frame Guides",ToolTip="Editor preview only: thin red frame and centered title-safe outlines. Available even outside a clip.")) bool ShowFrameGuides=false;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Guides",meta=(EditCondition="ShowFrameGuides",ClampMin="1",ToolTip="Centered title-safe dimensions in the overlay composition's pixels.")) FIntPoint TitleSafeSize=FIntPoint(1440,1200);
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Content",meta=(ToolTip="Keys are AE layer names, such as TITLE | SCREEN.")) TMap<FString,FString> TextOverrides;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Content") TMap<FString,FLinearColor> ColorOverrides;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Content",meta=(ToolTip="AE layer name or stable ID. Empty entries use the overlay asset font.")) TMap<FString,TObjectPtr<UFont>> FontOverrides;
 UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Content",meta=(ToolTip="AE image layer name or stable ID. Empty entries use the overlay asset image.")) TMap<FString,TObjectPtr<UTexture2D>> ImageOverrides;
 UFUNCTION(CallInEditor,Category="Content") void ExposeTextFields();
 UFUNCTION(CallInEditor,Category="Content") void ExposeImageAndFontFields();
 virtual void BeginPlay() override;
 virtual void EndPlay(const EEndPlayReason::Type Reason) override;
 virtual void Tick(float DeltaSeconds) override;
private:
 TSharedPtr<SWidget> RuntimeWidget;
 void UpdateGradedOutput();
 UPROPERTY() TObjectPtr<UPostProcessComponent> GradedComposite;
 UPROPERTY() TSoftObjectPtr<UMaterialInterface> GradedMaterial;
 UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> GradedMID;
 UPROPERTY(Transient) TObjectPtr<UTextureRenderTarget2D> GradedTarget;
 FWidgetRenderer* GradedRenderer=nullptr;
 TSharedPtr<SWidget> GradedWidget;
 uint64 LastGradedFrame=MAX_uint64;
 float LastGradedTime=-1;
 int32 LastGradedRevision=-1;
 bool LastGradedUppercase=true;

 UPROPERTY(Transient) TObjectPtr<UObject> DefaultDataProvider;

 UPROPERTY(Transient) TObjectPtr<UMaterialParameterCollection> BindingColors;
};

