// Copyright (c) MarmoDrake. All Rights Reserved.

#include "AuraAbilitySystemComponent.h"

#include "AuraAbilitySystemLibrary.h"
#include "Abilities/AuraGameplayAbility.h"
#include "Aura/AuraGameplayTags.h"
#include "Aura/AuraLogChannels.h"
#include "Aura/Game/LoadScreenSaveGame.h"
#include "Aura/Interaction/PlayerInterface.h"
#include "Data/AbilityInfo.h"

void UAuraAbilitySystemComponent::AbilityActorInfoSet()
{
	OnGameplayEffectAppliedDelegateToSelf.AddUObject(this, &ThisClass::ClientEffectApplied);
}

// выполняется только на сервере
void UAuraAbilitySystemComponent::AddCharacterAbilities(const TArray<TSubclassOf<UGameplayAbility>>& StartupAbilities)
{
	for (const auto& AbilityClass : StartupAbilities) {
		auto AbilitySpec = FGameplayAbilitySpec(AbilityClass, 1);

		if (const auto* AuraAbility = Cast<UAuraGameplayAbility>(AbilitySpec.Ability)) {
			AbilitySpec.DynamicAbilityTags.AddTag(AuraAbility->StartupInputTag);
			AbilitySpec.DynamicAbilityTags.AddTag(FAuraGameplayTags::Get().Abilities_Status_Equipped);
			GiveAbility(AbilitySpec);
		}
	}
	bStartupAbilitiesGiven = true;
	AbilitiesGivenDelegate.Broadcast();
}

void UAuraAbilitySystemComponent::AddCharacterPassiveAbilities(const TArray<TSubclassOf<UGameplayAbility>>& StartupPassiveAbilities)
{
	for (const auto& AbilityClass : StartupPassiveAbilities) {
		auto AbilitySpec = FGameplayAbilitySpec(AbilityClass, 1);
		AbilitySpec.DynamicAbilityTags.AddTag(FAuraGameplayTags::Get().Abilities_Status_Equipped);
		GiveAbilityAndActivateOnce(AbilitySpec);
	}
}

void UAuraAbilitySystemComponent::AddCharacterAbilitiesFromSaveData(const ULoadScreenSaveGame* SaveData)
{
	const auto& GameplayTags = FAuraGameplayTags::Get();

	for (const auto& Data : SaveData->SavedAbilities) {
		const auto LoadedAbilityClass = Data.GameplayAbility;
		auto LoadedAbilitySpec = FGameplayAbilitySpec(LoadedAbilityClass, Data.AbilityLevel);

		LoadedAbilitySpec.DynamicAbilityTags.AddTag(Data.AbilitySlot);
		LoadedAbilitySpec.DynamicAbilityTags.AddTag(Data.AbilityStatus);

		if (Data.AbilityType == GameplayTags.Abilities_Type_Offensive) {

			GiveAbility(LoadedAbilitySpec);

		} else if (Data.AbilityType == GameplayTags.Abilities_Type_Passive) {

			if (Data.AbilityStatus.MatchesTagExact(GameplayTags.Abilities_Status_Equipped)) {
				GiveAbilityAndActivateOnce(LoadedAbilitySpec);
			} else {
				GiveAbility(LoadedAbilitySpec);
			}
		}
	}

	bStartupAbilitiesGiven = true;
	AbilitiesGivenDelegate.Broadcast();
}

void UAuraAbilitySystemComponent::AbilityInputTagHeld(const FGameplayTag& InputTag)
{
	if (!InputTag.IsValid()) {
		return;
	}

	FScopedAbilityListLock ActiveScopeLock(*this);
	for (auto& AbilitySpec : GetActivatableAbilities()) {
		if (AbilitySpec.DynamicAbilityTags.HasTagExact(InputTag)) {

			AbilitySpecInputPressed(AbilitySpec);
			if (!AbilitySpec.IsActive()) {
				TryActivateAbility(AbilitySpec.Handle);
			}
		}
	}
}

