#pragma once

#include "NativeGameplayTags.h"

/** 상태 태그 (코어 시스템 규칙 5장). 상태를 bool로 늘리지 않고 이 태그로 통일한다. */
namespace HBGameplayTags
{
	// 플레이어
	BOSSRUSH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Player_Downed);
	BOSSRUSH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Player_Reviving);
	BOSSRUSH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Player_FireStance);	// 사격 자세 (사격 키를 뗀 뒤 잠시 유지). Player 파트에서 관리
	BOSSRUSH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Player_Sprinting);
	BOSSRUSH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Player_Aiming);
	BOSSRUSH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Player_Reloading);	// 재장전 중. Combat 파트에서 관리

	// 보스
	BOSSRUSH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Boss_Phase2);
	BOSSRUSH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Boss_Attacking);
	BOSSRUSH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Boss_WeakPointExposed);
	BOSSRUSH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Boss_Invulnerable);
	BOSSRUSH_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(State_Boss_Staggered);	// 그로기 (약점 부위가 파괴된 뒤)
}
