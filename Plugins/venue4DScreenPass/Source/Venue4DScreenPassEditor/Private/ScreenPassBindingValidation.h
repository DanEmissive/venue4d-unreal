#pragma once
#include "ScreenPassAsset.h"
#include "ScreenPassDataProvider.h"
#include "ScreenPassRuntimeSettings.h"
#include "Materials/MaterialParameterCollection.h"
inline TArray<FString> DescribeScreenPassBindings(UScreenPassAsset* Asset,TArray<FString>& Warnings){
 TArray<FString> Rows;auto D=Asset?Asset->GetDocument():nullptr;if(!D)return Rows;
 const auto* Settings=GetDefault<UScreenPassRuntimeSettings>();auto* Class=Settings->DataProviderClass.LoadSynchronous();
 UObject* Provider=Class&&Class->ImplementsInterface(UScreenPassDataProvider::StaticClass())?Class->GetDefaultObject():nullptr;
 const auto Text=Provider?IScreenPassDataProvider::Execute_GetBindablePaths(Provider,EScreenPassBindingKind::Text):TArray<FString>();
 const auto Images=Provider?IScreenPassDataProvider::Execute_GetBindablePaths(Provider,EScreenPassBindingKind::Image):TArray<FString>();
 auto* MPC=Settings->TeamColors.LoadSynchronous();TSet<FName> Colors;if(MPC)for(const auto& P:MPC->VectorParameters)Colors.Add(P.ParameterName);
 for(const auto& L:D->Layers){
  FString Path=L.DataPath;const auto& Map=L.IsText?Asset->TextBindings:Asset->ImageBindings;if(const auto* P=Map.Find(L.Id))Path=*P;
  if(!Path.IsEmpty()&&(L.IsText||L.IsImage)){Rows.Add(L.Name+TEXT(" -> ")+Path);if(!(L.IsText?Text:Images).Contains(Path))Warnings.Add(L.Name+TEXT(": provider does not list ")+Path);}
  FName Color(*L.ColorParameter);if(const auto* P=Asset->ColorBindings.Find(L.Id))Color=*P;
  if(!Color.IsNone()){Rows.Add(L.Name+TEXT(" -> color ")+Color.ToString());if(!Colors.Contains(Color))Warnings.Add(L.Name+TEXT(": configured MPC has no ")+Color.ToString());}
 }
 return Rows;
}
