#include "Core/HBHealthComponent.h"
#include "Net/UnrealNetwork.h"

UHBHealthComponent::UHBHealthComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UHBHealthComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(UHBHealthComponent, CurrentHP);
	DOREPLIFETIME(UHBHealthComponent, MaxHP);
}

void UHBHealthComponent::ApplyDamage(const FHBDamageInfo& DamageInfo)
{
	// TODO(Core): DT_HitZoneMultiplier 배율 적용, 체력 차감(SetHealth), 0이면 OnHealthDepleted 방송
}

void UHBHealthComponent::SetHealth(float NewCurrentHP, float NewMaxHP)
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}

	MaxHP = FMath::Max(NewMaxHP, 1.0f);
	CurrentHP = FMath::Clamp(NewCurrentHP, 0.0f, MaxHP);
	OnRep_Health();
}

void UHBHealthComponent::OnRep_Health()
{
	OnHealthChanged.Broadcast(CurrentHP, MaxHP);
}
