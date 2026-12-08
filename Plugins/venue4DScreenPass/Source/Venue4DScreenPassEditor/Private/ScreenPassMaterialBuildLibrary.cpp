#include "ScreenPassMaterialBuildLibrary.h"
#include "Materials/Material.h"
#include "MaterialShared.h"
#include "ShaderCompiler.h"
bool UScreenPassMaterialBuildLibrary::FinalizeGeneratedMaterial(UMaterial* Material){
 if(!Material)return false;
 Material->ForceRecompileForRendering();
 Material->UpdateMaterialShaderCacheAndTextureReferences();
 GShaderCompilingManager->FinishAllCompilation();
 const auto* Resource=Material->GetMaterialResource(GMaxRHIShaderPlatform);
 if(!Resource||Resource->GetCompileErrors().Num())return false;
 Material->MarkPackageDirty();return true;
}
