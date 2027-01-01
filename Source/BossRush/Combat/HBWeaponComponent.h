// HBWeaponComponent.h

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/TimerHandle.h"
#include "Interfaces/HBWeaponHandler.h"
#include "HBWeaponComponent.generated.h"

class AController;
class AHBWeaponActor;
class UHBWeaponDataAsset;
struct FCollisionQueryParams;

/** 한 발을 쐈을 때 모든 머신에서 불린다. 사격 애니메이션, 사운드 같은 연출에 쓴다. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FHBOnWeaponFired);

/** 장착 무기의 탄약이 바뀌었을 때 모든 머신에서 불린다. HUD 표시에 쓴다. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FHBOnAmmoChanged, int32, CurrentAmmo, int32, ReserveAmmo);

/**
 * 장착한 무기의 사격을 처리하는 컴포넌트.
 * - 무기 수치는 장착한 AHBWeaponActor의 UHBWeaponDataAsset에서 읽는다.
 * - 클라이언트는 발사 버튼을 누르고 뗀 것만 알리고, 연사 간격과 트레이스, 피격 판정은 서버에서만 처리한다.
 * - 피해 대상은 항상 총구 기준 트레이스로 확정한다. 카메라 트레이스는 조준점을 찾는 데만 쓴다.
 * - 부위 배율은 적용하지 않는다. 피격 부위만 판정해 전달하고, 배율은 대상 HealthComponent가 처리한다.
 * - 서버는 DataAsset의 FireRate(RPM)로 최소 발사 간격을 검사한다.
 *
 * 현재 범위: 단발과 연사, 탄약, 재장전, 반동 값 계산과 전달. 탄퍼짐, 펠릿은 포함하지 않는다.
 * 반동으로 카메라를 움직이고 되돌리는 것은 Player가 맡는다.
 */
UCLASS(ClassGroup = (Combat), meta = (BlueprintSpawnableComponent))
class BOSSRUSH_API UHBWeaponComponent : public UActorComponent, public IHBWeaponHandler
{
	GENERATED_BODY()

public:
	UHBWeaponComponent();

	// 액터나 컴포넌트의 변수를 네트워크로 복제할 때, 어떤 변수를 복제할지 등록하는 함수예요
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	
	 // 장착 무기를 설정한다. 서버에서만 설정되며, 값은 클라이언트로 복제된다.
	 // nullptr을 넣으면 장착 해제로 처리한다.
	 // 새 무기는 캐릭터 손 소켓에 붙이고, 이전 무기는 숨긴다.
	UFUNCTION(BlueprintCallable, Category = "Weapon")
	void SetEquippedWeapon(AHBWeaponActor* InWeaponActor);

	// 현재 장착한 무기 액터를 반환한다. 없으면 nullptr.
	AHBWeaponActor* GetEquippedWeapon() const;

	
	 // 한 발 사격을 요청한다. 로컬 플레이어의 입력 처리 쪽에서 호출한다.
	 // 클라이언트에서 호출하면 Server RPC로 서버에 전달되고,
	 // 리슨 서버 호스트에서 호출하면 서버에서 바로 실행된다.
	UFUNCTION(BlueprintCallable, Category = "Weapon")
	void RequestFireSingleShot();

	/** IHBWeaponHandler. 연사 무기는 StopFire를 부를 때까지 계속 쏘고, 단발 무기는 한 발만 쏜다. */
	virtual void StartFire() override;

	/** IHBWeaponHandler. 연사를 멈춘다. 단발 무기에서는 아무 영향이 없다. */
	virtual void StopFire() override;

	/**
	 * IHBWeaponHandler. 재장전을 요청한다. 탄창이 가득 찼거나 예비 탄약이 없으면 시작하지 않는다.
	 * 재장전하는 동안 서버가 State.Player.Reloading 태그를 켜 둔다. 재장전 동작은 Player가 태그를 보고 재생한다.
	 */
	virtual void Reload() override;

