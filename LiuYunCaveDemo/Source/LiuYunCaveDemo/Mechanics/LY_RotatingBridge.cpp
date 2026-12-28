// LY_RotatingBridge.cpp
// 旋转光桥的实现：收回 -> 旋转 -> 生长，严格串行，任何两段都不许并行。
//
// 一次 RotateStep() 的完整时间线：
//   RotateStep(+1)
//     -> Retracting : 当前朝向的每根桥 Retract(RetractDuration)，等它们全部收完
//     -> Rotating   : Actor 自身 Yaw 从 StartYaw 平滑转到 StartYaw + StepAngle（SmoothStep，只在这段开 Tick）
//     -> Growing    : 新朝向的每根桥 GrowIn(GrowDuration)，等它们全部长完
//     -> Idle       : 广播 OnBridgeSequenceFinished
//
// 三条纪律：
//   1. 桥不跟盘转。四个朝向的桥都是关卡里提前摆好的独立 Actor，只有显隐；盘只转自己。
//   2. 查表。FindStep(CurrentStep) 就是唯一的信息来源，不做任何运行时几何检测。
//   3. 逻辑先于表现。Phase 先改 -> 广播事件 -> 再调 OnBridgePhaseChangedVisuals。
//
// 为什么用 PendingBridgeCount 一个计数器，而不是每根桥各记一个状态：
//   一根桥一个状态容易漏绑定 / 重复计数；这里只问「还有几根没完成」，收到回调就减 1，
//   减到 0 才推进阶段。bEnteringPhase 专门挡 Duration = 0 的同步回调——
//   那种桥会在 Retract() 里当场广播「已完成」，而这时循环还没跑完、计数还没加完。

#include "Mechanics/LY_RotatingBridge.h"
#include "GameFlow/LY_RespawnComponent.h"

#include "Mechanics/LY_LightPath.h"

#include "Camera/CameraActor.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

namespace
{
	// 混合镜头期间锁玩家。Lock / Unlock 必须成对：
	//   Pawn->DisableInput 挡角色上的 Enhanced Input（移动 / 交互都在角色身上）；
	//   SetIgnoreMove/LookInput 再兜一层，挡 CharacterMovement 直接吃输入。
	// 注意 SetIgnoreMoveInput 是计数器，所以只在「已锁」时锁、只在「已锁」时解。
	void LY_LockPlayerInputForShot(APlayerController* PlayerController, TWeakObjectPtr<APawn>& OutLockedPawn)
	{
		if (!PlayerController)
		{
			return;
		}

		APawn* Pawn = PlayerController->GetPawn();
		OutLockedPawn = Pawn;
		if (Pawn)
		{
			Pawn->DisableInput(PlayerController);
		}

		PlayerController->SetIgnoreMoveInput(true);
		PlayerController->SetIgnoreLookInput(true);
	}

	void LY_UnlockPlayerInputAfterShot(APlayerController* PlayerController, TWeakObjectPtr<APawn>& LockedPawn)
	{
		APawn* Pawn = LockedPawn.Get();
		LockedPawn.Reset();

		if (!PlayerController)
		{
			return;
		}

		if (IsValid(Pawn))
		{
			Pawn->EnableInput(PlayerController);
		}

		PlayerController->SetIgnoreMoveInput(false);
		PlayerController->SetIgnoreLookInput(false);
	}
}

ALY_RotatingBridge::ALY_RotatingBridge()
{
	// 只有旋转这一段需要逐帧插值，所以允许 Tick；
	// 但默认不开，进入 Rotating 才打开，离开立刻关（见 EnterRotating / Tick）。
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	// 这台盘可以反复转，不是一次性机关。
	bOneShot = false;
}

