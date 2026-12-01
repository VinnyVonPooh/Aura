// Copyright (c) MarmoDrake. All Rights Reserved.

#include "AuraFireBlast.h"

#include "Aura/AbilitySystem/AuraAbilitySystemLibrary.h"
#include "Aura/Actor/AuraFireBall.h"

FString UAuraFireBlast::GetDescription(int32 Level) const
{
	const int ScaledDamage = Damage.GetValueAtLevel(Level);
	const float ManaCost = FMath::Abs(GetManaCost(Level));
	const float Cooldown = GetCooldown(Level);

	return FString::Printf(TEXT("<Title>FIRE BLAST</>\n\n"
								"<Small>Level: </>"
								"<Level>%d</>\n"

								"<Small>ManaCost: </>"
								"<ManaCost>%.1f</>\n"

								"<Small>Cooldown: </>"
								"<Cooldown>%.1f</>\n"

								"<Default>Launches %d fire balls in all directions, each coming back and exploding upon return, causing </>"
								"<Damage>%d</>"
								"<Default> radial fire damage with a chance to burn</>"),
						   Level, ManaCost, Cooldown, GetNumFireBalls(Level), ScaledDamage);
}

FString UAuraFireBlast::GetNextLevelDescription(int32 Level) const
{
	const int ScaledDamage = Damage.GetValueAtLevel(Level);
	const float ManaCost = FMath::Abs(GetManaCost(Level));
	const float Cooldown = GetCooldown(Level);

	return FString::Printf(TEXT("<Title>NEXT LEVEL</>\n\n"
								"<Small>Level: </>"
								"<Level>%d</>\n"

								"<Small>ManaCost: </>"
								"<ManaCost>%.1f</>\n"

								"<Small>Cooldown: </>"
								"<Cooldown>%.1f</>\n"

								"<Default>Launches %d fire balls in all directions, each coming back and exploding upon return, causing </>"
								"<Damage>%d</>"
								"<Default> radial fire damage with a chance to burn</>"),
						   Level, ManaCost, Cooldown, GetNumFireBalls(Level), ScaledDamage);
}

TArray<AAuraFireBall*> UAuraFireBlast::SpawnFireBalls()
{
	TArray<AAuraFireBall*> FireBalls;

	const FVector Forward = GetAvatarActorFromActorInfo()->GetActorForwardVector();
	const FVector Location = GetAvatarActorFromActorInfo()->GetActorLocation();

	TArray<FRotator> Rotators =
		UAuraAbilitySystemLibrary::EvenlySpacedRotators(Forward, FVector::UpVector, 360.f, GetNumFireBalls(GetAbilityLevel()));

	for (const auto& Rotator : Rotators) {
		FTransform SpawnTransform;
		SpawnTransform.SetLocation(Location);
		SpawnTransform.SetRotation(Rotator.Quaternion());
		AAuraFireBall* FireBall = GetWorld()->SpawnActorDeferred<AAuraFireBall>(FireBallClass,								   //
																				SpawnTransform,								   //
																				GetOwningActorFromActorInfo(),				   //
																				CurrentActorInfo->PlayerController->GetPawn(), //
																				ESpawnActorCollisionHandlingMethod::AlwaysSpawn);

		FireBall->DamageEffectParams = MakeDamageEffectParamsFromClassDefaults();
		FireBall->ReturnToActor = GetAvatarActorFromActorInfo();

		FireBall->ExplosionDamageParams = MakeDamageEffectParamsFromClassDefaults();
		FireBall->SetOwner(GetAvatarActorFromActorInfo());

		FireBalls.Add(FireBall);
		FireBall->FinishSpawning(SpawnTransform);
	}
	return FireBalls;
}

int32 UAuraFireBlast::GetNumFireBalls(int32 Level) const
{
	return MaxNumFireBalls;
}