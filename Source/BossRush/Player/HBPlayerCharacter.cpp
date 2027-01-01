// Fill out your copyright notice in the Description page of Project Settings.


#include "Player/HBPlayerCharacter.h"

#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Core/HBGameRulesDataAsset.h"
#include "Core/HBGameState.h"
#include "Core/HBHealthComponent.h"
#include "Core/HBPlayerController.h"
#include "Engine/LocalPlayer.h"
#include "Engine/OverlapResult.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputActionValue.h"
#include "Interfaces/HBInteractable.h"
#include "Interfaces/HBWeaponHandler.h"
#include "Player/HBPlayerAnimInstance.h"
#include "Player/HBPlayerInputConfig.h"
#include "Player/HBPlayerStatsDataAsset.h"
#include "DrawDebugHelpers.h"
#include "HAL/IConsoleManager.h"
#include "Player/HBPlayerMovementComponent.h"
#include "Types/HBGameplayTags.h"
#include "Types/HBCombatTypes.h"
#include "TimerManager.h"

DEFINE_LOG_CATEGORY_STATIC(LogHBPlayer, Log, All);

// 상호작용 대상을 다시 찾는 간격 (초)
static constexpr float InteractSearchInterval = 0.1f;

// 무기가 붙는 손 소켓. UHBWeaponComponent의 WeaponSocketName과 같아야 한다.
static const FName HeldWeaponSocketName(TEXT("WeaponSocket_R"));

// Player 파트가 AimPoint를 테스트 하기 위한 Debug 코드
// PIE -> `(콘솔창) -> hb.Player.DrawAimPoint 1 (On) / 0 (Off)
#if ENABLE_DRAW_DEBUG
static TAutoConsoleVariable<bool> CVarDrawAimPoint(
	TEXT("hb.Player.DrawAimPoint"),
	false,
	TEXT("본인 캐릭터의 조준점을 구로 표시한다."));

static TAutoConsoleVariable<bool> CVarDrawInteractTarget(
	TEXT("hb.Player.DrawInteractTarget"),
	false,
	TEXT("본인 캐릭터의 상호작용 대상과 안내 문구를 표시한다."));

static TAutoConsoleVariable<bool> CVarLogCamera(
	TEXT("hb.Player.LogCamera"),
	false,
	TEXT("본인 캐릭터의 스프링암 길이, 소켓 오프셋, FOV를 화면과 로그에 표시한다."));
#endif

#if !UE_BUILD_SHIPPING
// 무기 없이 반동을 확인하는 명령. 예) hb.Player.AddRecoil 1.2 0.3 8 (Pitch, Yaw, RecoverySpeed)
static FAutoConsoleCommandWithWorldAndArgs CmdAddRecoil(
	TEXT("hb.Player.AddRecoil"),
	TEXT("본인 캐릭터에 반동 한 발을 더한다. 인자: Pitch Yaw RecoverySpeed"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		const APlayerController* PlayerController = World ? World->GetFirstPlayerController() : nullptr;
		if (AHBPlayerCharacter* Character = PlayerController ? Cast<AHBPlayerCharacter>(PlayerController->GetPawn()) : nullptr)
		{
			const float Pitch = Args.IsValidIndex(0) ? FCString::Atof(*Args[0]) : 1.2f;
			const float Yaw = Args.IsValidIndex(1) ? FCString::Atof(*Args[1]) : 0.0f;
			const float RecoverySpeed = Args.IsValidIndex(2) ? FCString::Atof(*Args[2]) : 8.0f;
			Character->AddRecoil(Pitch, Yaw, RecoverySpeed);
		}
	}));

// 상태 태그의 반응만 확인하는 명령. 서버(호스트) 창에서만 동작하고, 모든 플레이어 캐릭터에 적용한다.
// 태그만 바꾸므로 Combat의 재장전, Core의 다운 판정(LifeState, 출혈)은 움직이지 않는다.
// 예) hb.Player.SetDowned 1 (켜기) / 0 (끄기)
static void SetStateTagOnAllPlayers(const TArray<FString>& Args, UWorld* World, const FGameplayTag& Tag)
{
	if (!World || World->GetNetMode() == NM_Client)
	{
		UE_LOG(LogHBPlayer, Warning, TEXT("상태 태그 명령은 서버(호스트) 창에서 입력하세요. (%s)"), *Tag.ToString());
		return;
	}

	const bool bEnabled = Args.IsValidIndex(0) && FCString::Atoi(*Args[0]) != 0;
	for (TActorIterator<AHBPlayerCharacter> It(World); It; ++It)
	{
		It->SetStateTag(Tag, bEnabled);
	}
}

static FAutoConsoleCommandWithWorldAndArgs CmdSetReloading(
	TEXT("hb.Player.SetReloading"),
	TEXT("모든 플레이어 캐릭터의 재장전 태그를 켜거나 끈다 (서버 전용). 인자: 1 또는 0"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		SetStateTagOnAllPlayers(Args, World, HBGameplayTags::State_Player_Reloading);
	}));

static FAutoConsoleCommandWithWorldAndArgs CmdSetDowned(
	TEXT("hb.Player.SetDowned"),
	TEXT("모든 플레이어 캐릭터의 다운 태그를 켜거나 끈다 (서버 전용). 인자: 1 또는 0"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		SetStateTagOnAllPlayers(Args, World, HBGameplayTags::State_Player_Downed);
	}));

static FAutoConsoleCommandWithWorldAndArgs CmdSetReviving(
	TEXT("hb.Player.SetReviving"),
	TEXT("모든 플레이어 캐릭터의 소생 중 태그를 켜거나 끈다 (서버 전용). 인자: 1 또는 0"),
	FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
	{
		SetStateTagOnAllPlayers(Args, World, HBGameplayTags::State_Player_Reviving);
	}));
#endif

