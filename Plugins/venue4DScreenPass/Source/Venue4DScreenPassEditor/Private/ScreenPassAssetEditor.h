#pragma once
#include "CoreMinimal.h"
class UScreenPassAsset;
class IAssetTypeActions;
class SWidget;
TSharedRef<IAssetTypeActions> MakeScreenPassAssetActions();
TSharedRef<SWidget> MakeScreenPassEditorPanel(UScreenPassAsset* Asset);

