// Copyright (c) MarmoDrake. All Rights Reserved.

#include "PassiveNiagaraComponent.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Aura/AuraGameplayTags.h"
#include "Aura/AbilitySystem/AuraAbilitySystemComponent.h"
#include "Aura/Interaction/CombatInterface.h"

UPassiveNiagaraComponent::UPassiveNiagaraComponent()
{
	bAutoActivate = false;
}

void UPassiveNiagaraComponent::BeginPlay()
{
	Super::BeginPlay();

	ICombatInterface* CombatInterface = Cast<ICombatInterface>(GetOwner());

	if (auto* ASC = Cast<UAuraAbilitySystemComponent>(UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(GetOwner()))) {
		
		ASC->ActivatePassiveEffect.AddUObject(this, &ThisClass::OnPassiveActivate);
		if (ASC->bStartupAbilitiesGiven) {
			if (ASC->GetStatusFromAbilityTag(PassiveSpellTag) == FAuraGameplayTags::Get().Abilities_Status_Equipped) {
				Activate();
			}
		}

	} else if (CombatInterface) {

		CombatInterface->GetOnOnASCRegisteredDelegate().AddWeakLambda(this, [this](UAbilitySystemComponent* InASC) {
			if (auto* ASC = Cast<UAuraAbilitySystemComponent>(InASC)) {
				
				ASC->ActivatePassiveEffect.AddUObject(this, &ThisClass::OnPassiveActivate);
				if (ASC->bStartupAbilitiesGiven) {
					if (ASC->GetStatusFromAbilityTag(PassiveSpellTag) == FAuraGameplayTags::Get().Abilities_Status_Equipped) {
						Activate();
					}
				}
			}
		});
	}

	if (CombatInterface) {
		CombatInterface->GetOnDeathDelegate().AddDynamic(this, &ThisClass::OnOwnerDeath);
	}
}

void UPassiveNiagaraComponent::OnPassiveActivate(const FGameplayTag& AbilityTag, bool bActivate)
{
	if (AbilityTag.MatchesTagExact(PassiveSpellTag)) {
		if (bActivate && !IsActive()) {
			Activate();
		} else {
			Deactivate();
		}
	}
}

void UPassiveNiagaraComponent::OnOwnerDeath(AActor* DeadActor)
{
	Deactivate();
}