AHBPlayerCharacter::AHBPlayerCharacter(const FObjectInitializer& ObjectInitializer)
	// 기본 이동 컴포넌트 대신 조준 이동(속도 배율, 이동 플래그)을 아는 UHBPlayerMovementComponent를 만든다.
	: Super(ObjectInitializer.SetDefaultSubobjectClass<UHBPlayerMovementComponent>(ACharacter::CharacterMovementComponentName))
{
	// Tick 함수를 만들었으니 이제부터는 Tick을 사용한다.
	PrimaryActorTick.bCanEverTick = true;
	// 다만, 캐릭터 생성 시 바로 Tick을 사용하지는 않는다. Tick 낭비 방지.
	// Tick을 사용하고 싶으면 SetActorTickEnabled(true)를 호출
	PrimaryActorTick.bStartWithTickEnabled = false;

	GetCapsuleComponent()->InitCapsuleSize(42.0f, 96.0f);

	// 동료가 카메라와 캐릭터 사이를 지나가도 카메라가 앞으로 튀지 않게 한다.
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	GetMesh()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);

	// 캐릭터 회전은 컨트롤러를 따라가지 않는다. 카메라만 회전한다.
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->bOrientRotationToMovement = true;					// 캐릭터는 이동방향을 따라 회전한다.
	Movement->RotationRate = FRotator(0.0f, 540.0f, 0.0f);		// 캐릭터 회전 속도

	SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
	SpringArm->SetupAttachment(GetRootComponent());
	SpringArm->bUsePawnControlRotation = true;					// 스프링암은 컨트롤러 회전을 따른다.

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(SpringArm, USpringArmComponent::SocketName);		// 스프링암 끝에 카메라를 붙인다.
	FollowCamera->bUsePawnControlRotation = false;				// 카메라는 컨트롤러 회전을 따르지 않는다. -> 스프링암만 회전.
}

void AHBPlayerCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	UpdateCamera(DeltaSeconds);
	UpdateRecoil(DeltaSeconds);

#if ENABLE_DRAW_DEBUG
	if (CVarDrawAimPoint.GetValueOnGameThread())
	{
		DrawDebugSphere(GetWorld(), GetAimPoint(), 8.0f, 12, FColor::Red);
	}
	if (CVarDrawInteractTarget.GetValueOnGameThread())
	{
		AActor* Target = GetInteractTarget();
		if (const IHBInteractable* Interactable = Cast<IHBInteractable>(Target))
		{
			DrawDebugSphere(GetWorld(), Target->GetActorLocation(), 40.0f, 12, FColor::Green);
			const FString Text = FString::Printf(TEXT("[%s] %s"), *GetInteractKey().GetDisplayName().ToString(), *Interactable->GetInteractionText(this).ToString());
			DrawDebugString(GetWorld(), Target->GetActorLocation(), Text, nullptr, FColor::Green, 0.0f);
		}
	}
#endif
}

void AHBPlayerCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (!PlayerStats)
	{
		UE_LOG(LogHBPlayer, Error, TEXT("%s: PlayerStats가 지정되지 않았습니다. BP_HBPlayerCharacter에서 DA_Player_Default를 지정하세요."), *GetName());
		return;
	}

	ApplyPlayerStats();

	// 체력은 서버에서만 관리. SetHealth가 OnRep을 직접 불러 화면 갱신
	if (HasAuthority() && HealthComponent)
	{
		HealthComponent->SetHealth(PlayerStats->MaxHP, PlayerStats->MaxHP);		// 체력 초기화
	}
}

void AHBPlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!Input || !InputConfig)
	{
		UE_LOG(LogHBPlayer, Error, TEXT("%s: EnhancedInputComponent 또는 InputConfig가 존재하지 않습니다."), *GetName());
		return;
	}

	/** InputConfig에 지정된 액션을 바인딩한다. **/
	// 이동
	if (InputConfig->MoveAction)
	{
		Input->BindAction(InputConfig->MoveAction, ETriggerEvent::Triggered, this, &ThisClass::Input_Move);
	}

	// 시점 회전
	if (InputConfig->LookAction)
	{
		Input->BindAction(InputConfig->LookAction, ETriggerEvent::Triggered, this, &ThisClass::Input_Look);
	}

	// 점프
	if (InputConfig->JumpAction)
	{
		Input->BindAction(InputConfig->JumpAction, ETriggerEvent::Started, this, &ThisClass::Input_JumpStarted);
		Input->BindAction(InputConfig->JumpAction, ETriggerEvent::Completed, this, &ThisClass::Input_JumpCompleted);
		Input->BindAction(InputConfig->JumpAction, ETriggerEvent::Canceled, this, &ThisClass::Input_JumpCompleted);
	}

	// 질주 (누르고 있는 동안)
	if (InputConfig->SprintAction)
	{
		Input->BindAction(InputConfig->SprintAction, ETriggerEvent::Started, this, &ThisClass::Input_SprintStarted);
		Input->BindAction(InputConfig->SprintAction, ETriggerEvent::Completed, this, &ThisClass::Input_SprintCompleted);
		Input->BindAction(InputConfig->SprintAction, ETriggerEvent::Canceled, this, &ThisClass::Input_SprintCompleted);
	}

	// 조준 (누르고 있는 동안)
	if (InputConfig->AimAction)
	{
		Input->BindAction(InputConfig->AimAction, ETriggerEvent::Started, this, &ThisClass::Input_AimStarted);
		Input->BindAction(InputConfig->AimAction, ETriggerEvent::Completed, this, &ThisClass::Input_AimCompleted);
		Input->BindAction(InputConfig->AimAction, ETriggerEvent::Canceled, this, &ThisClass::Input_AimCompleted);
	}

	// 사격 (누르고 있는 동안)
	if (InputConfig->FireAction)
	{
		Input->BindAction(InputConfig->FireAction, ETriggerEvent::Started, this, &ThisClass::Input_FireStarted);
		Input->BindAction(InputConfig->FireAction, ETriggerEvent::Completed, this, &ThisClass::Input_FireCompleted);
		Input->BindAction(InputConfig->FireAction, ETriggerEvent::Canceled, this, &ThisClass::Input_FireCompleted);
	}

	// 재장전
	if (InputConfig->ReloadAction)
	{
		Input->BindAction(InputConfig->ReloadAction, ETriggerEvent::Started, this, &ThisClass::Input_ReloadStarted);
	}

	// 상호작용 (소생은 누르고 있는 동안, 보상 상자는 누를 때 한 번). 키는 IMC_Default에서만 정한다.
	if (InputConfig->InteractAction)
	{
		Input->BindAction(InputConfig->InteractAction, ETriggerEvent::Started, this, &ThisClass::Input_InteractStarted);
		Input->BindAction(InputConfig->InteractAction, ETriggerEvent::Completed, this, &ThisClass::Input_InteractCompleted);
		Input->BindAction(InputConfig->InteractAction, ETriggerEvent::Canceled, this, &ThisClass::Input_InteractCompleted);
	}
}

