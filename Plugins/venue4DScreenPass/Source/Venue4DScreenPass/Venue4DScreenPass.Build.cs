using UnrealBuildTool;
public class Venue4DScreenPass : ModuleRules {
 public Venue4DScreenPass(ReadOnlyTargetRules Target) : base(Target) {
  AddEngineThirdPartyPrivateStaticDependencies(Target,"FreeType2","UElibPNG","zlib");
  PCHUsage=PCHUsageMode.UseExplicitOrSharedPCHs;
  PublicDependencyModuleNames.AddRange(new[]{"Core","DeveloperSettings","CoreUObject","Engine","Slate","SlateCore","MovieScene"});
  PrivateDependencyModuleNames.AddRange(new[]{"UMG","Json","ImageCore","RenderCore","RHI"});
 }
}

