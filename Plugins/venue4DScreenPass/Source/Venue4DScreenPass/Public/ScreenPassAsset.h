#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "ScreenPassDocument.h"
#include "ScreenPassTextFit.h"
#include "ScreenPassAsset.generated.h"
class UFont;
class UTexture2D;
class UScreenPassImageSource;
UENUM(BlueprintType)
enum class EScreenPassImageFit : uint8 { Contain,Cover,Stretch };
class UScreenPassAnimation;
UCLASS(BlueprintType)
class VENUE4DSCREENPASS_API UScreenPassAsset : public UDataAsset {
 GENERATED_BODY()
public:
 UPROPERTY(EditAnywhere,Category="Rendering",meta=(ToolTip="Screen output only: composite before bloom and tonemapping so the scene grade applies. Surface output is always processed by its scene material.")) bool Graded=false;
 // Stable layer IDs map to host data paths, or to MPC vector parameter names.
 UPROPERTY(EditAnywhere,Category="Data bindings") TMap<FString,FString> TextBindings;
 UPROPERTY(EditAnywhere,Category="Data bindings") TMap<FString,FString> ImageBindings;
 UPROPERTY(EditAnywhere,Category="Data bindings") TMap<FString,FName> ColorBindings;
 UPROPERTY(VisibleAnywhere,AssetRegistrySearchable,Category="Source") FString SourceFile;
 FString GetResolvedSourceFile() const;
 // Identity of the AE template (its GUID) and the export revision this asset holds. Searchable tags let the
 // importer match a package to its asset, and tell whether it is current, without loading the asset.
 UPROPERTY(VisibleAnywhere,AssetRegistrySearchable,Category="Source") FString TemplateGuid;
 UPROPERTY(VisibleAnywhere,AssetRegistrySearchable,Category="Source") int32 SourceRevision=0;
 UPROPERTY(AssetRegistrySearchable) FString SourceHash;
 UPROPERTY(VisibleAnywhere,Category="Source") FString Profile=TEXT("venue-overlay-prototype-1");
#if WITH_EDITORONLY_DATA
 UPROPERTY(EditAnywhere,Category="Preview background",meta=(DisplayName="Preview Image",ToolTip="Reference image used only in this asset editor. Never rendered in a level or game.")) TObjectPtr<UTexture2D> PreviewImage;
 UPROPERTY(EditAnywhere,Category="Preview background",meta=(DisplayName="Image Fit")) EScreenPassImageFit PreviewImageFit=EScreenPassImageFit::Contain;
#endif
 // Assign properly licensed Unreal font assets for portable/cooked use.
 UPROPERTY(EditAnywhere,Category="Fonts") TMap<FString,TObjectPtr<UFont>> Fonts;
 // AE fonts with no Font asset yet, set on import. Their text draws from the AE machine's own font file in the
 // editor, and not at all in a packaged build.
 UPROPERTY(VisibleAnywhere,AssetRegistrySearchable,Category="Fonts") FString MissingFonts;
 // Stable layer IDs keep local edits separate from imported animation.
 UPROPERTY() TMap<FString,TObjectPtr<UFont>> LayerFonts;
 UPROPERTY() TMap<FString,TObjectPtr<UTexture2D>> ImportedImages;
 UPROPERTY(VisibleAnywhere,Category="Shared images") TMap<FString,TObjectPtr<UScreenPassImageSource>> ImportedImageSources;
 UPROPERTY(EditAnywhere,Category="Shared images",meta=(ToolTip="Prepared image assets replace every layer using a shared binding. Empty entries use the imported source.")) TMap<FString,TObjectPtr<UScreenPassImageSource>> ImageSourceOverrides;
 UPROPERTY() TMap<FString,TObjectPtr<UTexture2D>> LayerImages;
 UPROPERTY() TMap<FString,EScreenPassImageFit> LayerImageFit;
 UPROPERTY() TMap<FString,FString> LayerText;
 UPROPERTY() TMap<FString,EScreenPassTextAlignment> LayerTextAlignment;
 UPROPERTY() TMap<FString,FLinearColor> LayerColors;
 UPROPERTY() TMap<FString,FVector2D> LayerOffsets;
 UPROPERTY() TMap<FString,FScreenPassTextFitSettings> LayerTextFit;
 UPROPERTY(Instanced) TObjectPtr<UScreenPassAnimation> Animation;
 UPROPERTY() FString DocumentJson;
 TSharedPtr<const FScreenPassDocument> GetDocument() const;
 bool SetDocument(const FString& Json,const FString& Filename,FString& Error);
 static FString HashSource(const FString& Json);
 void EnsureImportedAnimation();
 bool ValidateImageSource(const FString& Binding,const UScreenPassImageSource* Source,FString& Error) const;
 virtual void PostLoad() override;
#if WITH_EDITOR
 virtual void PostEditUndo() override;
#endif
private:
 mutable TSharedPtr<FScreenPassDocument> Cached;
};