void AHBPlayerCharacter::PawnClientRestart()
{
	Super::PawnClientRestart();

	// 카메라 보간은 본인 화면에서만 적용 -> Tick을 본인 화면에서만 활성화
	SetActorTickEnabled(true);
	ResetRecoil();

	// 조준·사격·질주 키를 누른 채로 다시 빙의되면 해제 입력이 오지 않을 수 있기 때문에 풀고 시작
	StopSprint();
	SetAiming(false);
	EndFireStance();

	// 다시 호출되면 같은 핸들의 타이머가 새로 시작되므로 겹치지 않는다. 캐릭터가 제거되면 타이머도 멈춘다.
	GetWorldTimerManager().SetTimer(InteractSearchTimerHandle, this, &ThisClass::UpdateInteractTarget, InteractSearchInterval, true);

	if (!InputConfig || !InputConfig->DefaultMappingContext)
	{
		UE_LOG(LogHBPlayer, Error, TEXT("%s: InputConfig 또는 DefaultMappingContext가 존재하지 않습니다."), *GetName());
		return;
	}

	// Pawn을 Client가 소유(Possess)한 뒤, MappingContext 추가
	if (const APlayerController* PlayerController = Cast<APlayerController>(GetController()))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
		{
			// 다시 호출되어도 중복 추가되지 않게 제거 후 추가한다.
			Subsystem->RemoveMappingContext(InputConfig->DefaultMappingContext);
			Subsystem->AddMappingContext(InputConfig->DefaultMappingContext, 0);
		}
	}
}

bool AHBPlayerCharacter::IsAiming() const
{
	// 본인 화면은 본인 입력이 기준이다. 서버에서 돌아오는 태그는 지연만큼 늦은 값일 수 있다.
	if (IsLocallyControlled())
	{
		if (const UHBPlayerMovementComponent* Movement = Cast<UHBPlayerMovementComponent>(GetCharacterMovement()))
		{
			return Movement->WantsToAim();
		}
	}

	// 서버(원격 플레이어)와 다른 사람 화면은 서버가 정한 태그가 기준이다.
	return HasStateTag(HBGameplayTags::State_Player_Aiming);
}

bool AHBPlayerCharacter::IsInFireStance() const
{
	// IsAiming과 같은 이유로 본인 화면은 본인 입력이 기준이다.
	if (IsLocallyControlled())
	{
		if (const UHBPlayerMovementComponent* Movement = Cast<UHBPlayerMovementComponent>(GetCharacterMovement()))
		{
			return Movement->WantsFireStance();
		}
	}

	return HasStateTag(HBGameplayTags::State_Player_FireStance);
}

bool AHBPlayerCharacter::IsSprinting() const
{
	// IsAiming과 같은 이유로 본인 화면은 본인 입력이 기준이다.
	if (IsLocallyControlled())
	{
		if (const UHBPlayerMovementComponent* Movement = Cast<UHBPlayerMovementComponent>(GetCharacterMovement()))
		{
			return Movement->WantsToSprint();
		}
	}

	return HasStateTag(HBGameplayTags::State_Player_Sprinting);
}

bool AHBPlayerCharacter::IsDowned() const
{
	return HasStateTag(HBGameplayTags::State_Player_Downed);
}

bool AHBPlayerCharacter::IsReviving() const
{
	return HasStateTag(HBGameplayTags::State_Player_Reviving);
}

void AHBPlayerCharacter::OnStateTagChanged(FGameplayTag Tag, bool bEnabled)
{
	Super::OnStateTagChanged(Tag, bEnabled);

	if (Tag == HBGameplayTags::State_Player_Aiming)
	{
		// 본인 클라이언트는 조준 화면을 본인 입력으로 이미 바꿨다 (SetAiming). 서버에서 온 값은 무시한다 (예전 COND_SkipOwner 역할).
		// 예) 조준 키를 빠르게 눌렀다 떼면 서버의 "켜짐"이 뒤늦게 와도 조준이 다시 켜지지 않는다.
		if (IsLocallyControlled() && !HasAuthority())
		{
			return;
		}

		ApplyAimState(bEnabled);
	}
	else if (Tag == HBGameplayTags::State_Player_FireStance)
	{
		// 조준과 같은 이유로 본인 클라이언트는 서버에서 온 값을 무시한다 (SetFireStance에서 이미 바꿨다).
		if (IsLocallyControlled() && !HasAuthority())
		{
			return;
		}

		UpdateFacingMode();
	}
	else if (Tag == HBGameplayTags::State_Player_Reloading)
	{
		// 재장전은 본인 화면도 서버 값을 따른다. 재장전을 시작할 수 있는지는 서버가 정하기 때문이다.
		HandleReloadingChanged(bEnabled);
	}
	else if (Tag == HBGameplayTags::State_Player_Downed || Tag == HBGameplayTags::State_Player_Reviving)
	{
		// 재장전처럼 본인 화면도 서버 값을 따른다. 다운과 소생은 서버(GameMode)가 정하기 때문이다.
		// 막혀 있던 행동은 꺼질 때 되살리지 않는다. 키를 다시 누르면 시작된다.
		if (bEnabled)
		{
			StopAllActions();
		}

		if (Tag == HBGameplayTags::State_Player_Reviving)
		{
			SetHeldWeaponVisible(!bEnabled);
		}
	}
}

void AHBPlayerCharacter::ApplyAimState(bool bAiming)
{
	UpdateFacingMode();

	// 조준 상태를 같은 머신 내에서 연결된 다른 함수 모든 곳으로 전달.
	OnAimStateChanged.Broadcast(bAiming);
}

void AHBPlayerCharacter::UpdateFacingMode()
{
	// 조준 중이거나 사격 자세면 이동 방향 대신 카메라(컨트롤러) 방향을 바라본다.
	// 두 상태를 함께 봐야 한다. 예) 조준을 풀어도 사격 중이면 계속 카메라 방향을 본다.
	const bool bFaceCamera = IsAiming() || IsInFireStance();

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->bOrientRotationToMovement = !bFaceCamera;		// O: 카메라 방향, X: 이동 방향
	Movement->bUseControllerDesiredRotation = bFaceCamera;	// 즉시 전환되지 않고 부드럽게 회전이 된다.
}