void ALY_RotatingBridge::BeginPlay()
{
	Super::BeginPlay();
	if (auto* Respawn = ULY_RespawnComponent::Find(this))
		Respawn->OnRespawnStarted.AddUObject(this, &ALY_RotatingBridge::InterruptCameraShot);

	const int32 NumSteps = GetNumSteps();
	CurrentStep = FMath::Clamp(InitialStepIndex, 0, NumSteps - 1);
	TargetStep = CurrentStep;
	Phase = ELY_BridgePhase::Idle;
	PendingBridgeCount = 0;
	bEnteringPhase = false;
	SetActorTickEnabled(false);

	// ---------------- 表格自检 ----------------
	// 只查「填错了」，不查「画面对不对」：画面对不对要看桥自己的 bStartShown，开局顺序不保证，
	// 在这里比会误报。真正的验证放在关卡里用眼睛看。
	// 注意：同一根桥出现在多个朝向是合法的（盘转 180° 会重新对准同一根桥），这里不查重复。
	for (int32 i = 0; i < BridgeSteps.Num(); ++i)
	{
		const FLY_BridgeStep& Step = BridgeSteps[i];

		if (Step.StepIndex < 0 || Step.StepIndex >= NumSteps)
		{
			UE_LOG(LogTemp, Warning,
				TEXT("[LY|RotatingBridge] %s: BridgeSteps[%d] 的 StepIndex=%d 超出 0..%d，这一项永远不会被用到"),
				*GetName(), i, Step.StepIndex, NumSteps - 1);
		}

		for (int32 j = 0; j < i; ++j)
		{
			if (BridgeSteps[j].StepIndex == Step.StepIndex)
			{
				UE_LOG(LogTemp, Warning,
					TEXT("[LY|RotatingBridge] %s: StepIndex=%d 填了不止一次（BridgeSteps[%d] 和 [%d]），只会用第一个"),
					*GetName(), Step.StepIndex, j, i);
				break;
			}
		}

		for (ALY_LightPath* Path : Step.Paths)
		{
			if (!Path)
			{
				UE_LOG(LogTemp, Warning,
					TEXT("[LY|RotatingBridge] %s: BridgeSteps[%d] 里有空指针（Actor 被删了或没选上），已跳过"),
					*GetName(), i);
			}
		}
	}

	if (BridgeSteps.Num() == 0)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("[LY|RotatingBridge] %s: BridgeSteps 是空的，这台盘转起来只会空转（没有桥要收 / 要长）"),
			*GetName());
	}

	if (bDebugRotatingBridge)
	{
		UE_LOG(LogTemp, Log, TEXT("[LY|RotatingBridge] %s 开局：Step=%d/%d"), *GetName(), CurrentStep, NumSteps);
	}
}

int32 ALY_RotatingBridge::GetNumSteps() const
{
	if (StepAngle <= KINDA_SMALL_NUMBER)
	{
		return 1;
	}

	return FMath::Max(1, FMath::RoundToInt(360.f / StepAngle));
}

bool ALY_RotatingBridge::RotateStep(int32 Direction, ACameraActor* ShotCamera)
{
	// 序列进行中一律拒绝：不打断、不排队、不叠加。
	if (Phase != ELY_BridgePhase::Idle)
	{
		if (bDebugRotatingBridge)
		{
			UE_LOG(LogTemp, Log, TEXT("[LY|RotatingBridge] %s 拒绝 RotateStep：序列进行中"), *GetName());
		}
		return false;
	}

	if (Direction == 0)
	{
		return false;
	}

	const int32 NumSteps = GetNumSteps();
	const int32 Sign = (Direction > 0) ? 1 : -1;

	TargetStep = ((CurrentStep + Sign) % NumSteps + NumSteps) % NumSteps;
	YawDelta = StepAngle * Sign;

	// 机位只对这一次序列有效：操控台不传 = 不切镜头。转盘不存任何默认机位。
	ActiveShotCamera = ShotCamera;

	if (bDebugRotatingBridge)
	{
		UE_LOG(LogTemp, Log, TEXT("[LY|RotatingBridge] %s RotateStep dir=%d：Step %d -> %d，Yaw %+.1f"),
			*GetName(), Direction, CurrentStep, TargetStep, YawDelta);
	}

	EnterRetracting();
	return true;
}

void ALY_RotatingBridge::SetPhase(ELY_BridgePhase NewPhase)
{
	if (Phase == NewPhase)
	{
		return;
	}

	Phase = NewPhase;

	// 纪律 3：先逻辑事件，再表现钩子。蓝图在钩子里只读状态，绝不改状态。
	OnBridgePhaseChanged.Broadcast(NewPhase);
	OnBridgePhaseChangedVisuals(NewPhase);
}