	/** IHBWeaponHandler. 소유 캐릭터의 State.Player.Reloading 태그를 읽는다. 별도 bool로 저장하지 않는다. */
	virtual bool IsReloading() const override;

	/**
	 * 지금 쏘면 적용되는 탄퍼짐(도). 조준 방향에서 벗어날 수 있는 최대 각도다. 장착한 무기가 없으면 0이다.
	 * 이동 중이면 MovingSpreadMultiplier, 조준 중이면 ADSSpreadMultiplier를 곱한다. HUD 조준선에도 쓸 수 있다.
	 */
	UFUNCTION(BlueprintPure, Category = "Weapon")
	float GetCurrentSpreadAngle() const;

	/**
	 * 한 발을 쐈을 때 호스트와 모든 클라이언트에서 불린다. 연출용이며 피해 판정에는 쓰지 않는다.
	 * 빗나가거나 총구가 벽에 막혀 총알이 나가지 않은 경우에도 불린다.
	 */
	UPROPERTY(BlueprintAssignable, Category = "Weapon")
	FHBOnWeaponFired OnWeaponFired;

	/** 장착 무기의 탄약이 바뀌거나 무기를 바꿨을 때 불린다. 장착한 무기가 없으면 0, 0을 보낸다. */
	UPROPERTY(BlueprintAssignable, Category = "Weapon")
	FHBOnAmmoChanged OnAmmoChanged;

protected:
	/** 컴포넌트가 사라질 때 연사 타이머를 정리한다. */
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// 서버가 확정한 발사를 호스트와 모든 클라이언트에 알린다.
	// 연사 중 자주 호출되고 한 번 유실되어도 연출만 빠지므로 Unreliable로 보낸다.
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastWeaponFired();

	
	 // 클라이언트의 한 발 사격 요청을 서버로 전달한다.
	 // 클라이언트가 계산한 조준점, 피격 대상, 피격 부위는 보내지 않는다.
	 // 서버가 자신이 가진 정보로 다시 판정하고, 발사 간격도 서버에서 검사한다.
	UFUNCTION(Server, Reliable)
	void ServerFireSingleShot();

	// 발사 버튼을 누른 것과 뗀 것을 서버에 알린다. 연사 간격은 서버 타이머가 관리한다.
	UFUNCTION(Server, Reliable)
	void ServerStartFire();

	UFUNCTION(Server, Reliable)
	void ServerStopFire();

	UFUNCTION(Server, Reliable)
	void ServerReload();

	// 서버가 계산한 반동을 쏜 플레이어의 화면에만 전달한다. 단위는 도이며 Pitch 양수는 위, Yaw 양수는 오른쪽이다.
	// 화면 연출용이라 한 번 유실되어도 문제가 없으므로 Unreliable로 보낸다.
	UFUNCTION(Client, Unreliable)
	void ClientApplyRecoil(float Pitch, float Yaw, float RecoverySpeed);

	// 현재 장착한 무기. 서버에서 설정하고 클라이언트로 복제한다.
	UPROPERTY(ReplicatedUsing = OnRep_EquippedWeapon, VisibleInstanceOnly, BlueprintReadOnly, Category = "Weapon")
	TObjectPtr<AHBWeaponActor> EquippedWeapon;

	UFUNCTION()
	void OnRep_EquippedWeapon();

	// 무기를 붙일 캐릭터 메시의 소켓 이름. 소켓은 Player 파트의 스켈레톤에 있다.
	UPROPERTY(EditDefaultsOnly, Category = "Weapon")
	FName WeaponSocketName = TEXT("WeaponSocket_R");

	// true이면 서버 트레이스를 디버그 라인으로 표시한다. 테스트용. 
	UPROPERTY(EditAnywhere, Category = "Weapon|Debug")
	bool bDrawDebugTraces = false;

	// 디버그 라인 표시 시간(초).
	UPROPERTY(EditAnywhere, Category = "Weapon|Debug", meta = (ClampMin = "0.0", EditCondition = "bDrawDebugTraces"))
	float DebugDrawDuration = 2.0f;

private:
	// 서버에서 실제 한 발을 판정하고 피해를 전달한다.
	void PerformServerSingleShot();