bool AHBPlayerCharacter::CanAct() const
{
	return !IsDowned() && !IsReviving();
}

bool AHBPlayerCharacter::CanMoveByInput() const
{
	if (IsReviving())
	{
		return false;
	}

	UHBPlayerAnimInstance* AnimInstance = Cast<UHBPlayerAnimInstance>(GetMesh()->GetAnimInstance());
	return !AnimInstance || !AnimInstance->IsFullBodyActionPlaying();
}

void AHBPlayerCharacter::StopAllActions()
{
	// 다른 사람 화면에서는 할 일이 없다. 조준과 사격 자세가 꺼진 것은 서버가 태그로 복제해 준다.
	if (!IsLocallyControlled() && !HasAuthority())
	{
		return;
	}

	StopSprint();
	SetAiming(false);
	EndFireStance();
	StopJumping();
	ResetRecoil();

	// 다운은 Combat도 서버에서 연사를 멈추지만, 소생은 확인하지 않으므로 여기서 멈춘다.
	if (IHBWeaponHandler* WeaponHandler = GetWeaponHandler())
	{
		WeaponHandler->StopFire();
	}
}

void AHBPlayerCharacter::SetHeldWeaponVisible(bool bVisible)
{
	// Combat 헤더를 include하지 않도록, 손 소켓에 붙은 액터를 찾아 메시만 켜고 끈다.
	// Combat은 무기를 바꿀 때 액터의 숨김 값(SetActorHiddenInGame)을 쓰므로 서로 덮어쓰지 않는다.
	TArray<AActor*> AttachedActors;
	GetAttachedActors(AttachedActors);
	for (const AActor* AttachedActor : AttachedActors)
	{
		if (AttachedActor->GetAttachParentSocketName() == HeldWeaponSocketName)
		{
			AttachedActor->GetRootComponent()->SetVisibility(bVisible, true);
		}
	}
}

bool AHBPlayerCharacter::CanJumpInternal_Implementation() const
{
	return CanAct() && Super::CanJumpInternal_Implementation();
}

bool AHBPlayerCharacter::CanAim() const
{
	// 다운됐거나 소생하는 중에는 조준할 수 없다.
	if (!CanAct())
	{
		return false;
	}

	// 재장전 중에는 조준할 수 없다 (기준: 재장전하면 조준 해제).
	if (IsReloading() && !CanAimWhileReloading())
	{
		return false;
	}
	return true;
}

bool AHBPlayerCharacter::CanSprint() const
{
	if (!CanAct() || IsAiming() || IsReloading())
	{
		return false;
	}

	// 사격 키를 누르고 있으면 질주할 수 없다. 키를 뗀 뒤의 유지 시간(타이머가 도는 동안)은 막지 않는다.
	return !IsInFireStance() || GetWorldTimerManager().IsTimerActive(FireStanceTimerHandle);
}

bool AHBPlayerCharacter::CanAimWhileReloading() const
{
	return false;
}

bool AHBPlayerCharacter::IsReloading() const
{
	return HasStateTag(HBGameplayTags::State_Player_Reloading);
}

void AHBPlayerCharacter::HandleReloadingChanged(bool bReloading)
{
	// 질주도 재장전이 실제로 시작될 때 멈춘다. R키를 눌러도 재장전이 시작되지 않으면 질주가 유지된다.
	if (bReloading && IsLocallyControlled())
	{
		StopSprint();
	}

	// 재장전이 실제로 시작되면 조준을 푼다. 탄창이 가득 차 재장전이 시작되지 않으면 태그가 켜지지 않으므로 조준이 유지된다.
	// 조준은 본인 입력이 기준이라 본인 화면에서만 푼다. 서버와 다른 사람 화면에는 이동 플래그와 태그로 전달된다.
	// 재장전이 끝났을 때 조준 키를 계속 누르고 있어도 다시 조준하지 않는다. 키를 다시 눌러야 한다.
	if (bReloading && IsLocallyControlled() && !CanAimWhileReloading())
	{
		SetAiming(false);
	}

	// 태그가 모든 화면에 복제되므로 동작도 각 화면에서 재생한다.
	// StopAnimMontage에 nullptr을 넘기면 다른 몽타주까지 멈추므로 먼저 확인한다.
	if (!ReloadMontage)
	{
		return;
	}
	if (bReloading)
	{
		PlayAnimMontage(ReloadMontage);
	}
	else
	{
		StopAnimMontage(ReloadMontage);
	}
}

IHBWeaponHandler* AHBPlayerCharacter::GetWeaponHandler() const
{
	return Cast<IHBWeaponHandler>(FindComponentByInterface(UHBWeaponHandler::StaticClass()));
}

