#pragma once
#include "CoreMinimal.h"
#include "Containers/Ticker.h"
struct FFileChangeData;
// Watches the ScreenPass export folder and imports what After Effects writes there (Project Settings > Plugins >
// venue4D ScreenPass > Import Automatically). The first full sync runs once the editor window is up. Off in
// commandlets, unattended runs and with -ScreenPassNoAutoImport.
class FScreenPassAutoImport {
public:
 void Start();
 void Stop();
private:
 bool Tick(float);
 void Watch();
 void Unwatch();
 void OnChanged(const TArray<FFileChangeData>& Changes);
 FString WatchedDir;
 FDelegateHandle WatchHandle,SettingsHandle;
 FTSTicker::FDelegateHandle TickHandle;
 bool bSynced=false,bPending=false;
 double LastChange=0;
};
