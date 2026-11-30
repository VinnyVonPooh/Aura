// Copyright (c) MarmoDrake. All Rights Reserved.

#include "AuraFireBlast.h"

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
	TArray<AAuraFireBall*> out;
	return out;
}

int32 UAuraFireBlast::GetNumFireBalls(int32 Level) const
{
	return MaxNumFireBalls;
}