void AHBPlayerCharacter::UpdateCamera(float DeltaSeconds)
{
	if (!PlayerStats)
	{
		return;
	}

	const bool bAiming = IsAiming();

	// SpringArm, SocketOffset, FOV, 보간 속도
	// ADS: 조준 O, Hip: 조준 X
	const float TargetArmLength = bAiming ? PlayerStats->ADSArmLength : PlayerStats->HipArmLength;
	const FVector TargetOffset = bAiming ? PlayerStats->ADSSocketOffset : PlayerStats->HipSocketOffset;
	const float TargetFOV = bAiming ? PlayerStats->ADSFOV : PlayerStats->HipFOV;
	const float InterpSpeed = PlayerStats->CameraInterpSpeed;

	SpringArm->TargetArmLength = FMath::FInterpTo(SpringArm->TargetArmLength, TargetArmLength, DeltaSeconds, InterpSpeed);
	SpringArm->SocketOffset = FMath::VInterpTo(SpringArm->SocketOffset, TargetOffset, DeltaSeconds, InterpSpeed);
	FollowCamera->SetFieldOfView(FMath::FInterpTo(FollowCamera->FieldOfView, TargetFOV, DeltaSeconds, InterpSpeed));

	// SpringArm, SocketOffset, FOV값 로그로 확인
#if ENABLE_DRAW_DEBUG
	if (CVarLogCamera.GetValueOnGameThread())
	{
		// PIE에서는 모든 창이 GEngine 하나를 같이 쓰므로, 어느 창의 값인지 앞에 붙인다.
		const TCHAR* NetLabel = (GetNetMode() == NM_Client) ? TEXT("Client") : TEXT("Server");

		const FString Msg = FString::Printf(TEXT("[Camera][%s] Aim=%d Arm=%.1f/%.1f Offset=%s/%s FOV=%.1f/%.1f"),
			NetLabel,
			bAiming,
			SpringArm->TargetArmLength, TargetArmLength,
			*SpringArm->SocketOffset.ToCompactString(), *TargetOffset.ToCompactString(),
			FollowCamera->FieldOfView, TargetFOV);

		// 화면: 캐릭터마다 다른 키를 써서 매 프레임 자기 줄만 덮어쓴다.
		// 같은 키를 쓰면 서버·클라이언트 창이 서로의 메시지를 덮어써 마지막에 Tick한 쪽(클라이언트)만 보인다.
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(static_cast<int32>(GetUniqueID()), 0.0f, FColor::Cyan, Msg);
		}

		// 로그 파일: 목표값에 다가가는 중일 때만 남긴다. 다 도착하면 멈춘다.
		if (!FMath::IsNearlyEqual(SpringArm->TargetArmLength, TargetArmLength, 0.5f)
			|| !FMath::IsNearlyEqual(FollowCamera->FieldOfView, TargetFOV, 0.1f))
		{
			UE_LOG(LogHBPlayer, Log, TEXT("%s"), *Msg);
		}
	}
#endif
}

FVector AHBPlayerCharacter::GetAimPoint() const
{
	const float TraceDistance = PlayerStats ? PlayerStats->CrosshairTraceDistance : 10000.0f;

	const APlayerController* PlayerController = Cast<APlayerController>(GetController());
	if (!PlayerController || !IsLocallyControlled())
	{
		// 다른 머신에는 이 플레이어 카메라에 대한 정보가 없다. 따라서 시선 방향으로 어림한 값만 준다.
		// GetPawnViewLocation(): 현재 폰의 눈 위치
		// GetBaseAimRotation(): 폰이 바라보는 회전값
		// -> .Vector(): 단위벡터로 변경
		// 따라서 이 연산의 결과값은 캐릭터가 조준하고 있는 끝 지점
		return GetPawnViewLocation() + GetBaseAimRotation().Vector() * TraceDistance;
	}

	FVector ViewLocation;		// 카메라 위치
	FRotator ViewRotation;
	PlayerController->GetPlayerViewPoint(ViewLocation, ViewRotation);
	const FVector ViewDirection = ViewRotation.Vector();		// 바라보는 방향 단위벡터로 변경

	// 카메라가 캐릭터 뒤에 있으므로, 카메라와 캐릭터 사이의 물체에 맞지 않게 캐릭터 위치부터 쏜다.
	// GetActorLocation() - ViewLocation: 캐릭터 위치 벡터 - 카메라 위치 벡터 -> 카메라에서 캐릭터로 가는 벡터
	// 어떤 벡터 dot 단위 벡터 -> 어떤 벡터가 그 방향으로 얼마나 뻗어 있는지 투영 길이
	const double DistanceToCharacter = FMath::Max(0.0, FVector::DotProduct(GetActorLocation() - ViewLocation, ViewDirection));
	const FVector TraceStart = ViewLocation + ViewDirection * DistanceToCharacter;
	const FVector TraceEnd = ViewLocation + ViewDirection * TraceDistance;

	FHitResult Hit;
	// Trace 이름: HBAimPoint
	// 충돌 검사 타입(false: 단순): 단순 충돌은 볼록 도형. true는 메시의 삼각형으로 정밀하게 검사.
	// 무시할 액터: 자기 자신은 충돌 무시
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(HBAimPoint), false, this);
	const bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, TraceStart, TraceEnd, HBCollision::WeaponTrace, Params);

	return bHit ? Hit.ImpactPoint : TraceEnd;
}


void AHBPlayerCharacter::AddRecoil(float Pitch, float Yaw, float RecoverySpeed)
{
	// 카메라는 본인 화면에만 있다.
	if (!IsLocallyControlled() || !Controller)
	{
		return;
	}

	if (!FMath::IsFinite(Pitch) || !FMath::IsFinite(Yaw) || !FMath::IsFinite(RecoverySpeed))
	{
		UE_LOG(LogHBPlayer, Warning, TEXT("AddRecoil: 잘못된 반동 값이라 무시합니다."));
		return;
	}

	// 반동이 없던 상태에서 시작하면, 지금 시점을 기준으로 플레이어 입력을 재기 시작한다.
	if (PendingRecoil.IsZero() && RecoverableRecoil.IsZero())
	{
		LastRecoilControlRotation = Controller->GetControlRotation();
	}

	PendingRecoil += FVector2D(Pitch, Yaw);
	RecoilRecoverySpeed = RecoverySpeed;
}

