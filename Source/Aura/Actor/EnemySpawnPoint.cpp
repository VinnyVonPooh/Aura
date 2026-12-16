// Copyright (c) MarmoDrake. All Rights Reserved.

#include "EnemySpawnPoint.h"

#include "Aura/Characters/AuraEnemy.h"

void AEnemySpawnPoint::SpawnEnemy() const
{
	AAuraEnemy* Enemy = GetWorld()->SpawnActorDeferred<AAuraEnemy>(EnemyClass, GetActorTransform(), nullptr, nullptr,
																   ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
	Enemy->SetLevel(EnemyLevel);
	Enemy->SetCharacterClass(CharacterClass);

	Enemy->FinishSpawning(GetActorTransform());
	Enemy->SpawnDefaultController();
}