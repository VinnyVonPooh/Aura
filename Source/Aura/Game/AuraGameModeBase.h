// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "AuraGameModeBase.generated.h"

class ULootTiers;
class ULoadScreenSaveGame;
class USaveGame;
class UMVVM_LoadSlot;
class UAbilityInfo;
class UCharacterClassInfo;

UCLASS()
class AURA_API AAuraGameModeBase : public AGameModeBase
{
	GENERATED_BODY()

public:
	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;
	FString GetMapNameFromMapAssetName(const FString& MapAssetName) const;

	void SaveSlotData(const UMVVM_LoadSlot* LoadSlot, int32 SlotIndex) const;
	ULoadScreenSaveGame* GetSaveSlotData(const FString& SLotName, int32 SlotIndex) const;
	ULoadScreenSaveGame* RetrieveInGameSaveData() const;
	void SaveInGameSaveData(ULoadScreenSaveGame* SaveObject) const;

	void SaveWorldState(UWorld* World, const FString& DestinationMapAssetName = FString()) const;
	void LoadWorldState(UWorld* World) const;

	static void DeleteSlot(const FString& SLotName, int32 SlotIndex);

	void TravelToMap(const UMVVM_LoadSlot* Slot) const;

	void PlayerDied(ACharacter* DeadCharacter);

	// таблица с информацией о аттрибутах врагов в зависимости от класса
	UPROPERTY(EditDefaultsOnly, Category = "Character Class Defaults")
	TObjectPtr<UCharacterClassInfo> CharacterClassInfo;

	UPROPERTY(EditDefaultsOnly, Category = "Ability Info")
	TObjectPtr<UAbilityInfo> AbilityInfo;

	UPROPERTY(EditDefaultsOnly, Category = "LootTiers")
	TObjectPtr<ULootTiers> LootTiers;

	UPROPERTY(EditDefaultsOnly)
	TSubclassOf<USaveGame> LoadScreenSaveGameClass;

	UPROPERTY(EditDefaultsOnly)
	FString DefaultMapName;

	UPROPERTY(EditDefaultsOnly)
	TSoftObjectPtr<UWorld> DefaultMap;

	UPROPERTY(EditDefaultsOnly)
	FName DefaultPlayerStartTag;

	UPROPERTY(EditDefaultsOnly)
	TMap<FString, TSoftObjectPtr<UWorld>> Maps;

protected:
	virtual void BeginPlay() override;
};