void AHBPlayerCharacter::UpdateRecoil(float DeltaSeconds)
{
	if (PendingRecoil.IsZero() && RecoverableRecoil.IsZero())
	{
		return;
	}

	APlayerController* PlayerController = Cast<APlayerController>(GetController());
	if (!PlayerController)
	{
		ResetRecoil();
		return;
	}

	FRotator ControlRotation = PlayerController->GetControlRotation();

	// 1. 플레이어가 마우스로 직접 되돌린 만큼은 회복량에서 뺀다. 빼지 않으면 회복이 겹쳐 조준점이 원래보다 아래로 내려간다.
	const FRotator PlayerDelta = (ControlRotation - LastRecoilControlRotation).GetNormalized();
	auto ReduceByPlayerInput = [](double& Recoverable, double Input)
	{
		if (Recoverable * Input < 0.0)
		{
			Recoverable = FMath::Sign(Recoverable) * FMath::Max(0.0, FMath::Abs(Recoverable) - FMath::Abs(Input));
		}
	};
	ReduceByPlayerInput(RecoverableRecoil.X, PlayerDelta.Pitch);
	ReduceByPlayerInput(RecoverableRecoil.Y, PlayerDelta.Yaw);

	// 2. 쌓인 반동을 몇 프레임에 나눠 더한다. 한 번에 더하면 화면이 뚝 끊겨 보인다.
	constexpr float RecoilApplySpeed = 30.0f;
	const FVector2D RemainingRecoil = FMath::Vector2DInterpTo(PendingRecoil, FVector2D::ZeroVector, DeltaSeconds, RecoilApplySpeed);
	const FVector2D ApplyStep = PendingRecoil - RemainingRecoil;
	PendingRecoil = RemainingRecoil;

	// 3. 이미 더한 반동을 RecoverySpeed로 되돌린다. 연사 중에도 되돌리므로 시점이 끝없이 올라가지 않는다.
	FVector2D RecoverStep = FVector2D::ZeroVector;
	if (RecoilRecoverySpeed > 0.0f)
	{
		RecoverStep = RecoverableRecoil - FMath::Vector2DInterpTo(RecoverableRecoil, FVector2D::ZeroVector, DeltaSeconds, RecoilRecoverySpeed);
	}

	// 4. 시점에 반영한다. 위아래는 카메라가 허용하는 각도를 넘지 않게 한다.
	const double OldPitch = FRotator::NormalizeAxis(ControlRotation.Pitch);
	double NewPitch = OldPitch + ApplyStep.X - RecoverStep.X;
	if (const APlayerCameraManager* CameraManager = PlayerController->PlayerCameraManager)
	{
		NewPitch = FMath::Clamp(NewPitch, static_cast<double>(CameraManager->ViewPitchMin), static_cast<double>(CameraManager->ViewPitchMax));
	}
	ControlRotation.Pitch = NewPitch;
	ControlRotation.Yaw += ApplyStep.Y - RecoverStep.Y;
	PlayerController->SetControlRotation(ControlRotation);
	LastRecoilControlRotation = PlayerController->GetControlRotation();

	// 5. 되돌릴 양을 갱신한다. Pitch는 각도 제한에 막힌 만큼을 빼기 위해 실제로 움직인 양을 쓴다.
	if (RecoilRecoverySpeed > 0.0f)
	{
		RecoverableRecoil.X += NewPitch - OldPitch;
		RecoverableRecoil.Y += ApplyStep.Y - RecoverStep.Y;
	}
	else
	{
		RecoverableRecoil = FVector2D::ZeroVector;
	}

	// 계산 오차로 아주 작은 값이 남아 계속 도는 것을 막는다.
	if (PendingRecoil.IsNearlyZero() && RecoverableRecoil.IsNearlyZero())
	{
		ResetRecoil();
	}
}

void AHBPlayerCharacter::ResetRecoil()
{
	PendingRecoil = FVector2D::ZeroVector;
	RecoverableRecoil = FVector2D::ZeroVector;
}

void AHBPlayerCharacter::ApplyPlayerStats()
{
	// 서버, 클라이언트 모두 같은 이동속도로 적용.
	GetCharacterMovement()->MaxWalkSpeed = PlayerStats->WalkSpeed;

	// 조준·질주 시 이동속도 배율 적용
	if (UHBPlayerMovementComponent* Movement = Cast<UHBPlayerMovementComponent>(GetCharacterMovement()))
	{
		Movement->AimSpeedMultiplier = PlayerStats->ADSSpeedMultiplier;
		Movement->SprintSpeedMultiplier = PlayerStats->SprintSpeed / FMath::Max(PlayerStats->WalkSpeed, 1.0f);
		Movement->DownedCrawlSpeed = PlayerStats->DownedCrawlSpeed;
	}

	// 기본 시점 카메라 값.
	SpringArm->TargetArmLength = PlayerStats->HipArmLength;
	SpringArm->SocketOffset = PlayerStats->HipSocketOffset;
	FollowCamera->SetFieldOfView(PlayerStats->HipFOV);
}

void AHBPlayerCharacter::SetAiming(bool bNewIsAiming)
{
	// 본인 화면에서만 이동 컴포넌트에 알린다. 이 값이 이동 플래그로 서버에 간다.
	if (IsLocallyControlled())
	{
		const bool bWasAiming = IsAiming();

		if (UHBPlayerMovementComponent* Movement = Cast<UHBPlayerMovementComponent>(GetCharacterMovement()))
		{
			Movement->SetWantsToAim(bNewIsAiming);
		}

		// 원격 클라이언트의 본인 화면: 태그는 서버가 정하고 복제해 준다. 화면(몸 방향, 카메라)만 입력대로 바로 바꾼다.
		// 태그를 여기서 바꾸지 않는 이유: 서버의 늦은 값으로 태그가 남아 있으면 SetStateTag가 "이미 같은 값"으로 보고 넘어가 화면이 안 바뀔 수 있다.
		if (!HasAuthority())
		{
			if (bWasAiming != bNewIsAiming)
			{
				ApplyAimState(bNewIsAiming);
			}
			return;
		}
	}

	// 서버 (리슨 서버 호스트 포함): 태그를 바꾸면 OnStateTagChanged → ApplyAimState가 불리고, 다른 클라이언트에 복제된다.
	// 서버에 따로 RPC를 보내지 않는다. 클라이언트의 WantsToAim이 이동 플래그(FLAG_Custom_0)로 서버에 가고,
	// 서버의 UpdateFromCompressedFlags가 이 함수를 부른다.
	// 다운·소생 중에는 켜지 않는다. 클라이언트가 아직 태그를 받지 못해 조준 플래그를 계속 보낼 수 있다.
	SetStateTag(HBGameplayTags::State_Player_Aiming, bNewIsAiming && CanAct());
}

void AHBPlayerCharacter::SetFireStance(bool bNewInFireStance)
{
	// 흐름은 SetAiming과 같다. 자세한 이유는 SetAiming의 주석을 본다.
	if (IsLocallyControlled())
	{
		if (UHBPlayerMovementComponent* Movement = Cast<UHBPlayerMovementComponent>(GetCharacterMovement()))
		{
			Movement->SetWantsFireStance(bNewInFireStance);
		}

		// 원격 클라이언트의 본인 화면: 태그는 서버가 정한다. 몸 방향만 바로 바꾼다.
		if (!HasAuthority())
		{
			UpdateFacingMode();
			return;
		}
	}

	// 서버: 태그를 바꾸면 OnStateTagChanged → UpdateFacingMode가 불리고, 다른 클라이언트에 복제된다.
	// 다운·소생 중에 켜지 않는 이유는 SetAiming과 같다.
	SetStateTag(HBGameplayTags::State_Player_FireStance, bNewInFireStance && CanAct());
}