	// 서버 전용. 총구에서 펠릿 하나를 쏴 맞은 대상에게 피해를 전달한다. 피해를 줬으면 true를 반환한다.
	bool FirePellet(const UHBWeaponDataAsset& WeaponData, const FVector& MuzzleLocation, const FVector& Direction, float TraceLength, const FCollisionQueryParams& TraceParams);

	// 서버 전용. 무기 데이터로 한 발의 반동을 계산해 쏜 플레이어에게 보낸다.
	void SendRecoil(const UHBWeaponDataAsset& WeaponData);

	// 서버 전용. 연사 무기면 다음 발사를 예약한다.
	void ScheduleNextAutomaticShot();

	// 서버 전용. 예약한 시간이 되면 한 발 쏘고 다음 발사를 예약한다.
	void HandleAutomaticFire();

	// 예약된 연사를 취소한다.
	void StopAutomaticFire();

	 // Owner를 조종하는 컨트롤러의 시점(위치, 방향)을 얻는다.
	 // 서버에서 얻는 값은 서버가 알고 있는 카메라 정보이며,
	 // 원격 클라이언트의 실제 숄더 카메라 위치(카메라 붐 충돌 등)와 다를 수 있다.
	bool TryGetAimViewPoint(FVector& OutViewLocation, FRotator& OutViewRotation) const;


	 // Owner 위치에서 총구까지 막힌 곳이 없는지 확인한다.
	 // 총구가 벽 안이나 벽 너머로 파고든 상태에서 총구 트레이스를 하지 않기 위해 사용한다.
	bool IsMuzzlePathClear(const FVector& InMuzzleLocation, const FCollisionQueryParams& InParams) const;

	// Owner와 장착 무기를 무시하고 피지컬 머티리얼을 반환하는 트레이스 설정을 만든다.
	void BuildWeaponTraceParams(FCollisionQueryParams& OutParams) const;

	// 서버 전용. 장착 무기를 소유 캐릭터의 손 소켓에 붙인다. 붙은 상태는 엔진이 클라이언트로 복제한다.
	void AttachEquippedWeapon();

	// 소유 캐릭터가 다운 상태인지 확인한다. 다운된 동안에는 쏠 수 없다.
	bool IsOwnerDowned() const;

	// 서버 전용. 소유 캐릭터의 최종 ReloadSpeed를 읽는다. 능력치 컴포넌트가 없거나 값이 잘못됐으면 기본값 1.0이다.
	float GetFinalReloadSpeed() const;

	// 서버 전용. 재장전을 확인하는 타이머가 부른다. 다운되면 취소하고, 시간이 다 되면 탄창을 채운다.
	void UpdateReload();

	// 서버 전용. 재장전을 끝내고 태그를 끈다. 탄약은 건드리지 않는다.
	void StopReload();

	// 장착 무기의 탄약 변화를 받도록 연결한다. 이전 무기의 연결은 끊는다.
	void ObserveEquippedWeaponAmmo();

	// 현재 탄약을 OnAmmoChanged로 알린다.
	void HandleWeaponAmmoChanged();

	// Owner에서 컨트롤러를 안전하게 가져온다.
	AController* GetOwnerController() const;

	// 1차 조준 트레이스 거리(cm).
	static constexpr float AimTraceDistance = 10000.0f;

	// 서버에서 다음 발사를 허용하는 월드 시간(초). 서버에서만 갱신한다.
	double NextAllowedFireTime = 0.0;

	// 연사의 다음 발사를 예약하는 타이머. 서버에서만 사용한다.
	FTimerHandle AutomaticFireTimerHandle;

	// 재장전을 확인하는 타이머와 재장전이 끝나는 월드 시간(초). 서버에서만 사용한다.
	FTimerHandle ReloadTimerHandle;
	double ReloadEndTime = 0.0;

	// 탄약 변화를 받고 있는 무기
	TWeakObjectPtr<AHBWeaponActor> ObservedWeapon;
};
