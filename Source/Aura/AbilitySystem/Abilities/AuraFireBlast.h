// Copyright (c) MarmoDrake. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "AuraDamageGameplayAbility.h"
#include "AuraFireBlast.generated.h"

UCLASS()
class AURA_API UAuraFireBlast : public UAuraDamageGameplayAbility
{
	GENERATED_BODY()

public:
	virtual FString GetDescription(int32 Level) const override;
	virtual FString GetNextLevelDescription(int32 Level) const override;

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "FireBlast")
	int32 MaxNumFireBalls = 12;

	int32 GetNumFireBalls(int32 Level) const;
};