void UAuraAbilitySystemComponent::AbilityInputTagPressed(const FGameplayTag& InputTag)
{
	if (!InputTag.IsValid()) {
		return;
	}

	FScopedAbilityListLock ActiveScopeLock(*this);
	for (auto& AbilitySpec : GetActivatableAbilities()) {
		if (AbilitySpec.DynamicAbilityTags.HasTagExact(InputTag)) {

			AbilitySpecInputPressed(AbilitySpec);
			if (AbilitySpec.IsActive()) {

				// Сигнал в абилку об отпускании кнопки
				// Из-за Instanced Per Execution есть несколько инстансов, нужно выбрать активный
				for (const UGameplayAbility* AbilityInstance : AbilitySpec.GetAbilityInstances()) {
					if (!AbilityInstance || !AbilityInstance->IsActive()) {
						continue;
					}

					InvokeReplicatedEvent(EAbilityGenericReplicatedEvent::InputPressed, AbilityInstance->GetCurrentAbilitySpecHandle(),
										  AbilityInstance->GetCurrentActivationInfo().GetActivationPredictionKey());
				}
			}
		}
	}
}

void UAuraAbilitySystemComponent::AbilityInputTagReleased(const FGameplayTag& InputTag)
{
	if (!InputTag.IsValid()) {
		return;
	}

	FScopedAbilityListLock ActiveScopeLock(*this);
	for (FGameplayAbilitySpec& AbilitySpec : GetActivatableAbilities()) {
		if (!AbilitySpec.DynamicAbilityTags.HasTagExact(InputTag) || !AbilitySpec.IsActive()) {
			continue;
		}

		AbilitySpecInputReleased(AbilitySpec);

		// Сигнал в абилку об отпускании кнопки
		// Из-за Instanced Per Execution есть несколько инстансов, нужно выбрать активный
		for (const UGameplayAbility* AbilityInstance : AbilitySpec.GetAbilityInstances()) {
			if (!AbilityInstance || !AbilityInstance->IsActive()) {
				continue;
			}

			InvokeReplicatedEvent(EAbilityGenericReplicatedEvent::InputReleased, AbilityInstance->GetCurrentAbilitySpecHandle(),
								  AbilityInstance->GetCurrentActivationInfo().GetActivationPredictionKey());
		}
	}
}

void UAuraAbilitySystemComponent::ForEachAbility(const FForEachAbility& Delegate)
{
	// блокируем систему, чтобы она не зменилась до конца функции - сигнал может ловиться там, где система может меняться, что приведёт к
	// неопределённому результату
	FScopedAbilityListLock ActiveScopeLock(*this);
	for (auto& AbilitySpec : GetActivatableAbilities()) {
		if (!Delegate.ExecuteIfBound(AbilitySpec)) {
			UE_LOG(LogAura, Error, TEXT("Failed to execute delegate in %hs"), __FUNCTION__);
		}
	}
}

FGameplayTag UAuraAbilitySystemComponent::GetAbilityTagFromSpec(const FGameplayAbilitySpec& AbilitySpec)
{
	if (AbilitySpec.Ability) {

		for (const auto& Tag : AbilitySpec.Ability.Get()->AbilityTags) {
			if (Tag.MatchesTag(FGameplayTag::RequestGameplayTag(FName("Abilities")))) {
				return Tag;
			}
		}
	}

	return FGameplayTag();
}

FGameplayTag UAuraAbilitySystemComponent::GetInputTagFromSpec(const FGameplayAbilitySpec& AbilitySpec)
{
	if (AbilitySpec.Ability) {

		for (const auto& Tag : AbilitySpec.DynamicAbilityTags) {
			if (Tag.MatchesTag(FGameplayTag::RequestGameplayTag(FName("InputTag")))) {
				return Tag;
			}
		}
	}

	return FGameplayTag();
}

FGameplayTag UAuraAbilitySystemComponent::GetStatusFromSpec(const FGameplayAbilitySpec& AbilitySpec)
{
	if (AbilitySpec.Ability) {

		for (const auto& StatusTag : AbilitySpec.DynamicAbilityTags) {
			if (StatusTag.MatchesTag(FAuraGameplayTags::Get().Abilities_Status)) {
				return StatusTag;
			}
		}
	}

	return FGameplayTag();
}

FGameplayTag UAuraAbilitySystemComponent::GetStatusFromAbilityTag(const FGameplayTag& AbilityTag)
{
	if (const auto* Spec = GetSpecFromAbilityTag(AbilityTag)) {
		return GetStatusFromSpec(*Spec);
	}
	return FGameplayTag();
}

