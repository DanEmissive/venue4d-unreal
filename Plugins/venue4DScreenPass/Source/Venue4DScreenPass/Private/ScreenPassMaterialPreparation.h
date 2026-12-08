#pragma once
class UMaterialInterface;
// Once per loaded material in editor builds; cooked builds use their cooked resources.
void PrepareOverlayMaterial(UMaterialInterface* Material);