void AHBPlayerCharacter::SetSprinting(bool bNewIsSprinting)
{
	// 흐름은 SetAiming과 같다. 질주는 몸 방향이나 카메라를 바꾸지 않으므로 화면에 따로 반영할 것이 없다.
	if (IsLocallyControlled())
	{
		if (UHBPlayerMovementComponent* Movement = Cast<UHBPlayerMovementComponent>(GetCharacterMovement()))
		{
			Movement->SetWantsToSprint(bNewIsSprinting);
		}
	}

	// 태그는 서버만 바꾼다. 다운·소생 중에 켜지 않는 이유는 SetAiming과 같다.
	if (HasAuthority())
	{
		SetStateTag(HBGameplayTags::State_Player_Sprinting, bNewIsSprinting && CanAct());
	}
}

void AHBPlayerCharacter::UpdateSprint()
{
	// 이동 입력이 있을 때만 질주한다. 다운·소생 동작 중에는 Input_Move가 입력을 막으므로 여기서도 걸러진다.
	const bool bHasMoveInput = !GetPendingMovementInputVector().IsNearlyZero();

	// 질주는 땅에서만 시작한다. 이미 질주 중이면 점프해도 유지한다.
	const bool bCanStartHere = IsSprinting() || GetCharacterMovement()->IsMovingOnGround();

	SetSprinting(bSprintRequested && bHasMoveInput && bCanStartHere && CanSprint());
}

void AHBPlayerCharacter::StopSprint()
{
	bSprintRequested = false;
	SetSprinting(false);
}

void AHBPlayerCharacter::EndFireStance()
{
	GetWorldTimerManager().ClearTimer(FireStanceTimerHandle);
	SetFireStance(false);
}

void AHBPlayerCharacter::Input_Move(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	if (!Controller || Axis.IsNearlyZero())
	{
		return;
	}

	// 본인 화면의 입력만 막는다. 입력이 없으면 서버도 같이 멈추므로 위치 보정이 생기지 않는다.
	if (!CanMoveByInput())
	{
		return;
	}

	// 카메라의 수평 방향을 기준으로 캐릭터를 이동시킨다.
	const FRotator YawRotation(0.0f, Controller->GetControlRotation().Yaw, 0.0f);
	const FRotationMatrix YawMatrix(YawRotation);

	AddMovementInput(YawMatrix.GetUnitAxis(EAxis::X), Axis.Y);	// 전후 이동
	AddMovementInput(YawMatrix.GetUnitAxis(EAxis::Y), Axis.X);	// 좌우 이동
}

void AHBPlayerCharacter::Input_Look(const FInputActionValue& Value)
{
	// 상하 방향 부호는 IMC_Default의 Modifier -> Negate로 맞춘다.
	const FVector2D Axis = Value.Get<FVector2D>();
	AddControllerYawInput(Axis.X);
	AddControllerPitchInput(Axis.Y);
}

void AHBPlayerCharacter::Input_JumpStarted()
{
	// Jump()를 부르면 키를 뗄 때까지 점프 요청이 남아, 누른 채로 소생되면 바로 뛰게 된다. 그래서 요청 자체를 막는다.
	if (!CanAct() || !CanMoveByInput())
	{
		return;
	}
	Jump();
}

void AHBPlayerCharacter::Input_JumpCompleted()
{
	StopJumping();
}

void AHBPlayerCharacter::Input_SprintStarted()
{
	// 조준·사격·재장전 중에 누른 키는 무시한다. 그 행동이 끝난 뒤 다시 눌러야 한다.
	if (!CanSprint())
	{
		return;
	}

	// 사격 키를 뗀 뒤 유지 시간이 남아 있으면 바로 끝내, 기다리지 않고 질주한다.
	EndFireStance();
	bSprintRequested = true;
}

void AHBPlayerCharacter::Input_SprintCompleted()
{
	// 실제 질주는 다음 이동 직전에 UpdateSprint가 멈춘다.
	bSprintRequested = false;
}

void AHBPlayerCharacter::Input_AimStarted()
{
	if (!CanAim())
	{
		return;
	}
	StopSprint();
	SetAiming(true);
}

void AHBPlayerCharacter::Input_AimCompleted()
{
	SetAiming(false);
}

void AHBPlayerCharacter::Input_FireStarted()
{
	if (!CanAct())
	{
		return;
	}

	StopSprint();

	// 유지 시간 안에 다시 쏘면 사격 자세를 이어 간다.
	GetWorldTimerManager().ClearTimer(FireStanceTimerHandle);
	SetFireStance(true);

	// 무기가 없으면 자세만 바뀐다.
	if (IHBWeaponHandler* WeaponHandler = GetWeaponHandler())
	{
		WeaponHandler->StartFire();
	}
}

void AHBPlayerCharacter::Input_FireCompleted()
{
	// 발사는 바로 멈추고, 자세만 아래에서 잠시 유지한다.
	if (IHBWeaponHandler* WeaponHandler = GetWeaponHandler())
	{
		WeaponHandler->StopFire();
	}

	// 한 발씩 끊어 쏠 때 몸이 계속 돌아가지 않게, 키를 떼도 잠시 사격 자세를 유지한다.
	const float HoldTime = PlayerStats ? PlayerStats->FireStanceHoldTime : 0.0f;
	if (HoldTime <= 0.0f)
	{
		EndFireStance();
		return;
	}
	GetWorldTimerManager().SetTimer(FireStanceTimerHandle, this, &ThisClass::EndFireStance, HoldTime, false);
}

void AHBPlayerCharacter::Input_ReloadStarted()
{
	if (!CanAct())
	{
		return;
	}

	// 요청만 보낸다. 재장전이 시작되면 서버가 재장전 태그를 켜고, 조준 해제와 동작은 HandleReloadingChanged가 한다.
	if (IHBWeaponHandler* WeaponHandler = GetWeaponHandler())
	{
		WeaponHandler->Reload();
	}
}

