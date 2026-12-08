#include "ScreenPassLayerDetails.h"
#include "ScreenPassAsset.h"
#include "ScreenPassImageSource.h"
#include "Framework/Notifications/NotificationManager.h"
#include "Widgets/Notifications/SNotificationList.h"
void UScreenPassLayerDetails::SetLayer(UScreenPassAsset* InAsset,const FString& Id){
 Asset=InAsset;LayerId=Id;
 if(!InAsset)return;
 auto D=InAsset->GetDocument();if(!D)return;
 for(const auto& L:D->Layers)if(L.Id==Id){
  LayerName=L.Name;LayerType=L.IsText?TEXT("Text"):(L.IsImage?TEXT("Image"):TEXT("Shape"));bIsText=L.IsText;bIsImage=L.IsImage&&L.ImageBinding.IsEmpty();bIsSharedImage=!L.ImageBinding.IsEmpty();ImageBinding=L.ImageBinding;ImageEffect=L.ImageMode;SharedImage=InAsset->ImageSourceOverrides.FindRef(ImageBinding);Font=L.FontName;
  FontAsset=InAsset->LayerFonts.FindRef(Id);Image=InAsset->LayerImages.FindRef(Id);if(!Image)Image=InAsset->ImportedImages.FindRef(Id);ImageFit=InAsset->LayerImageFit.FindRef(Id);
  Text=InAsset->LayerText.Contains(Id)?InAsset->LayerText[Id]:L.Text;
  Color=InAsset->LayerColors.Contains(Id)?InAsset->LayerColors[Id]:((L.IsText||bIsSharedImage)?L.Color:(L.Paths.Num()?L.Paths[0].Color:FLinearColor::White));
  PositionOffset=InAsset->LayerOffsets.Contains(Id)?InAsset->LayerOffsets[Id]:FVector2D::ZeroVector;
  TextFit=InAsset->LayerTextFit.FindRef(Id);
  TextAlignment=InAsset->LayerTextAlignment.Contains(Id)?InAsset->LayerTextAlignment[Id]:L.TextAlignment;
  return;
 }
}
void UScreenPassLayerDetails::PostEditChangeProperty(FPropertyChangedEvent& Event){
 if(auto* A=Asset.Get()){
  const FName Field=Event.MemberProperty?Event.MemberProperty->GetFName():NAME_None;
  bool Valid=true;
  if(Field==GET_MEMBER_NAME_CHECKED(UScreenPassLayerDetails,SharedImage)&&SharedImage){FString Error;Valid=A->ValidateImageSource(ImageBinding,SharedImage,Error);}
  if(Field==GET_MEMBER_NAME_CHECKED(UScreenPassLayerDetails,Text))for(TCHAR C:Text)if(C<32||C>126){Valid=false;break;}
  if(Valid){
   A->Modify();
   if(Field==GET_MEMBER_NAME_CHECKED(UScreenPassLayerDetails,SharedImage)){if(SharedImage)A->ImageSourceOverrides.Add(ImageBinding,SharedImage);else A->ImageSourceOverrides.Remove(ImageBinding);}
   else if(Field==GET_MEMBER_NAME_CHECKED(UScreenPassLayerDetails,TextAlignment))A->LayerTextAlignment.Add(LayerId,TextAlignment);
   else if(Field==GET_MEMBER_NAME_CHECKED(UScreenPassLayerDetails,Text))A->LayerText.Add(LayerId,Text);
   else if(Field==GET_MEMBER_NAME_CHECKED(UScreenPassLayerDetails,FontAsset)){if(FontAsset)A->LayerFonts.Add(LayerId,FontAsset);else A->LayerFonts.Remove(LayerId);}
   else if(Field==GET_MEMBER_NAME_CHECKED(UScreenPassLayerDetails,Image)){if(Image)A->LayerImages.Add(LayerId,Image);else A->LayerImages.Remove(LayerId);}
   else if(Field==GET_MEMBER_NAME_CHECKED(UScreenPassLayerDetails,ImageFit))A->LayerImageFit.Add(LayerId,ImageFit);
   else if(Field==GET_MEMBER_NAME_CHECKED(UScreenPassLayerDetails,Color))A->LayerColors.Add(LayerId,Color);
   else if(Field==GET_MEMBER_NAME_CHECKED(UScreenPassLayerDetails,PositionOffset))A->LayerOffsets.Add(LayerId,PositionOffset);
   else if(Field==GET_MEMBER_NAME_CHECKED(UScreenPassLayerDetails,TextFit)){
    if(!FMath::IsFinite(TextFit.MaxWidth)||TextFit.MaxWidth<0)TextFit.MaxWidth=0;
    if(!FMath::IsFinite(TextFit.MaxHeight)||TextFit.MaxHeight<0)TextFit.MaxHeight=0;
    A->LayerTextFit.Add(LayerId,TextFit);
   }
   A->MarkPackageDirty();A->PostEditChange();
  }else{
   SetLayer(A,LayerId);
   FNotificationInfo Info(FText::FromString(Field==GET_MEMBER_NAME_CHECKED(UScreenPassLayerDetails,SharedImage)?"Image preparation is incomplete; previous source retained.":"This overlay profile supports single-line ASCII text."));Info.ExpireDuration=4;FSlateNotificationManager::Get().AddNotification(Info);
  }
 }
 Super::PostEditChangeProperty(Event);
}

