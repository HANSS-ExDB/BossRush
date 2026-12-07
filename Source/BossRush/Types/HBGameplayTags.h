#pragma once

#include "NativeGameplayTags.h"

/** 상태 태그 (코어 시스템 규칙 5장). 상태를 bool로 늘리지 않고 이 태그로 통일한다. */
namespace HBGameplayTags
{
	// 플레이어
	BOSSRUSH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Player_Downed);
	BOSSRUSH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Player_Reviving);
	BOSSRUSH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Player_Sprinting);
	BOSSRUSH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Player_Aiming);

	// 보스
	BOSSRUSH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Boss_Phase2);
	BOSSRUSH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Boss_Attacking);
	BOSSRUSH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Boss_WeakPointExposed);
	BOSSRUSH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Boss_Invulnerable);

	// 속성 (v0.3)
	BOSSRUSH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Status_Burning);
	BOSSRUSH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Status_Electrified);
}