void ALY_RotatingBridge::EnterRetracting()
{
	// 收回一开始就切镜头，不等第一根桥收完。
	BeginCameraShot(ActiveShotCamera.Get());

	PendingBridgeCount = 0;
	SetPhase(ELY_BridgePhase::Retracting);

	if (const FLY_BridgeStep* Step = FindStep(CurrentStep))
	{
		bEnteringPhase = true;
		for (ALY_LightPath* Path : Step->Paths)
		{
			if (!Path)
			{
				continue;
			}

			// 已经隐藏、而且没在动 -> 没有活要干，不计数（否则永远等不到回调）。
			if (!Path->IsShownTarget() && !Path->IsBusy())
			{
				continue;
			}

			BindPath(Path);
			++PendingBridgeCount;
			Path->Retract(RetractDuration);
		}
		bEnteringPhase = false;
	}

	if (bDebugRotatingBridge)
	{
		UE_LOG(LogTemp, Log, TEXT("[LY|RotatingBridge] %s 开始收桥：%d 根，%.2fs"),
			*GetName(), PendingBridgeCount, RetractDuration);
	}

	// 这个朝向一根桥都没有 / 全都已经收好了 -> 立刻进旋转，不空等。
	TryAdvancePhase();
}

void ALY_RotatingBridge::EnterRotating()
{
	SetPhase(ELY_BridgePhase::Rotating);

	StartYaw = FRotator::NormalizeAxis(GetActorRotation().Yaw);
	RotateElapsed = 0.f;

	// 没有旋转时间就直接就位，一帧都不 Tick。
	if (RotateDuration <= KINDA_SMALL_NUMBER || FMath::IsNearlyZero(YawDelta))
	{
		FRotator Rotation = GetActorRotation();
		Rotation.Yaw = FRotator::NormalizeAxis(StartYaw + YawDelta);
		SetActorRotation(Rotation);

		CurrentStep = TargetStep;
		YawDelta = 0.f;
		AdvancePhase();
		return;
	}

	if (bDebugRotatingBridge)
	{
		UE_LOG(LogTemp, Log, TEXT("[LY|RotatingBridge] %s 开始旋转：%.1f 度，%.2fs"),
			*GetName(), YawDelta, RotateDuration);
	}

	SetActorTickEnabled(true);
}

void ALY_RotatingBridge::EnterGrowing()
{
	PendingBridgeCount = 0;
	SetPhase(ELY_BridgePhase::Growing);

	if (const FLY_BridgeStep* Step = FindStep(CurrentStep))
	{
		bEnteringPhase = true;
		for (ALY_LightPath* Path : Step->Paths)
		{
			if (!Path)
			{
				continue;
			}

			// 已经亮着、又没在动 -> 不要重播（重播会先把你看到的桥闪一下）。
			if (Path->IsShownTarget() && !Path->IsBusy())
			{
				continue;
			}

			BindPath(Path);
			++PendingBridgeCount;
			Path->GrowIn(GrowDuration);
		}
		bEnteringPhase = false;
	}

	if (bDebugRotatingBridge)
	{
		UE_LOG(LogTemp, Log, TEXT("[LY|RotatingBridge] %s 开始长桥：%d 根，%.2fs"),
			*GetName(), PendingBridgeCount, GrowDuration);
	}

	TryAdvancePhase();
}

void ALY_RotatingBridge::EnterIdle()
{
	PendingBridgeCount = 0;
	SetActorTickEnabled(false);
	SetPhase(ELY_BridgePhase::Idle);

	// 桥全部长完（Idle 开始的这一刻）才切回玩家；混合播完才解锁输入。
	EndCameraShot();

	if (bDebugRotatingBridge)
	{
		UE_LOG(LogTemp, Log, TEXT("[LY|RotatingBridge] %s 序列结束，当前朝向 %d"), *GetName(), CurrentStep);
	}

	// 顺序上放在 Phase 变化之后：监听者收到时，读到的已经是干净的 Idle 状态。
	OnBridgeSequenceFinished.Broadcast(CurrentStep);
}

