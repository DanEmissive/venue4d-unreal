using UnrealBuildTool;
public class Venue4DScreenPassEditor : ModuleRules {
 public Venue4DScreenPassEditor(ReadOnlyTargetRules Target) : base(Target) {
  PCHUsage=PCHUsageMode.UseExplicitOrSharedPCHs;
  PrivateDependencyModuleNames.AddRange(new[]{"Core","CoreUObject","Engine","Venue4DScreenPass","UnrealEd","Slate","SlateCore","LevelEditor","AssetTools","Json","ToolMenus","UMG","RenderCore","RHI","SlateRHIRenderer","PropertyEditor","InputCore","AppFramework","Sequencer","MovieScene","MovieSceneTools","CurveEditor","LevelSequence","LevelSequenceEditor","Projects","DeveloperSettings","DirectoryWatcher","AssetRegistry","MainFrame","DesktopPlatform"});
 }
}




