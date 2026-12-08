#include "ScreenPassTextStrokeRenderer.h"
#include "ScreenPassFonts.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "TextureResource.h"
#include "Fonts/CompositeFont.h"
#include "Misc/FileHelper.h"
THIRD_PARTY_INCLUDES_START
#include <ft2build.h>
#include FT_FREETYPE_H
#include FT_GLYPH_H
#include FT_STROKER_H
THIRD_PARTY_INCLUDES_END
void FScreenPassTextStrokeRenderer::AddReferencedObjects(FReferenceCollector& C){for(auto& P:Cache)C.AddReferencedObject(P.Value->Texture);}
const FScreenPassStrokeGlyph* FScreenPassTextStrokeRenderer::Glyph(UFont* Font,const FString& FontName,const FString& LocalPath,TCHAR Character,double Size,double Width){
 const FString Key=FString::Printf(TEXT("%s|%s|%s|%d|%.6f|%.6f"),Font?*Font->GetPathName():TEXT(""),*FontName,*LocalPath,int(Character),Size,Width);
 if(auto* Found=Cache.Find(Key))return Found->Get();
 if(Bytes>64*1024*1024||Size<=0||Size>4096||Width<=0||Width>64)return nullptr;
 TArray<uint8> Data;
 if(Font){auto* Composite=Font->GetCompositeFont();if(!Composite||Composite->DefaultTypeface.Fonts.IsEmpty())return nullptr;const auto* Typeface=ScreenPassFonts::FindTypeface(Font,FontName);const auto& F=Typeface?Typeface->Font:Composite->DefaultTypeface.Fonts[0].Font;
  if(auto Face=F.GetFontFaceData();Face&&Face->HasData())Data=Face->GetData();
  else if(!FFileHelper::LoadFileToArray(Data,*F.GetFontFilename()))return nullptr;
 }
#if WITH_EDITOR
 else if(!FFileHelper::LoadFileToArray(Data,*LocalPath))return nullptr;
#else
 else return nullptr;
#endif
 FT_Library Library=nullptr;FT_Face Face=nullptr;FT_Glyph Glyph=nullptr;FT_Stroker Stroker=nullptr;
 if(FT_Init_FreeType(&Library))return nullptr;
 auto Cleanup=[&](){if(Stroker)FT_Stroker_Done(Stroker);if(Glyph)FT_Done_Glyph(Glyph);if(Face)FT_Done_Face(Face);FT_Done_FreeType(Library);};
 const double RasterScale=FMath::Min(2.,2048./Size);
 if(FT_New_Memory_Face(Library,Data.GetData(),Data.Num(),0,&Face)||FT_Set_Char_Size(Face,0,FMath::RoundToInt(Size*RasterScale*64),72,72)||FT_Load_Char(Face,Character,FT_LOAD_NO_HINTING|FT_LOAD_NO_BITMAP)||FT_Get_Glyph(Face->glyph,&Glyph)||FT_Stroker_New(Library,&Stroker)){Cleanup();return nullptr;}
 FT_Stroker_Set(Stroker,FMath::RoundToInt(Width*.5*RasterScale*64),FT_STROKER_LINECAP_BUTT,FT_STROKER_LINEJOIN_ROUND,0);
 // Stroke (both borders), not StrokeBorder (only outer dilation).
 if(FT_Glyph_Stroke(&Glyph,Stroker,true)||FT_Glyph_To_Bitmap(&Glyph,FT_RENDER_MODE_NORMAL,nullptr,true)){Cleanup();return nullptr;}
 const auto Bitmap=reinterpret_cast<FT_BitmapGlyph>(Glyph);const int32 W=Bitmap->bitmap.width,H=Bitmap->bitmap.rows;
 if(W<=0||H<=0||W>4096||H>4096||Bytes+int64(W)*H*4>64*1024*1024){Cleanup();return nullptr;}
 TSharedPtr<FScreenPassStrokeGlyph> Result=MakeShared<FScreenPassStrokeGlyph>();Result->Origin=FVector2D(Bitmap->left,-Bitmap->top)/RasterScale;Result->Size=FVector2D(W,H)/RasterScale;
 Result->Texture=UTexture2D::CreateTransient(W,H,PF_B8G8R8A8);Result->Texture->SRGB=false;Result->Texture->Filter=TF_Bilinear;Result->Texture->AddressX=TA_Clamp;Result->Texture->AddressY=TA_Clamp;
 auto& Mip=Result->Texture->GetPlatformData()->Mips[0];auto* Pixels=static_cast<FColor*>(Mip.BulkData.Lock(LOCK_READ_WRITE));
 for(int32 Y=0;Y<H;++Y)for(int32 X=0;X<W;++X){const int32 Row=Bitmap->bitmap.pitch>=0?Y:H-1-Y;Pixels[Y*W+X]=FColor(255,255,255,Bitmap->bitmap.buffer[Row*FMath::Abs(Bitmap->bitmap.pitch)+X]);}
 Mip.BulkData.Unlock();Result->Texture->UpdateResource();Result->Brush.SetResourceObject(Result->Texture);Result->Brush.ImageSize=FVector2f(W,H);Result->Brush.DrawAs=ESlateBrushDrawType::Image;
 Cleanup();Bytes+=int64(W)*H*4;Cache.Add(Key,Result);return Result.Get();
}