FGameplayTag UAuraAbilitySystemComponent::GetInputTagFromTag(const FGameplayTag& Tag)
{
	if (const auto* Spec = GetSpecFromAbilityTag(Tag)) {
		return GetInputTagFromSpec(*Spec);
	}
	return FGameplayTag();
}

FGameplayAbilitySpec* UAuraAbilitySystemComponent::GetSpecFromAbilityTag(const FGameplayTag& AbilityTag)
{
	// Локаем лист абилок, чтобы не поменять в цикле
	FScopedAbilityListLock ActiveScopeLock(*this);
	for (auto& AbilitySpec : GetActivatableAbilities()) {
		for (const auto& Tag : AbilitySpec.Ability.Get()->AbilityTags) {
			if (Tag.MatchesTag(AbilityTag)) {
				return &AbilitySpec;
			}
		}
	}
	return nullptr;
}

FGameplayAbilitySpec* UAuraAbilitySystemComponent::GetSpecWithSlot(const FGameplayTag& Slot)
{
	FScopedAbilityListLock ActiveScopeLock(*this);
	for (FGameplayAbilitySpec& AbilitySpec : GetActivatableAbilities()) {
		if (AbilityHasSlot(AbilitySpec, Slot)) {
			return &AbilitySpec;
		}
	}
	return nullptr;
}

void UAuraAbilitySystemComponent::UpgradeAttribute(const FGameplayTag& AttributeTag)
{
	if (GetAvatarActor()->Implements<UPlayerInterface>()) {
		if (IPlayerInterface::Execute_GetAttributePoints(GetAvatarActor()) > 0) {

			// Вызов функции на сервере
			ServerUpgradeAttribute(AttributeTag);
		}
	}
}

void UAuraAbilitySystemComponent::ServerUpgradeAttribute_Implementation(const FGameplayTag& AttributeTag)
{
	// слушаем через абилку GA_ListenForEvents
	// а потом применяем через GE_EventBasedEffect
	FGameplayEventData Payload;
	Payload.EventTag = AttributeTag;
	Payload.EventMagnitude = 1;

	UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(GetAvatarActor(), AttributeTag, Payload);

	if (GetAvatarActor()->Implements<UPlayerInterface>()) {
		IPlayerInterface::Execute_AddToAttributePoints(GetAvatarActor(), -1);
	}
}

// предоставление абилок (спеллов) которые подходят по уровню
// Выполняется на сервере
void UAuraAbilitySystemComponent::UpdateAbilityStatuses(int32 Level)
{
	auto* AbilityInfo = UAuraAbilitySystemLibrary::GetAbilityInfo(GetAvatarActor());
	for (const auto& Info : AbilityInfo->AbilityInformation) {

		if (!Info.AbilityTag.IsValid()) {
			continue;
		}
		if (Level < Info.LevelRequirement) {
			continue;
		}
		// проверка, что абилка не была уже предоставлена персонажу
		if (!GetSpecFromAbilityTag(Info.AbilityTag)) {
			FGameplayAbilitySpec AbilitySpec = FGameplayAbilitySpec(Info.Ability, 1);
			AbilitySpec.DynamicAbilityTags.AddTag(FAuraGameplayTags::Get().Abilities_Status_Eligible);
			GiveAbility(AbilitySpec);

			MarkAbilitySpecDirty(AbilitySpec);

			// отправка сигнала и на сервер и на клиент
			ClientUpdateAbilityStatus(Info.AbilityTag, FAuraGameplayTags::Get().Abilities_Status_Eligible, 1);
		}
	}
}

