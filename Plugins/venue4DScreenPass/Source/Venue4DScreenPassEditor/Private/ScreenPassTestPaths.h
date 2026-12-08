#pragma once
#include "CoreMinimal.h"
#include "Interfaces/IPluginManager.h"
#include "Misc/Paths.h"
// Test fixtures ship inside the plugin (Tools/Tests/Fixtures), so the suites run in any project that has it.
inline FString ScreenPassFixtureDir(){
 const TSharedPtr<IPlugin> Plugin=IPluginManager::Get().FindPlugin(TEXT("venue4DScreenPass"));
 return Plugin.IsValid()?FPaths::ConvertRelativePathToFull(Plugin->GetBaseDir()/TEXT("Tools/Tests/Fixtures")):FString();
}
