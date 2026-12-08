#include "ScreenPassFontLibrary.h"
#include "Engine/Font.h"
#include "Engine/FontFace.h"
#include "Fonts/CompositeFont.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "FileHelpers.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "UObject/Package.h"
FString UScreenPassFontLibrary::AuditFonts(const FString& Folder){
 FARFilter Filter;Filter.PackagePaths.Add(FName(*Folder));Filter.bRecursivePaths=true;TArray<FAssetData> Assets;IAssetRegistry::GetChecked().GetAssets(Filter,Assets);TArray<TSharedPtr<FJsonValue>> Rows;
 for(const auto& Data:Assets){auto* Object=Data.GetAsset();auto* Face=Cast<UFontFace>(Object);auto* Font=Cast<UFont>(Object);if(!Face&&!Font)continue;auto Row=MakeShared<FJsonObject>();Row->SetStringField(TEXT("asset"),Object->GetPathName());Row->SetStringField(TEXT("type"),Face?TEXT("FontFace"):TEXT("Font"));bool Good=true;
  if(Face){Good=Face->GetFontFaceData()->HasData();Row->SetNumberField(TEXT("embeddedBytes"),Face->GetFontFaceData()->GetData().Num());Row->SetStringField(TEXT("source"),Face->SourceFilename);}
  if(Font){const auto* C=Font->GetCompositeFont();Good=C&&!C->DefaultTypeface.Fonts.IsEmpty();TArray<TSharedPtr<FJsonValue>> Entries;if(C)for(const auto& E:C->DefaultTypeface.Fonts){const auto* F=Cast<UFontFace>(E.Font.GetFontFaceAsset());Good&=F&&F->GetFontFaceData()->HasData();Entries.Add(MakeShared<FJsonValueString>(E.Name.ToString()+TEXT(" -> ")+(F?F->GetPathName():E.Font.GetFontFilename())));}Row->SetArrayField(TEXT("faces"),Entries);}
  Row->SetBoolField(TEXT("embeddedDataValid"),Good);TArray<FName> Refs;IAssetRegistry::GetChecked().GetReferencers(Data.PackageName,Refs);TArray<TSharedPtr<FJsonValue>> Names;for(auto N:Refs)Names.Add(MakeShared<FJsonValueString>(N.ToString()));Row->SetArrayField(TEXT("referencers"),Names);Rows.Add(MakeShared<FJsonValueObject>(Row));
 }
 auto Root=MakeShared<FJsonObject>();Root->SetArrayField(TEXT("fonts"),Rows);FString Json;FJsonSerializer::Serialize(Root,TJsonWriterFactory<>::Create(&Json));return Json;
}
bool UScreenPassFontLibrary::RepairApprovedFonts(const FString& SourceFolder,const FString& AssetFolder){
 if(IsRunningCommandlet()){UE_LOG(LogTemp,Error,TEXT("Font repair requires an editor session (offscreen is supported)."));return false;}
 // Only this explicitly approved family is repaired. Preserve existing face paths/references.
 const TArray<FString> Names={TEXT("Black"),TEXT("BlackItalic"),TEXT("Bold"),TEXT("BoldItalic"),TEXT("Regular")};TArray<TArray<uint8>> Bytes;
 for(const auto& Name:Names){TArray<uint8> Data;if(!FFileHelper::LoadFileToArray(Data,*(SourceFolder/(TEXT("BarlowCondensed-")+Name+TEXT(".ttf"))))||Data.Num()<1024)return false;Bytes.Add(MoveTemp(Data));}
 TArray<UPackage*> Packages;TArray<UFontFace*> Faces;
 for(int32 I=0;I<Names.Num();++I){const FString PS=TEXT("BarlowCondensed-")+Names[I];const FString Existing=AssetFolder/TEXT("Faces")/PS;const FString Path=FPackageName::DoesPackageExist(Existing)?Existing:AssetFolder/(TEXT("FF_")+PS.Replace(TEXT("-"),TEXT("_")));
  auto* Face=LoadObject<UFontFace>(nullptr,*(Path+TEXT(".")+FPaths::GetBaseFilename(Path)));if(!Face){auto* P=CreatePackage(*Path);Face=NewObject<UFontFace>(P,FName(*FPaths::GetBaseFilename(Path)),RF_Public|RF_Standalone|RF_Transactional);FAssetRegistryModule::AssetCreated(Face);}Face->Modify();Face->FontFaceData->SetData(MoveTemp(Bytes[I]));Face->SourceFilename=SourceFolder/(PS+TEXT(".ttf"));Face->LoadingPolicy=EFontLoadingPolicy::Inline;Face->PostEditChange();Face->MarkPackageDirty();Packages.Add(Face->GetPackage());Faces.Add(Face);
 }
 const FString Path=AssetFolder/TEXT("BarlowCondensed_Family");auto* Font=LoadObject<UFont>(nullptr,*(Path+TEXT(".BarlowCondensed_Family")));if(!Font){auto* P=CreatePackage(*Path);Font=NewObject<UFont>(P,TEXT("BarlowCondensed_Family"),RF_Public|RF_Standalone|RF_Transactional);FAssetRegistryModule::AssetCreated(Font);}Font->Modify();Font->FontCacheType=EFontCacheType::Runtime;auto& Composite=Font->GetMutableInternalCompositeFont();
 for(int32 I=0;I<Names.Num();++I){const FName Style(*Names[I]);auto* Entry=Composite.DefaultTypeface.Fonts.FindByPredicate([&](const FTypefaceEntry& E){return E.Name==Style;});if(Entry){Entry->Font=FFontData(Faces[I]);}else{FTypefaceEntry E(Style);E.Font=FFontData(Faces[I]);Composite.DefaultTypeface.Fonts.Add(E);}}Composite.MakeDirty();Font->PostEditChange();Font->MarkPackageDirty();Packages.Add(Font->GetPackage());return UEditorLoadingAndSavingUtils::SavePackages(Packages,true);
}
