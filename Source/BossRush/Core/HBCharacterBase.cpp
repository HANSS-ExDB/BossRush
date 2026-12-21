#include "Core/HBCharacterBase.h"
#include "Core/HBHealthComponent.h"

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