void ALY_RotatingBridge::BeginCameraShot(ACameraActor* ShotCamera)
{
	// 操控台没绑机位 / 没填机位 -> 只转盘：不切镜头，也不锁输入。
	if (!ShotCamera || bCameraShotActive)
	{
		return;
	}

	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	UWorld* World = GetWorld();
	if (!PC || !World)
	{
		return;
	}

	// 上一次「切回」的混合还没播完就又开了一次：取消解锁，继续锁着输入。
	World->GetTimerManager().ClearTimer(CameraUnlockTimer);

	ActiveShotCamera = ShotCamera;
	bCameraShotActive = true;
	LY_LockPlayerInputForShot(PC, LockedPawn);

	PC->SetViewTargetWithBlend(ShotCamera, CameraBlendIn, VTBlend_EaseInOut, 2.f);

	if (bDebugRotatingBridge)
	{
		UE_LOG(LogTemp, Log, TEXT("[LY|RotatingBridge] %s 切镜头 -> %s（%.2fs）"),
			*GetName(), *ShotCamera->GetName(), CameraBlendIn);
	}
}

void ALY_RotatingBridge::EndCameraShot()
{
	if (!bCameraShotActive)
	{
		return;
	}

	bCameraShotActive = false;
	ActiveShotCamera.Reset();

	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	UWorld* World = GetWorld();

	// 找不到目标也绝不能把输入锁死。
	if (!PC || !Pawn || !World)
	{
		LY_UnlockPlayerInputAfterShot(PC, LockedPawn);
		return;
	}

	// 不混合：直接切回，立刻解锁。
	if (CameraBlendOut <= KINDA_SMALL_NUMBER)
	{
		PC->SetViewTarget(Pawn);
		LY_UnlockPlayerInputAfterShot(PC, LockedPawn);
		return;
	}

	PC->SetViewTargetWithBlend(Pawn, CameraBlendOut, VTBlend_EaseInOut, 2.f);

	// 切回用的是 Pawn：混合期间 Pawn 还不能动，否则镜头在飞、人已经在走。
	TWeakObjectPtr<APlayerController> WeakPC(PC);
	FTimerDelegate UnlockDelegate = FTimerDelegate::CreateWeakLambda(this,
		[this, WeakPC]()
		{
			LY_UnlockPlayerInputAfterShot(WeakPC.Get(), LockedPawn);
		});

	World->GetTimerManager().SetTimer(CameraUnlockTimer, UnlockDelegate, CameraBlendOut, false);

	if (bDebugRotatingBridge)
	{
		UE_LOG(LogTemp, Log, TEXT("[LY|RotatingBridge] %s 切回玩家（%.2fs）"), *GetName(), CameraBlendOut);
	}
}

void ALY_RotatingBridge::AdvancePhase()
{
	switch (Phase)
	{
	case ELY_BridgePhase::Retracting:
		EnterRotating();
		break;

	case ELY_BridgePhase::Rotating:
		EnterGrowing();
		break;

	case ELY_BridgePhase::Growing:
		EnterIdle();
		break;

	default:
		// Idle：没有下一步。
		break;
	}
}

void ALY_RotatingBridge::TryAdvancePhase()
{
	// 启动阶段的过程里（bEnteringPhase = true）不许推进，交给调用点收尾时再试。
	if (bEnteringPhase)
	{
		return;
	}

	if (Phase == ELY_BridgePhase::Idle || PendingBridgeCount > 0)
	{
		return;
	}

	AdvancePhase();
}

const FLY_BridgeStep* ALY_RotatingBridge::FindStep(int32 StepIndex) const
{
	for (const FLY_BridgeStep& Step : BridgeSteps)
	{
		if (Step.StepIndex == StepIndex)
		{
			return &Step;
		}
	}

	return nullptr;
}

