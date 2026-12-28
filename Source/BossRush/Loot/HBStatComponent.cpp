#include "Loot/HBStatComponent.h"
#include "Loot/HBItemDefinition.h"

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

void UHBStatComponent::ClearModifiers()
{
	// 현재 적용 중인 모든 능력치 수정치를 제거한다.
	// 기본 능력치는 유지된다.
	StatModifiers.Reset();
}

bool UHBStatComponent::RemoveModifier(const FHBStatModifier& Modifier)
{
	// 현재 적용 중인 모든 능력치 수정치를 순회한다.
	for (int32 i = 0; i < StatModifiers.Num(); i++)
	{
		// 현재 인덱스에 있는 수정치를 참조한다.
		const FHBStatModifier& CurrentModifier = StatModifiers[i];

		// 능력치 종류, 계산 방식, 수정 수치가 모두 같은지 확인한다.
		if (CurrentModifier.Stat == Modifier.Stat &&
			CurrentModifier.Op == Modifier.Op &&
			CurrentModifier.Value == Modifier.Value)
		{
			// 일치하는 수정치를 배열에서 제거한다.
			StatModifiers.RemoveAt(i);

			// 제거 성공 후 함수를 종료한다.
			return true;
		}
	}

	// 일치하는 수정치를 찾지 못했다면 제거 실패를 반환한다.
	return false;
}

float UHBStatComponent::GetFinalStat(EHBStat Stat) const
{
	// 요청받은 능력치의 기본값을 가져온다.
	const float BaseValue = GetBaseStat(Stat);

	// 덧셈 수정치를 누적하기 위한 변수
	float AddValue = 0.0f;

	// 곱셈 수정치를 누적하기 위한 변수
	float MultiplyValue = 1.0f;

	// 현재 적용 중인 모든 능력치 수정치를 순회한다.
	for (const FHBStatModifier& Modifier : StatModifiers)
	{
		// 요청한 능력치와 다른 종류라면 다음 수정치로 넘어간다.
		if (Modifier.Stat != Stat)
		{
			continue;
		}

		// 계산 방식이 덧셈이라면 수치를 더한다.
		if (Modifier.Op == EHBModifierOp::Add)
		{
			AddValue += Modifier.Value;
		}
		// 계산 방식이 곱셈이라면 배율을 곱한다.
		else if (Modifier.Op == EHBModifierOp::Multiply)
		{
			MultiplyValue *= Modifier.Value;
		}
	}

	// 기본값에 덧셈 수정치를 합산한 후 곱셈 배율을 적용한다.
	return (BaseValue + AddValue) * MultiplyValue;
}

void UHBStatComponent::ApplyItemModifiers(
	const UHBItemDefinition* ItemDefinition)
{
	// 아이템 데이터 에셋 유효성 검사
	if (!IsValid(ItemDefinition))
	{
		UE_LOG(LogTemp, Warning,
			TEXT("ApplyItemModifiers : Invalid ItemDefinition"));

		return;
	}

	// Mod 타입의 아이템만 능력치 수정치를 적용한다.
	if (ItemDefinition->ItemType != EHBItemType::Mod)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("ApplyItemModifiers : Item is not a Mod"));

		return;
	}

	// 모드에 등록된 모든 능력치 수정치를 순회한다.
	for (const FHBStatModifier& Modifier : ItemDefinition->StatModifiers)
	{
		// 기존 수정치 추가 함수 호출
		AddModifier(Modifier);
	}

	// 적용 결과 출력
	UE_LOG(LogTemp, Log,
		TEXT("Apply Mod : %s / Modifier Count : %d"),
		*ItemDefinition->ItemId.ToString(),
		ItemDefinition->StatModifiers.Num());
}


void UHBStatComponent::RemoveItemModifiers(
	const UHBItemDefinition* ItemDefinition)
{
	// 아이템 데이터 에셋 유효성 검사
	if (!IsValid(ItemDefinition))
	{
		UE_LOG(LogTemp, Warning,
			TEXT("RemoveItemModifiers : Invalid ItemDefinition"));

		return;
	}

	// Mod 타입의 아이템만 능력치 수정치를 제거한다.
	if (ItemDefinition->ItemType != EHBItemType::Mod)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("RemoveItemModifiers : Item is not a Mod"));

		return;
	}

	// 실제 제거된 수정치 개수
	int32 RemovedCount = 0;

	// 모드에 등록된 모든 능력치 수정치를 순회한다.
	for (const FHBStatModifier& Modifier : ItemDefinition->StatModifiers)
	{
		// 기존 수정치 제거 함수 호출
		if (RemoveModifier(Modifier))
		{
			RemovedCount++;
		}
	}

	// 제거 결과 출력
	UE_LOG(LogTemp, Log,
		TEXT("Remove Mod : %s / Removed Count : %d"),
		*ItemDefinition->ItemId.ToString(),
		RemovedCount);
}
