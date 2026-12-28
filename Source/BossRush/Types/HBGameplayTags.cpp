#include "Types/HBGameplayTags.h"

namespace HBGameplayTags
{
	UE_DEFINE_GAMEPLAY_TAG(State_Player_Downed, "State.Player.Downed");
	UE_DEFINE_GAMEPLAY_TAG(State_Player_Reviving, "State.Player.Reviving");
	UE_DEFINE_GAMEPLAY_TAG(State_Player_FireStance, "State.Player.FireStance");
	UE_DEFINE_GAMEPLAY_TAG(State_Player_Sprinting, "State.Player.Sprinting");
	UE_DEFINE_GAMEPLAY_TAG(State_Player_Aiming, "State.Player.Aiming");
	UE_DEFINE_GAMEPLAY_TAG(State_Player_Reloading, "State.Player.Reloading");

	UE_DEFINE_GAMEPLAY_TAG(State_Boss_Phase2, "State.Boss.Phase2");
	UE_DEFINE_GAMEPLAY_TAG(State_Boss_Attacking, "State.Boss.Attacking");
	UE_DEFINE_GAMEPLAY_TAG(State_Boss_WeakPointExposed, "State.Boss.WeakPointExposed");
	UE_DEFINE_GAMEPLAY_TAG(State_Boss_Invulnerable, "State.Boss.Invulnerable");
	UE_DEFINE_GAMEPLAY_TAG(State_Boss_Staggered, "State.Boss.Staggered");
}
