// Copyright (c) MarmoDrake. All Rights Reserved.


#include "ArcaneShards.h"

FString UArcaneShards::GetDescription(int32 Level) const
{
	const int ScaledDamage = Damage.GetValueAtLevel(Level);
	const float ManaCost = FMath::Abs(GetManaCost(Level));
	const float Cooldown = GetCooldown(Level);

	if (Level == 1) {
		return FString::Printf(TEXT("<Title>ARCANE SHARDS</>\n\n"
									"<Small>Level: </>"
									"<Level>%d</>\n"

									"<Small>ManaCost: </>"
									"<ManaCost>%.1f</>\n"

									"<Small>Cooldown: </>"
									"<Cooldown>%.1f</>\n"

									"<Default>Summon a shard of arcane energy, causing radial arcane damage of </>"
									"<Damage>%d</>"
									"<Default> at the shard origin</>"),
							   Level, ManaCost, Cooldown, ScaledDamage);
	}
	return FString::Printf(TEXT("<Title>ARCANE SHARDS</>\n\n"
								"<Small>Level: </>"
								"<Level>%d</>\n"

								"<Small>ManaCost: </>"
								"<ManaCost>%.1f</>\n"

								"<Small>Cooldown: </>"
								"<Cooldown>%.1f</>\n"

								"<Default>Summon %d shards of arcane energy, causing radial arcane damage of </>"
								"<Damage>%d</>"
								"<Default> at the shard origins</>"),
						   Level, ManaCost, Cooldown, GetNumShards(Level), ScaledDamage);
}

FString UArcaneShards::GetNextLevelDescription(int32 Level) const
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

								"<Default>Summon %d shards of arcane energy, causing radial arcane damage of </>"
								"<Damage>%d</>"
								"<Default> at the shard origins</>"),
						   Level, ManaCost, Cooldown, GetNumShards(Level), ScaledDamage);
}

int32 UArcaneShards::GetNumShards(int32 Level) const
{
	return FMath::Min(MaxNumShards, Level);
}