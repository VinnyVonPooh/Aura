// Copyright (c) MarmoDrake. All Rights Reserved.


#include "LoadScreenSaveGame.h"

bool ULoadScreenSaveGame::HasMap(const FString& InMapName) const
{
	for (auto Map : SavedMaps) {
		if (Map.MapAssetName == InMapName) {
			return true;
		}
	}

	return false;
}

FSavedMap ULoadScreenSaveGame::GetSavedMapWithMapName(const FString& InMapName) const
{
	for (auto Map : SavedMaps) {
		if (Map.MapAssetName == InMapName) {
			return Map;
		}
	}

	return FSavedMap();
}