// Функция для эквипа спелла, назначение новых кнопок
void UAuraAbilitySystemComponent::ServerEquipAbility_Implementation(const FGameplayTag& AbilityTag, const FGameplayTag& Slot)
{
	if (auto* AbilitySpec = GetSpecFromAbilityTag(AbilityTag)) {
		const FGameplayTag PrevSlot = GetInputTagFromSpec(*AbilitySpec);
		const FGameplayTag Status = GetStatusFromSpec(*AbilitySpec);

		const auto& GameplayTags = FAuraGameplayTags::Get();

		if (Status == GameplayTags.Abilities_Status_Equipped || Status == GameplayTags.Abilities_Status_Unlocked) {

			// Активация/деактивация абилок
			// В слоте есть абилка, надо почистить перед тем как ставить новую
			if (!SlotIsEmpty(Slot)) {
				if (auto* SpecWithSlot = GetSpecWithSlot(Slot)) {

					// в слоте таже абилка, что сейчас туда ставим
					if (AbilityTag.MatchesTagExact(GetAbilityTagFromSpec(*SpecWithSlot))) {
						ClientEquipAbility_Implementation(AbilityTag, GameplayTags.Abilities_Status_Equipped, Slot, PrevSlot);
						return;
					}
					// Если пассивная абилка
					if (IsPassiveAbility(*SpecWithSlot)) {
						MulticastActivatePassiveEffect(GetAbilityTagFromSpec(*SpecWithSlot), false);
						DeactivatePassiveAbility.Broadcast(GetAbilityTagFromSpec(*SpecWithSlot));
					}

					ClearSlot(*SpecWithSlot);
				}
			}

			// Абилка не назначена на какой-то другой слот
			if (!AbilityHasAnySlot(*AbilitySpec)) {
				if (IsPassiveAbility(*AbilitySpec)) {
					TryActivateAbility(AbilitySpec->Handle);
					MulticastActivatePassiveEffect(AbilityTag, true);
				}

				// ставим абилке статус экипированной
				AbilitySpec->DynamicAbilityTags.RemoveTag(GetStatusFromSpec(*AbilitySpec));
				AbilitySpec->DynamicAbilityTags.AddTag(GameplayTags.Abilities_Status_Equipped);
			}
			// Чистим старый слот, записываем новый
			AssignSlotToAbility(*AbilitySpec, Slot);
			MarkAbilitySpecDirty(*AbilitySpec);
		}

		ClientEquipAbility(AbilityTag, GameplayTags.Abilities_Status_Equipped, Slot, PrevSlot);
	}
}

void UAuraAbilitySystemComponent::ClientEquipAbility_Implementation(const FGameplayTag& AbilityTag, const FGameplayTag& Status,
																	const FGameplayTag& Slot, const FGameplayTag& PrevSlot)
{
	AbilityEquipped.Broadcast(AbilityTag, Status, Slot, PrevSlot);
}

bool UAuraAbilitySystemComponent::GetDescriptionsByAbilityTag(const FGameplayTag& AbilityTag, FString& OutDescription,
															  FString& OutNextLevelDescription)
{
	if (const auto* AbilitySpec = GetSpecFromAbilityTag(AbilityTag)) {

		if (const auto* AuraAbility = Cast<UAuraGameplayAbility>(AbilitySpec->Ability)) {
			OutDescription = AuraAbility->GetDescription(AbilitySpec->Level);
			OutNextLevelDescription = AuraAbility->GetNextLevelDescription(AbilitySpec->Level + 1);
			return true;
		}
	}

	const auto* AbilityInfo = UAuraAbilitySystemLibrary::GetAbilityInfo(GetAvatarActor());
	if (!AbilityTag.IsValid() || AbilityTag.MatchesTagExact(FAuraGameplayTags::Get().Abilities_None)) {
		OutDescription = FString();
	} else {
		OutDescription = UAuraGameplayAbility::GetLockedDescription(AbilityInfo->FindAbilityInfoForTag(AbilityTag).LevelRequirement);
	}

	OutNextLevelDescription = FString();
	return false;
}

void UAuraAbilitySystemComponent::ClearSlot(FGameplayAbilitySpec& Spec)
{
	const FGameplayTag Slot = GetInputTagFromSpec(Spec);
	Spec.DynamicAbilityTags.RemoveTag(Slot);
}

void UAuraAbilitySystemComponent::ClearAbilitiesOfSlot(const FGameplayTag& Slot)
{
	FScopedAbilityListLock ActiveScopeLock(*this);
	for (auto& Spec : GetActivatableAbilities()) {
		if (AbilityHasSlot(Spec, Slot)) {
			ClearSlot(Spec);
		}
	}
}

bool UAuraAbilitySystemComponent::AbilityHasSlot(const FGameplayAbilitySpec& Spec, const FGameplayTag& Slot)
{
	return Spec.DynamicAbilityTags.HasTagExact(Slot);
}

