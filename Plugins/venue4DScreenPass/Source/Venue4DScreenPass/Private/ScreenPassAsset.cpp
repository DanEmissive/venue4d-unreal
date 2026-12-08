#include "ScreenPassAsset.h"
#include "ScreenPassAnimation.h"
#include "ScreenPassImageSource.h"
#include "Hash/CityHash.h"
#include "Misc/Paths.h"
#if WITH_EDITOR
#include "ImageUtils.h"
#include "TextureCompiler.h"
#include "Engine/Texture2D.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#endif
TSharedPtr<const FScreenPassDocument> UScreenPassAsset::GetDocument() const {
 if(!Cached && !DocumentJson.IsEmpty()){FString Error; Cached=FScreenPassDocument::Parse(DocumentJson,Error);}
 return Cached;
}
FString UScreenPassAsset::GetResolvedSourceFile() const {return SourceFile.IsEmpty()?FString():FPaths::ConvertRelativePathToFull(FPaths::ProjectDir(),SourceFile);}
bool UScreenPassAsset::SetDocument(const FString& Json,const FString& Filename,FString& Error){
 const FString SourcePath=Filename.IsEmpty()?FString():FPaths::ConvertRelativePathToFull(FPaths::ProjectDir(),Filename);
 auto Candidate=FScreenPassDocument::Parse(Json,Error);
 if(!Candidate||!UScreenPassAnimation::ValidateSource(*Candidate,Error))return false;
 if(auto Existing=GetDocument();Existing&&!Existing->TemplateGuid.IsEmpty()&&!Existing->TemplateGuid.Equals(Candidate->TemplateGuid,ESearchCase::IgnoreCase)){Error=TEXT("This package belongs to a different template. Import it as a new asset.");return false;}

#if WITH_EDITOR
 // Decode every source before mutating the asset: a bad image stops the whole reimport.
 TMap<FString,FImage> Images;
 for(const auto& L:Candidate->Layers)if(L.IsImage){
  if(!FPaths::IsRelative(L.ImageFile)){Error=L.Name+TEXT(": image resources must be relative to the package.");return false;}
  FString Root=FPaths::ConvertRelativePathToFull(FPaths::GetPath(SourcePath));FPaths::NormalizeDirectoryName(Root);
  FString Path=FPaths::ConvertRelativePathToFull(Root,L.ImageFile);FPaths::NormalizeFilename(Path);FPaths::CollapseRelativeDirectories(Path);
  if(!Path.StartsWith(Root+TEXT("/"),ESearchCase::IgnoreCase)){Error=L.Name+TEXT(": image resource leaves the package directory.");return false;}

  TArray<uint8> Bytes;FImage Image;
  if(!FFileHelper::LoadFileToArray(Bytes,*Path)||Bytes.Num()<24||Bytes[0]!=137||Bytes[1]!=80||Bytes[2]!=78||Bytes[3]!=71){Error=L.Name+TEXT(": missing or invalid PNG.");return false;}
  auto Dimension=[&](int32 I){return (uint32(Bytes[I])<<24)|(uint32(Bytes[I+1])<<16)|(uint32(Bytes[I+2])<<8)|Bytes[I+3];};
  if(Dimension(16)!=L.ImageSize.X||Dimension(20)!=L.ImageSize.Y||!FImageUtils::DecompressImage(Bytes.GetData(),Bytes.Num(),Image)||Image.NumSlices!=1){Error=L.Name+TEXT(": PNG size differs from the exported layer.");return false;}
  FImage Converted;Image.CopyTo(Converted,ERawImageFormat::BGRA8,EGammaSpace::sRGB);Images.Add(L.Id,MoveTemp(Converted));
 }
 // All preparations complete before document/overrides are changed.
 TMap<FString,TObjectPtr<UScreenPassImageSource>> Prepared;
 for(const auto& L:Candidate->Layers)if(!L.ImageBinding.IsEmpty()&&!Prepared.Contains(L.ImageBinding)){
  const auto& Input=Images[L.Id];TArray<FColor> Pixels;Pixels.Append(reinterpret_cast<const FColor*>(Input.RawData.GetData()),Input.SizeX*Input.SizeY);
  auto* Source=NewObject<UScreenPassImageSource>(this,NAME_None,RF_Transactional);
  if(!Source->PreparePixels(Input.SizeX,Input.SizeY,Pixels,Error)){Error=L.Name+TEXT(": ")+Error;return false;}
  Prepared.Add(L.ImageBinding,Source);
 }
 if(Prepared.Num()>4){Error=TEXT("At most four prepared shared images per overlay in this profile.");return false;}
 Modify();
 TMap<FString,TObjectPtr<UTexture2D>> NewImages;
 for(auto& Entry:Images){
  const auto* Layer=Candidate->Layers.FindByPredicate([&](const auto& L){return L.Id==Entry.Key;});
  if(Layer&&!Layer->ImageBinding.IsEmpty()){NewImages.Add(Entry.Key,Prepared[Layer->ImageBinding]->Image);continue;}
  auto& Image=Entry.Value;TArray<FColor> Pixels;Pixels.Append(reinterpret_cast<const FColor*>(Image.RawData.GetData()),Image.SizeX*Image.SizeY);
  FCreateTexture2DParameters Params;Params.bUseAlpha=true;Params.CompressionSettings=TC_EditorIcon;Params.MipGenSettings=TMGS_NoMipmaps;Params.TextureGroup=TEXTUREGROUP_UI;
  auto* Texture=FImageUtils::CreateTexture2D(Image.SizeX,Image.SizeY,Pixels,this,MakeUniqueObjectName(this,UTexture2D::StaticClass(),TEXT("ImportedImage")).ToString(),RF_Transactional,Params);
  FTextureCompilingManager::Get().FinishCompilation({Texture});
  NewImages.Add(Entry.Key,Texture);
 }
 ImportedImages=MoveTemp(NewImages);ImportedImageSources=MoveTemp(Prepared);
#endif
 Modify(); DocumentJson=Json;SourceFile=SourcePath;const FString ProjectRoot=FPaths::ConvertRelativePathToFull(FPaths::ProjectDir());if(SourceFile.StartsWith(ProjectRoot,ESearchCase::IgnoreCase))FPaths::MakePathRelativeTo(SourceFile,*ProjectRoot);TemplateGuid=Candidate->TemplateGuid;SourceRevision=Candidate->Revision;SourceHash=HashSource(Json);Cached=Candidate;EnsureImportedAnimation();MarkPackageDirty();return true;
}
FString UScreenPassAsset::HashSource(const FString& Json){return FString::Printf(TEXT("%016llx"),CityHash64(reinterpret_cast<const char*>(*Json),Json.Len()*sizeof(TCHAR)));}
void UScreenPassAsset::PostLoad(){Super::PostLoad();Cached.Reset();}
#if WITH_EDITOR
void UScreenPassAsset::PostEditUndo(){Super::PostEditUndo();Cached.Reset();}
#endif

void UScreenPassAsset::EnsureImportedAnimation(){
 auto D=GetDocument();if(!D)return;
 Modify();
 if(!Animation){Animation=NewObject<UScreenPassAnimation>(this,NAME_None,RF_Transactional);Animation->Initialize(D->Duration,D->FrameRate);}
 Animation->ImportSource(*D);
}

