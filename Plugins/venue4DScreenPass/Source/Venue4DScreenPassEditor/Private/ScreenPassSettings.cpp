#include "ScreenPassSettings.h"
#include "Misc/Paths.h"
UScreenPassSettings::UScreenPassSettings(){ExportFolder.Path=TEXT("Design/ScreenPass/Exports");AssetFolder.Path=TEXT("/Game/ScreenPass");}
FString UScreenPassSettings::ExportFolderOnDisk() const{
 FString Dir=FPaths::IsRelative(ExportFolder.Path)?FPaths::ProjectDir()/ExportFolder.Path:ExportFolder.Path;
 Dir=FPaths::ConvertRelativePathToFull(Dir);FPaths::NormalizeDirectoryName(Dir);return Dir;
}
TArray<FString> UScreenPassSettings::FontFolderPaths() const{
 TArray<FString> Paths;for(const auto& Folder:FontFolders)if(!Folder.Path.IsEmpty())Paths.Add(Folder.Path);
 if(Paths.IsEmpty())Paths.Add(TEXT("/Game"));return Paths;
}
