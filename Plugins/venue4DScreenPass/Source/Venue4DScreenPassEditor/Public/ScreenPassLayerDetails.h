#pragma once
#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "ScreenPassTextFit.h"
#include "ScreenPassAsset.h"
#include "ScreenPassLayerDetails.generated.h"
class UScreenPassAsset;
class UTexture2D;
class UFont;
class UScreenPassImageSource;

// A transient selection object supplies Unreal's native Details view. Only the asset is saved.
UCLASS(Transient)
class UScreenPassLayerDetails : public UObject {
 GENERATED_BODY()
public:
 UPROPERTY(VisibleAnywhere,Category="Layer") FString LayerName;
 UPROPERTY(VisibleAnywhere,Category="Layer") FString LayerType;
 UPROPERTY(EditAnywhere,Category="Transform",meta=(DisplayName="Position offset")) FVector2D PositionOffset=FVector2D::ZeroVector;
 UPROPERTY(EditAnywhere,Category="Appearance",meta=(DisplayName="Layer color",ToolTip="Replaces every fill and stroke color in this layer.")) FLinearColor Color=FLinearColor::White;
 UPROPERTY() bool bIsText=false;
 UPROPERTY() bool bIsImage=false;
 UPROPERTY() bool bIsSharedImage=false;
 UPROPERTY(VisibleAnywhere,Category="Shared image",meta=(EditCondition="bIsSharedImage",EditConditionHides)) FString ImageBinding;
 UPROPERTY(VisibleAnywhere,Category="Shared image",meta=(EditCondition="bIsSharedImage",EditConditionHides)) FString ImageEffect;
 UPROPERTY(EditAnywhere,Category="Shared image",meta=(EditCondition="bIsSharedImage",EditConditionHides,ToolTip="Replace every layer using this binding. Clear to use the AE source.")) TObjectPtr<UScreenPassImageSource> SharedImage;
 UPROPERTY(EditAnywhere,Category="Image",meta=(EditCondition="bIsImage",EditConditionHides,HideEditConditionToggle)) TObjectPtr<UTexture2D> Image;
 UPROPERTY(EditAnywhere,Category="Image",meta=(EditCondition="bIsImage",EditConditionHides,HideEditConditionToggle)) EScreenPassImageFit ImageFit=EScreenPassImageFit::Contain;
 UPROPERTY(EditAnywhere,Category="Text",meta=(EditCondition="bIsText",EditConditionHides,HideEditConditionToggle,ToolTip="Override this layer with an Unreal font asset. Clear to use the imported font mapping.")) TObjectPtr<UFont> FontAsset;
 UPROPERTY(EditAnywhere,Category="Text",meta=(EditCondition="bIsText",EditConditionHides,HideEditConditionToggle)) FString Text;
 UPROPERTY(VisibleAnywhere,Category="Text",meta=(EditCondition="bIsText",EditConditionHides,HideEditConditionToggle)) FString Font;
 UPROPERTY(EditAnywhere,Category="Text fitting",meta=(EditCondition="bIsText",EditConditionHides,HideEditConditionToggle,ShowOnlyInnerProperties)) FScreenPassTextFitSettings TextFit;
 UPROPERTY(EditAnywhere,Category="Text",meta=(EditCondition="bIsText",EditConditionHides,HideEditConditionToggle,ToolTip="Align the text around its authored paragraph origin. Reimport retains local overrides; Reset layer restores the AE alignment.")) EScreenPassTextAlignment TextAlignment=EScreenPassTextAlignment::Left;
 void SetLayer(UScreenPassAsset* InAsset,const FString& Id);
 virtual void PostEditChangeProperty(FPropertyChangedEvent& Event) override;
private:
 TWeakObjectPtr<UScreenPassAsset> Asset;
 FString LayerId;
};



