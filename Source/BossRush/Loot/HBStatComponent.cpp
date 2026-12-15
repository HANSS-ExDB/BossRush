#include "Loot/HBStatComponent.h"

UHBStatComponent::UHBStatComponent()
{
	// 능력치 계산은 매 프레임 실행할 필요가 없으므로
	// 컴포넌트의 Tick 기능을 비활성화한다.
	PrimaryComponentTick.bCanEverTick = false;
}