void ALY_RotatingBridge::BindPath(ALY_LightPath* Path)
{
	if (!Path)
	{
		return;
	}

	// AddUniqueDynamic：同一根桥被表里写两次也不会回调两次。
	Path->OnRetractFinished.AddUniqueDynamic(this, &ALY_RotatingBridge::HandlePathRetractFinished);
	Path->OnGrowFinished.AddUniqueDynamic(this, &ALY_RotatingBridge::HandlePathGrowFinished);
}

void ALY_RotatingBridge::HandlePathRetractFinished()
{
	// 不是「收桥」阶段收到的回调一律不理（例如上一轮残留的 Timer）。
	if (Phase != ELY_BridgePhase::Retracting)
	{
		return;
	}

	PendingBridgeCount = FMath::Max(0, PendingBridgeCount - 1);

	// Duration = 0 的桥会在 Retract() 里同步回调，这时还在 for 循环中：只减计数，不推进。
	if (bEnteringPhase)
	{
		return;
	}

	if (bDebugRotatingBridge)
	{
		UE_LOG(LogTemp, Log, TEXT("[LY|RotatingBridge] %s 收完一根，还剩 %d"), *GetName(), PendingBridgeCount);
	}

	if (PendingBridgeCount == 0)
	{
		AdvancePhase();
	}
}

void ALY_RotatingBridge::HandlePathGrowFinished()
{
	if (Phase != ELY_BridgePhase::Growing)
	{
		return;
	}

	PendingBridgeCount = FMath::Max(0, PendingBridgeCount - 1);

	if (bEnteringPhase)
	{
		return;
	}

	if (bDebugRotatingBridge)
	{
		UE_LOG(LogTemp, Log, TEXT("[LY|RotatingBridge] %s 长完一根，还剩 %d"), *GetName(), PendingBridgeCount);
	}

	if (PendingBridgeCount == 0)
	{
		AdvancePhase();
	}
}

void ALY_RotatingBridge::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// 只有 Rotating 这一段该 Tick；别的阶段被人为开了也立刻关掉。
	if (Phase != ELY_BridgePhase::Rotating)
	{
		SetActorTickEnabled(false);
		return;
	}

	RotateElapsed += DeltaSeconds;

	const float SafeDuration = FMath::Max(RotateDuration, KINDA_SMALL_NUMBER);
	const float Alpha = FMath::Clamp(RotateElapsed / SafeDuration, 0.f, 1.f);

	// SmoothStep：起步和收尾都软，中间快。改曲线只改这一行。
	const float Smooth = Alpha * Alpha * (3.f - 2.f * Alpha);

	const bool bFinished = (Alpha >= 1.f);

	FRotator Rotation = GetActorRotation();
	Rotation.Yaw = bFinished
		? FRotator::NormalizeAxis(StartYaw + YawDelta)
		: (StartYaw + YawDelta * Smooth);
	SetActorRotation(Rotation);

	if (!bFinished)
	{
		return;
	}

	SetActorTickEnabled(false);
	CurrentStep = TargetStep;
	YawDelta = 0.f;
	RotateElapsed = 0.f;

	AdvancePhase();
}

void ALY_RotatingBridge::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (auto* Respawn = ULY_RespawnComponent::Find(this)) Respawn->OnRespawnStarted.RemoveAll(this);
	InterruptCameraShot();
	Super::EndPlay(EndPlayReason);
}

void ALY_RotatingBridge::InterruptCameraShot()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(CameraUnlockTimer);
	}

	// 不管销毁在哪一段，都不能把玩家留在机位里、或把输入锁死。
	if (bCameraShotActive || LockedPawn.IsValid())
	{
		if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
		{
			if (APawn* Pawn = PC->GetPawn())
			{
				PC->SetViewTarget(Pawn);
			}

			LY_UnlockPlayerInputAfterShot(PC, LockedPawn);
		}
	}

	bCameraShotActive = false;
	LockedPawn.Reset();
	ActiveShotCamera.Reset();
}

bool ALY_RotatingBridge::CanInteract_Implementation(AActor* Interactor) const
{
	// 盘本身永远不能被玩家交互：控制它的是 M13 操控台（按钮可能长在别的盘边上）。
	return false;
}

FText ALY_RotatingBridge::GetInteractPrompt_Implementation(AActor* Interactor) const
{
	return FText::GetEmpty();
}
