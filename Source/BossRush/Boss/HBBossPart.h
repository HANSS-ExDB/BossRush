#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interfaces/HBDamageable.h"
#include "HBBossPart.generated.h"

class AHBBossCharacter;
class UHBHealthComponent;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;
struct FHBBossPartConfig;

/** 약점 부위 상태. 서버가 바꾸고 복제한다. */
UENUM(BlueprintType)
enum class EHBBossPartState : uint8
{
	Closed,		// 닫힘. 맞으면 보스 몸통(Body)으로 처리하고 부위 체력은 줄지 않는다
	Exposed,	// 열림. 약점 배율(WeakPoint)로 보스와 부위가 함께 피해를 받는다
	Broken		// 파괴됨. 떨어져 나가고 다시 맞지 않는다
};

/**
 * 보스 몸에 붙는 파괴 가능한 약점 부위. 서버의 AHBBossCharacter가 BossData->Parts를 보고 스폰해 본에 붙인다.
 * 무기는 "맞은 액터"의 IHBDamageable만 부르므로, 부위를 따로 액터로 두면 무기 코드 없이 어느 부위가 맞았는지 알 수 있다.
 */
UCLASS()
class BOSSRUSH_API AHBBossPart : public AActor, public IHBDamageable
{
	GENERATED_BODY()

public:
	AHBBossPart();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** 서버 전용. 스폰 직후 보스가 부른다. */
	void InitializePart(const FHBBossPartConfig& Config);

	/** 서버 전용. 파괴된 부위에는 아무 일도 안 한다. */
	void SetExposed(bool bExposed);

	/** 열림: 약점 피해를 보스와 부위에. 닫힘: 보스에 몸통 피해만 */
	virtual void ApplyDamage(const FHBDamageInfo& DamageInfo) override;

	UFUNCTION(BlueprintPure, Category = "Boss|Part")
	FName GetPartId() const { return PartId; }

	UFUNCTION(BlueprintPure, Category = "Boss|Part")
	EHBBossPartState GetPartState() const { return PartState; }

	UFUNCTION(BlueprintPure, Category = "Boss|Part")
	bool IsBroken() const { return PartState == EHBBossPartState::Broken; }

	/** 부위가 붙은 보스 (Owner) */
	UFUNCTION(BlueprintPure, Category = "Boss|Part")
	AHBBossCharacter* GetBoss() const;

	UHBHealthComponent* GetHealthComponent() const { return HealthComponent; }

protected:
	virtual void BeginPlay() override;

	/** 이펙트·소리용 (모든 머신) */
	UFUNCTION(BlueprintImplementableEvent, Category = "Boss|Part")
	void OnPartStateChanged(EHBBossPartState NewState);

	/** 서버 전용. 부위 체력 0 */
	UFUNCTION()
	void HandlePartDepleted(const FHBDamageInfo& LastDamage);

	UFUNCTION()
	void OnRep_PartState();

	void SetPartState(EHBBossPartState NewState);

	/** 상태에 맞는 색. 파괴되면 메시를 떼어 떨어뜨린다. */
	void RefreshVisual();
	void HideMesh();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> SceneRoot;

	/** 총알이 맞는 메시. 크기는 부위 설정의 RelativeTransform으로 조절 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> Mesh;

	/** 파괴된 자리에 남는 메시 (그을린 잔해). 메시를 지정하지 않으면 아무것도 안 보인다 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> BrokenMesh;

	/** 부위 체력 (보스 체력과 별개) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UHBHealthComponent> HealthComponent;

	/** 메시 머티리얼의 색 파라미터 이름 */
	UPROPERTY(EditDefaultsOnly, Category = "Boss|Part")
	FName ColorParameterName = TEXT("Color");

	UPROPERTY(EditDefaultsOnly, Category = "Boss|Part")
	FLinearColor ClosedColor = FLinearColor(0.03f, 0.03f, 0.04f);

	UPROPERTY(EditDefaultsOnly, Category = "Boss|Part")
	FLinearColor ExposedColor = FLinearColor(1.0f, 0.25f, 0.0f);

	/** 파괴된 뒤 떨어진 메시가 남아 있는 시간 (초) */
	UPROPERTY(EditDefaultsOnly, Category = "Boss|Part", meta = (ClampMin = "0.1"))
	float DebrisLifeTime = 5.0f;

	UPROPERTY(Replicated, VisibleInstanceOnly, Category = "Boss|Part")
	FName PartId;

	UPROPERTY(ReplicatedUsing = OnRep_PartState, VisibleInstanceOnly, Category = "Boss|Part")
	EHBBossPartState PartState = EHBBossPartState::Closed;

private:
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> DynamicMaterial;
};
