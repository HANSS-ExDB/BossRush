#include "Core/HBHealthComponent.h"
#include "BossRush.h"
#include "Combat/HBHitZoneMultiplierRow.h"
#include "Core/HBGameMode.h"
#include "Core/HBGameRulesDataAsset.h"
#include "Core/HBPlayerController.h"
#include "Engine/DataTable.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Net/UnrealNetwork.h"
#include "UnrealEngine.h"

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
	// 체력은 서버만 바꾼다. 이미 0이면 다시 판정하지 않는다 (다운 중 피격으로 다운이 두 번 되는 것 방지).
	if (!GetOwner() || !GetOwner()->HasAuthority() || CurrentHP <= 0.0f || DamageInfo.BaseDamage <= 0.0f)
	{
		return;
	}

	const float Damage = DamageInfo.BaseDamage * GetHitZoneMultiplier(DamageInfo.HitZone);
	SetHealth(CurrentHP - Damage, MaxHP);

	UE_LOG(LogHBRush, Verbose, TEXT("피해: %s %.1f (%s) → HP %.1f / %.1f"),
		*GetNameSafe(GetOwner()), Damage, *UEnum::GetValueAsString(DamageInfo.HitZone), CurrentHP, MaxHP);

	// 플레이어가 준 피해면 쏜 사람에게 알린다 (히트마커). 최종 부위는 여기서 확정된다.
	// 보스 약점 부위처럼 캐릭터가 아닌 액터는 체력이 0이 돼도 처치가 아니라 파괴다.
	if (AHBPlayerController* Attacker = Cast<AHBPlayerController>(DamageInfo.InstigatorController))
	{
		Attacker->NotifyDamageDealt(DamageInfo.HitZone, CurrentHP <= 0.0f && GetOwner()->IsA<APawn>());
	}

	if (CurrentHP <= 0.0f)
	{
		OnHealthDepleted.Broadcast(DamageInfo);
	}
}

float UHBHealthComponent::GetHitZoneMultiplier(EHBHitZone HitZone) const
{
	const AHBGameMode* HBGameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AHBGameMode>() : nullptr;
	const UHBGameRulesDataAsset* GameRules = HBGameMode ? HBGameMode->GetGameRules() : nullptr;
	const UDataTable* Table = GameRules ? GameRules->HitZoneMultiplierTable.Get() : nullptr;
	if (!Table)
	{
		UE_LOG(LogHBRush, Warning, TEXT("부위 배율 표 없음: 배율 1 (GameRules의 HitZoneMultiplierTable 지정)"));
		return 1.0f;
	}

	// 행 이름 = enum 이름 ("Body", "Head", "Limb", "WeakPoint")
	const FName RowName(*StaticEnum<EHBHitZone>()->GetNameStringByValue(static_cast<int64>(HitZone)));
	const FHBHitZoneMultiplierRow* Row = Table->FindRow<FHBHitZoneMultiplierRow>(RowName, TEXT("HitZoneMultiplier"), false);
	if (!Row)
	{
		UE_LOG(LogHBRush, Warning, TEXT("부위 배율 행 없음: %s, 배율 1 (%s)"), *RowName.ToString(), *Table->GetName());
		return 1.0f;
	}
	return Row->DamageMultiplier;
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
	UE_LOG(LogHBRush, Verbose, TEXT("[%s] HP: %s %.1f / %.1f"), *GetDebugStringForWorld(GetWorld()), *GetNameSafe(GetOwner()), CurrentHP, MaxHP);
	OnHealthChanged.Broadcast(CurrentHP, MaxHP);
}
