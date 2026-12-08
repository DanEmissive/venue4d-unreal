#include "ScreenPassMaterialPreparation.h"
#include "Materials/MaterialInterface.h"
#if WITH_EDITOR
#include "Materials/Material.h"
#include "MaterialShared.h"
#endif
void PrepareOverlayMaterial(UMaterialInterface* Interface){
#if WITH_EDITOR
 // Loaded UE 5.8 resources produced incorrect PP pixels and a blank UI composite;
 // the same graphs pass GPU readback after rebuilding the initial resource.
 static TSet<TWeakObjectPtr<UMaterial>> Prepared;
 auto* Material=Interface?Interface->GetMaterial():nullptr;
 if(Material&&!Prepared.Contains(Material)){
  Material->ForceRecompileForRendering();
  if(auto* Resource=Material->GetMaterialResource(GMaxRHIShaderPlatform)){Resource->FinishCacheShaders();Resource->FinishCompilation();}
  Prepared.Add(Material);
 }
#endif
}
