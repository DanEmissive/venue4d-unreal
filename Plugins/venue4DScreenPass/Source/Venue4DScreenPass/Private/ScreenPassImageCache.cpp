#include "ScreenPassImageCache.h"
#include "ScreenPassImageSource.h"
#include "Engine/Texture2D.h"
#include "Async/Async.h"

UScreenPassImageSource* UScreenPassImageCache::Request(UTexture2D* Texture,FString& Status){
 check(IsInGameThread());Status.Reset();if(!Texture)return nullptr;
 if(auto* Entry=Entries.Find(Texture)){Entry->LastUsed=GFrameCounter;Status=Entry->Pending?TEXT("Preparing logo effects; displaying original image."):Entry->Error;return Entry->Prepared;}
 if(ActiveJobs>=2){Status=TEXT("Logo preparation queued; displaying original image.");return nullptr;}
 // Keep memory bounded. Actors retain their currently resolved source independently of this cache.
 if(Entries.Num()>=16){UTexture2D* Oldest=nullptr;uint64 Frame=MAX_uint64;for(auto& Pair:Entries)if(!Pair.Value.Pending&&Pair.Value.LastUsed<Frame){Oldest=Pair.Key;Frame=Pair.Value.LastUsed;}if(Oldest)Entries.Remove(Oldest);}
 auto& Entry=Entries.Add(Texture);Entry.LastUsed=GFrameCounter;
 auto* Platform=Texture->GetPlatformData();const int32 W=Texture->GetSizeX(),H=Texture->GetSizeY();
 if(!Platform||Platform->PixelFormat!=PF_B8G8R8A8||W<=0||H<=0||W>2048||H>2048||Platform->Mips.Num()==0){Entry.Error=TEXT("Logo effects need readable BGRA8 pixels, at most 2048 square; original image retained.");Status=Entry.Error;return nullptr;}
 auto& Bulk=Platform->Mips[0].BulkData;
 if(!Bulk.IsBulkDataLoaded()||Bulk.GetBulkDataSize()!=int64(W)*H*sizeof(FColor)){Entry.Error=TEXT("Logo CPU pixels are unavailable; original image retained.");Status=Entry.Error;return nullptr;}
 TArray<FColor> Pixels;Pixels.SetNumUninitialized(W*H);const void* Data=Bulk.LockReadOnly();
 if(!Data){Bulk.Unlock();Entry.Error=TEXT("Logo CPU pixels could not be read.");Status=Entry.Error;return nullptr;}
 FMemory::Memcpy(Pixels.GetData(),Data,Pixels.Num()*sizeof(FColor));Bulk.Unlock();
 Entry.Pending=true;++ActiveJobs;Status=TEXT("Preparing logo effects; displaying original image.");
 const TWeakObjectPtr<UScreenPassImageCache> Weak(this);const TWeakObjectPtr<UTexture2D> Source(Texture);
 Async(EAsyncExecution::ThreadPool,[Weak,Source,W,H,Pixels=MoveTemp(Pixels)]() mutable {
  TArray<FColor> Field;FIntPoint Min,Max;FString Error;const bool OK=PrepareOverlayImageDistance(W,H,Pixels,Field,Min,Max,Error);
  AsyncTask(ENamedThreads::GameThread,[Weak,Source,W,H,Min,Max,OK,Error,Field=MoveTemp(Field)]() mutable {
   auto* Cache=Weak.Get();if(!Cache)return;--Cache->ActiveJobs;auto* Texture=Source.Get();auto* Found=Cache->Entries.Find(Texture);if(!Found)return;
   Found->Pending=false;if(!OK){Found->Error=Error;return;}
   auto* Prepared=NewObject<UScreenPassImageSource>(Cache);Prepared->SourceTexture=Texture;Prepared->Image=Texture;Prepared->Size=FIntPoint(W,H);Prepared->AlphaMin=Min;Prepared->AlphaMax=Max;
   const int32 P=UScreenPassImageSource::Padding;auto* Distance=UTexture2D::CreateTransient(W+2*P,H+2*P,PF_B8G8R8A8);
   if(!Distance){Found->Error=TEXT("Could not allocate logo distance texture.");return;}
   Distance->SRGB=false;Distance->NeverStream=true;Distance->Filter=TF_Bilinear;Distance->AddressX=TA_Clamp;Distance->AddressY=TA_Clamp;
   auto& Target=Distance->GetPlatformData()->Mips[0].BulkData;void* Data=Target.Lock(LOCK_READ_WRITE);FMemory::Memcpy(Data,Field.GetData(),Field.Num()*sizeof(FColor));Target.Unlock();Distance->UpdateResource();
   Prepared->DistanceField=Distance;Prepared->ContentHash=TEXT("runtime-")+Texture->GetPathName();Found->Prepared=Prepared;Found->Error.Reset();
  });
 });
 return nullptr;
}