bool UAuraAbilitySystemComponent::AbilityHasAnySlot(const FGameplayAbilitySpec& Spec)
{
	return Spec.DynamicAbilityTags.HasTag(FAuraGameplayTags::Get().InputTag);
}

bool UAuraAbilitySystemComponent::SlotIsEmpty(const FGameplayTag& Slot)
{
	FScopedAbilityListLock ActiveScopeLock(*this);
	for (auto& Spec : GetActivatableAbilities()) {
		if (AbilityHasSlot(Spec, Slot)) {
			return false;
		}
	}
	return true;
}

bool UAuraAbilitySystemComponent::IsPassiveAbility(const FGameplayAbilitySpec& Spec) const
{
	const auto* AbilityInfo = UAuraAbilitySystemLibrary::GetAbilityInfo(GetAvatarActor());
	const FGameplayTag AbilityTag = GetAbilityTagFromSpec(Spec);
	const auto& Info = AbilityInfo->FindAbilityInfoForTag(AbilityTag);

	return Info.AbilityTypeTag.MatchesTagExact(FAuraGameplayTags::Get().Abilities_Type_Passive);
}

void UAuraAbilitySystemComponent::AssignSlotToAbility(FGameplayAbilitySpec& Spec, const FGameplayTag& Slot)
{
	ClearSlot(Spec);
	Spec.DynamicAbilityTags.AddTag(Slot);
}

void UAuraAbilitySystemComponent::ServerSpendSpellPoint_Implementation(const FGameplayTag& AbilityTag)
{
	if (auto* AbilitySpec = GetSpecFromAbilityTag(AbilityTag)) {

		// Отнимаем от очков спелла
		if (GetAvatarActor()->Implements<UPlayerInterface>()) {
			IPlayerInterface::Execute_AddToSpellPoints(GetAvatarActor(), -1);
		}

		// начисляем очко в выбранный спелл
		FGameplayTag Status = GetStatusFromSpec(*AbilitySpec);
		const auto GameplayTags = FAuraGameplayTags::Get();

		if (Status.MatchesTagExact(GameplayTags.Abilities_Status_Eligible)) {

			AbilitySpec->DynamicAbilityTags.RemoveTag(GameplayTags.Abilities_Status_Eligible);
			AbilitySpec->DynamicAbilityTags.AddTag(GameplayTags.Abilities_Status_Unlocked);
			Status = GameplayTags.Abilities_Status_Unlocked;

		} else if (Status.MatchesTagExact(GameplayTags.Abilities_Status_Equipped) ||
				   Status.MatchesTagExact(GameplayTags.Abilities_Status_Unlocked)) {

			AbilitySpec->Level += 1;
		}

		ClientUpdateAbilityStatus(AbilityTag, Status, AbilitySpec->Level);
		MarkAbilitySpecDirty(*AbilitySpec);
	}
}

// Для того чтобы эффект ловился и на клиенте и на сервере необходимо использовать такой нейминг конвеншн Client..._Implementation
void UAuraAbilitySystemComponent::ClientEffectApplied_Implementation(UAbilitySystemComponent* AbilitySystemComponent,
																	 const FGameplayEffectSpec& EffectSpec,
																	 FActiveGameplayEffectHandle ActiveEffectHandle) const
{
	FGameplayTagContainer TagContainer;
	EffectSpec.GetAllAssetTags(TagContainer);

	EffectAssetTags.Broadcast(TagContainer);
}

void UAuraAbilitySystemComponent::ClientUpdateAbilityStatus_Implementation(const FGameplayTag& AbilityTag, const FGameplayTag& StatusTag,
																		   int32 AbilityLevel)
{
	AbilityStatusChanged.Broadcast(AbilityTag, StatusTag, AbilityLevel);
}

void UAuraAbilitySystemComponent::OnRep_ActivateAbilities()
{
	Super::OnRep_ActivateAbilities();

	//  для клиента
	if (!bStartupAbilitiesGiven) {
		bStartupAbilitiesGiven = true;
		AbilitiesGivenDelegate.Broadcast();
	}
}

void UAuraAbilitySystemComponent::MulticastActivatePassiveEffect_Implementation(const FGameplayTag& AbilityTag, bool bActivate)
{
	ActivatePassiveEffect.Broadcast(AbilityTag, bActivate);
}
