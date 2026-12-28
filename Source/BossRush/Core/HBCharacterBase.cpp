#include "Core/HBCharacterBase.h"
#include "Components/SkeletalMeshComponent.h"
#include "Core/HBGameMode.h"
#include "Core/HBHealthComponent.h"
#include "Core/HBPlayerState.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"
#include "Types/HBCombatTypes.h"

#define LOCTEXT_NAMESPACE "HBCharacterBase"

AHBCharacterBase::AHBCharacterBase(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	HealthComponent = CreateDefaultSubobject<UHBHealthComponent>(TEXT("HealthComponent"));

	// 몸끼리는 캡슐로만 막는다. 메시가 보스 캡슐(Enemy)까지 막으면, 팔다리가 캡슐에 파고들 때
	// 보스가 겹침을 풀려고 위로 튕겨 나간다. 새 채널의 기본 반응이 Block이라 직접 꺼야 한다.
	GetMesh()->SetCollisionResponseToChannel(HBCollision::Enemy, ECR_Ignore);

	// 바닥에 그리는 보스 공격 예고(데칼)가 다리에 묻지 않게 한다.
	GetMesh()->bReceivesDecals = false;
}

void AHBCharacterBase::BeginPlay()
{
	Super::BeginPlay();

	// OnHealthDepleted는 서버에서만 방송된다. 누가 0이 됐는지는 인자에 없으므로 주인인 이 액터가 묶는다.
	if (HasAuthority() && HealthComponent)
	{
		HealthComponent->OnHealthDepleted.AddDynamic(this, &AHBCharacterBase::HandleHealthDepleted);
	}
}

void AHBCharacterBase::ApplyDamage(const FHBDamageInfo& DamageInfo)
{
	if (!HasAuthority() || !HealthComponent)
	{
		return;
	}

	if (const AHBPlayerState* HBPlayerState = GetHBPlayerState())
	{
		// 다운·사망한 플레이어는 피해를 받지 않는다 (다운 판정이 두 번 나지 않게).
		if (HBPlayerState->GetLifeState() != EHBPlayerLifeState::Alive)
		{
			return;
		}
		// 소생 중에 맞으면 소생 취소
		if (AHBGameMode* HBGameMode = GetWorld()->GetAuthGameMode<AHBGameMode>())
		{
			HBGameMode->NotifyPlayerDamaged(GetController());
		}
	}

	HealthComponent->ApplyDamage(DamageInfo);
}

void AHBCharacterBase::HandleHealthDepleted(const FHBDamageInfo& LastDamage)
{
	if (!GetHBPlayerState())
	{
		return;
	}
	if (AHBGameMode* HBGameMode = GetWorld()->GetAuthGameMode<AHBGameMode>())
	{
		HBGameMode->HandlePlayerHealthDepleted(GetController());
	}
}

bool AHBCharacterBase::CanInteract(const APawn* Interactor) const
{
	// 나 = 소생 받을 사람, Interactor = 소생하는 사람
	const AHBPlayerState* TargetState = GetHBPlayerState();
	if (!TargetState || TargetState->GetLifeState() != EHBPlayerLifeState::Downed)
	{
		return false;
	}
	if (!Interactor || Interactor == this)
	{
		return false;
	}

	const AHBPlayerState* ReviverState = Interactor->GetPlayerState<AHBPlayerState>();
	return ReviverState && ReviverState->GetLifeState() == EHBPlayerLifeState::Alive;
}

void AHBCharacterBase::Interact(APawn* Interactor)
{
	if (!HasAuthority() || !Interactor)
	{
		return;
	}
	if (AHBGameMode* HBGameMode = GetWorld()->GetAuthGameMode<AHBGameMode>())
	{
		HBGameMode->StartRevive(Interactor->GetController(), GetController());
	}
}

void AHBCharacterBase::StopInteract(APawn* Interactor)
{
	if (!HasAuthority() || !Interactor)
	{
		return;
	}
	if (AHBGameMode* HBGameMode = GetWorld()->GetAuthGameMode<AHBGameMode>())
	{
		HBGameMode->StopRevive(Interactor->GetController(), TEXT("홀드 해제"));
	}
}

FText AHBCharacterBase::GetInteractionText(const APawn* Interactor) const
{
	return LOCTEXT("Revive", "소생");
}

AHBPlayerState* AHBCharacterBase::GetHBPlayerState() const
{
	return GetPlayerState<AHBPlayerState>();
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

#undef LOCTEXT_NAMESPACE
