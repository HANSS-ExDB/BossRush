#include "Loot/HBStatComponent.h"

UHBStatComponent::UHBStatComponent()
{
	// 능력치 계산은 매 프레임 실행할 필요가 없으므로
	// 컴포넌트의 Tick 기능을 비활성화한다.
	PrimaryComponentTick.bCanEverTick = false;
}

void UHBStatComponent::SetBaseStat(EHBStat Stat, float Value)
{
	// 능력치 종류를 Key로 사용하여 기본값을 저장한다.
	// 동일한 Key가 존재하면 기존 값을 새로운 값으로 변경한다.
	BaseStats.Add(Stat, Value);
}

float UHBStatComponent::GetBaseStat(EHBStat Stat) const
{
	// 전달받은 능력치 종류가 BaseStats에 존재하는지 확인한다.
	const float* FoundValue = BaseStats.Find(Stat);

	// 능력치가 존재한다면 저장된 값을 반환한다.
	if (FoundValue != nullptr)
	{
		return *FoundValue;
	}

	// 재장전 속도는 배율이므로 미등록 상태에서는 1.0을 반환한다.
	if (Stat == EHBStat::ReloadSpeed)
	{
		return 1.0f;
	}

	// 그 외 등록되지 않은 능력치는 0을 반환한다.
	return 0.0f;
}

void UHBStatComponent::AddModifier(const FHBStatModifier& Modifier)
{
	// 전달받은 능력치 수정치를 배열에 추가한다.
	// 원본 수정치의 데이터를 복사하여 배열에 저장한다.
	StatModifiers.Add(Modifier);
}