void AHBPlayerCharacter::Input_InteractStarted()
{
	if (!CanAct())
	{
		return;
	}

	// 요청만 보낸다. 거리와 상태는 서버(Server_Interact)가 다시 확인하고, 소생이 시작되면 소생 태그를 켠다.
	AHBPlayerController* PlayerController = GetController<AHBPlayerController>();
	// 새로 찾지 않고 화면에 안내한 대상을 그대로 쓴다.
	AActor* Target = GetInteractTarget();
	if (PlayerController && Target)
	{
		PlayerController->RequestInteract(Target);
	}
}

void AHBPlayerCharacter::Input_InteractCompleted()
{
	// CanAct()를 확인하지 않는다. 소생하는 중(CanAct가 false)에 키를 떼는 것이 바로 소생을 중단하는 경우다.
	// 진행 중인 상호작용이 없으면 서버가 무시한다.
	if (AHBPlayerController* PlayerController = GetController<AHBPlayerController>())
	{
		PlayerController->RequestStopInteract();
	}
}

void AHBPlayerCharacter::UpdateInteractTarget()
{
	// 다운됐거나 소생하는 중이면 새로 상호작용할 수 없으므로 안내할 대상도 없다.
	AActor* NewTarget = (IsLocallyControlled() && CanAct()) ? FindInteractTarget() : nullptr;

	// 대상이 제거되면 약한 참조가 nullptr을 돌려줘 "원래 없음"과 같아 보인다. IsStale로 구분해 이때도 알린다.
	if (InteractTarget.Get() == NewTarget && !InteractTarget.IsStale())
	{
		return;
	}

	InteractTarget = NewTarget;
	UE_LOG(LogHBPlayer, Verbose, TEXT("%s: 상호작용 대상 변경 -> %s"), *GetName(), *GetNameSafe(NewTarget));
	OnInteractTargetChanged.Broadcast(NewTarget);
}

FKey AHBPlayerCharacter::GetInteractKey() const
{
	const APlayerController* PlayerController = GetController<APlayerController>();
	const ULocalPlayer* LocalPlayer = PlayerController ? PlayerController->GetLocalPlayer() : nullptr;
	const UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer);
	if (!Subsystem || !InputConfig || !InputConfig->InteractAction)
	{
		return EKeys::Invalid;
	}

	// 지금 적용된 매핑에서 읽으므로 IMC의 키를 바꾸면 함께 바뀐다. 여러 개면 첫 번째를 쓴다.
	const TArray<FKey> Keys = Subsystem->QueryKeysMappedToAction(InputConfig->InteractAction);
	return Keys.IsEmpty() ? EKeys::Invalid : Keys[0];
}

AActor* AHBPlayerCharacter::FindInteractTarget() const
{
	// 거리는 서버와 같은 에셋에서 읽는다. 클라이언트는 접속 직후 아직 복제되지 않았을 수 있다.
	const AHBGameState* HBGameState = GetWorld()->GetGameState<AHBGameState>();
	const UHBGameRulesDataAsset* GameRules = HBGameState ? HBGameState->GetGameRules() : nullptr;
	const APlayerController* PlayerController = GetController<APlayerController>();
	if (!GameRules || !PlayerController || !PlayerController->PlayerCameraManager)
	{
		return nullptr;
	}

	const float MaxDistance = GameRules->MaxInteractDistance;
	TArray<FOverlapResult> Overlaps;
	const FCollisionQueryParams OverlapParams(SCENE_QUERY_STAT(HBInteractOverlap), false, this);
	GetWorld()->OverlapMultiByObjectType(Overlaps, GetActorLocation(), FQuat::Identity,
		FCollisionObjectQueryParams(FCollisionObjectQueryParams::AllObjects), FCollisionShape::MakeSphere(MaxDistance), OverlapParams);

	// 컴포넌트마다 결과가 나오므로(캡슐, 메시) 같은 액터를 한 번만 검사한다.
	TSet<AActor*> Candidates;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		Candidates.Add(Overlap.GetActor());
	}

	FVector ViewLocation;
	FRotator ViewRotation;
	PlayerController->GetPlayerViewPoint(ViewLocation, ViewRotation);
	const FVector ViewDirection = ViewRotation.Vector();

	// 두 단위 벡터의 내적은 각도가 작을수록(화면 중앙에 가까울수록) 크다.
	// 시작값을 화면 가장자리 각도로 두면 화면 밖의 대상은 뽑히지 않는다.
	AActor* BestTarget = nullptr;
	double BestDot = FMath::Cos(FMath::DegreesToRadians(PlayerController->PlayerCameraManager->GetFOVAngle() * 0.5f));
	for (AActor* Candidate : Candidates)
	{
		const IHBInteractable* Interactable = Cast<IHBInteractable>(Candidate);
		if (!Interactable || !Interactable->CanInteract(this))
		{
			continue;
		}

		// 구는 대상의 겉면만 닿아도 잡힌다. 서버(IsWithinInteractDistance)처럼 액터 위치 사이의 거리로 다시 확인한다.
		if (FVector::DistSquared(GetActorLocation(), Candidate->GetActorLocation()) > FMath::Square(MaxDistance))
		{
			continue;
		}

		// 액터 위치가 바닥에 있는 대상(상자)도 있어 충돌 영역의 가운데를 본다.
		const FVector TargetPoint = Candidate->GetComponentsBoundingBox().GetCenter();
		const double Dot = FVector::DotProduct((TargetPoint - ViewLocation).GetSafeNormal(), ViewDirection);
		if (Dot <= BestDot)
		{
			continue;
		}

		// 벽 너머는 제외한다. WorldStatic만 봐서 보스나 다른 동료의 몸에는 가리지 않는다.
		FCollisionQueryParams TraceParams(SCENE_QUERY_STAT(HBInteractTrace), false, this);
		TraceParams.AddIgnoredActor(Candidate);
		if (GetWorld()->LineTraceTestByObjectType(GetPawnViewLocation(), TargetPoint, FCollisionObjectQueryParams(ECC_WorldStatic), TraceParams))
		{
			continue;
		}

		BestDot = Dot;
		BestTarget = Candidate;
	}
	return BestTarget;
}
