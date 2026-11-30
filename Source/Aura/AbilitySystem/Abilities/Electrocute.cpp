// Copyright (c) MarmoDrake. All Rights Reserved.


#include "Electrocute.h"

FString UElectrocute::GetDescription(int32 Level) const
{
	const int ScaledDamage = Damage.GetValueAtLevel(Level);
	const float ManaCost = FMath::Abs(GetManaCost(Level));
	const float Cooldown = GetCooldown(Level);

	if (Level == 1) {
		return FString::Printf(TEXT("<Title>ELECTROCUTE</>\n\n"
									"<Small>Level: </>"
									"<Level>%d</>\n"

									"<Small>ManaCost: </>"
									"<ManaCost>%.1f</>\n"

									"<Small>Cooldown: </>"
									"<Cooldown>%.1f</>\n"

									"<Default>Emits a beam of lightning connected with the target, repeatedly causing </>"
									"<Damage>%d</>"
									"<Default> lightning damage with a chance to stun</>"),
							   Level, ManaCost, Cooldown, ScaledDamage);
	}
	return FString::Printf(TEXT("<Title>ELECTROCUTE</>\n\n"
								"<Small>Level: </>"
								"<Level>%d</>\n"

								"<Small>ManaCost: </>"
								"<ManaCost>%.1f</>\n"

								"<Small>Cooldown: </>"
								"<Cooldown>%.1f</>\n"

								"<Default>Emits a beam of lightning propagating to %d additional targets nearby, repeatedly causing </>"
								"<Damage>%d</>"
								"<Default> lightning damage with a chance to stun</>"),
						   Level, ManaCost, Cooldown, GetNumShockTargets(Level), ScaledDamage);
}

FString UElectrocute::GetNextLevelDescription(int32 Level) const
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

								"<Default>Emits a beam of lightning propagating to %d additional targets nearby, repeatedly causing </>"
								"<Damage>%d</>"
								"<Default> lightning damage with a chance to stun</>"),
						   Level, ManaCost, Cooldown, GetNumShockTargets(Level), ScaledDamage);
}

int32 UElectrocute::GetNumShockTargets(int32 Level) const
{
	return FMath::Min(MaxNumShockTargets - 1, Level);
}