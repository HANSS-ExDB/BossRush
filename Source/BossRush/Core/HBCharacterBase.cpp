#include "Core/HBCharacterBase.h"
#include "Core/HBHealthComponent.h"
#include "Net/UnrealNetwork.h"

AHBCharacterBase::AHBCharacterBase(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	HealthComponent = CreateDefaultSubobject<UHBHealthComponent>(TEXT("HealthComponent"));
}

void AHBCharacterBase::ApplyDamage(const FHBDamageInfo& DamageInfo)
{
	if (HasAuthority() && HealthComponent)
	{
		HealthComponent->ApplyDamage(DamageInfo);
	}
}

void AHBCharacterBase::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AHBCharacterBase, StateTags);
}

void AHBCharacterBase::SetStateTag(FGameplayTag Tag, bool bEnabled)
{
	if (!Tag.IsValid() || HasStateTag(Tag) == bEnabled)
	{
		return;
	}

	if (bEnabled)
	{
		StateTags.AddTag(Tag);
	}
	else
	{
		StateTags.RemoveTag(Tag);
	}

	OnStateTagChanged(Tag, bEnabled);
}

// 클라이언트에서 StateTags가 복제되어 바뀐 뒤 불린다 (서버에서는 불리지 않는다. 서버는 SetStateTag에서 직접 알린다).
// 이미 새 값이 들어와 있으므로, 이전 값과 비교해 켜지거나 꺼진 태그마다 OnStateTagChanged를 부른다.
void AHBCharacterBase::OnRep_StateTags(const FGameplayTagContainer& OldStateTags)
{
	for (const FGameplayTag& Tag : StateTags)
	{
		if (!OldStateTags.HasTagExact(Tag))
		{
			OnStateTagChanged(Tag, true);
		}
	}

	for (const FGameplayTag& Tag : OldStateTags)
	{
		if (!StateTags.HasTagExact(Tag))
		{
			OnStateTagChanged(Tag, false);
		}
	}
}
