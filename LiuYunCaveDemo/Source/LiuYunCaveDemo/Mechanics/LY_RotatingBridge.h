// LY_RotatingBridge.h
// 旋转光桥 —— 一段「能转 90° 的桥面平台」。转的时候它伸出去的桥先收回，转完再按新朝向长出来。
// 依据：03_机关设计规格.md 的 3.3；2026-12 用户确认（见 DevLog M5）。
//
// 它管的是什么？
//   桥（ALY_LightPath）只知道「长 / 收 / 好了没有」，不知道自己在哪个朝向上、旁边是哪台盘。
//   到底哪个朝向有哪几根桥、什么时候收、什么时候长 —— 全在这里。
//
// 一条序列（严格串行，不允许收回和生长并行）：
//   Idle
//     -> Retracting  当前朝向的桥全部收回（远端先灭）
//     -> Rotating    盘自身转 StepAngle（SmoothStep 插值，只在这段时间开 Tick）
//     -> Growing     新朝向的桥全部长出（近端先亮）
//     -> Idle
//
// 三条纪律：
//   1. 桥永远不跟着盘转 —— 桥是世界空间里提前摆好的独立 Actor，只有显隐。
//      四个朝向的桥全写在关卡实例的 BridgeSteps 里，查表，不做任何运行时几何检测。
//   2. 盘不能被玩家直接交互：控制它的是 M13 操控台（按钮可能长在别的盘边上）。
//      所以这里 CanInteract 恒为 false。
//   3. 盘之间互不认识。③转的时候 ⑤ 完全不知道，也不需要知道 —— 它们的桥不重叠。

#pragma once

#include "CoreMinimal.h"
#include "Mechanics/LY_MechanicBase.h"
#include "LY_RotatingBridge.generated.h"

class ALY_LightPath;
class ACameraActor;
class APawn;

/** 旋转桥当前处在序列的哪一段。蓝图 / UI 可以读它做提示或音效。 */
UENUM(BlueprintType)
enum class ELY_BridgePhase : uint8
{
	Idle       UMETA(DisplayName = "空闲"),
	Retracting UMETA(DisplayName = "收桥中"),
	Rotating   UMETA(DisplayName = "旋转中"),
	Growing    UMETA(DisplayName = "长桥中")
};

/**
 * 一个朝向对应的一组桥。
 * StepIndex 是本盘内部的局部编号（0 = 开局朝向，每转一步 +1），跟别的盘无关。
 */
USTRUCT(BlueprintType)
struct FLY_BridgeStep
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LY|RotatingBridge")
	int32 StepIndex = 0;

	/**
	 * 这个朝向上「应该显示」的桥。
	 * 其它朝向的桥在关卡里同样存在，只是 bStartShown = false 隐藏着。
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "LY|RotatingBridge")
	TArray<TObjectPtr<ALY_LightPath>> Paths;
};

/** 阶段变化（Retracting -> Rotating -> Growing -> Idle），逻辑层监听 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FLY_OnBridgePhaseChanged, ELY_BridgePhase, NewPhase);

/** 一步走完（桥也长完了）。参数是转完之后的朝向编号 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FLY_OnBridgeSequenceFinished, int32, NewStepIndex);

UCLASS(Blueprintable)
class LIUYUNCAVEDEMO_API ALY_RotatingBridge : public ALY_MechanicBase
{
	GENERATED_BODY()

public:
	ALY_RotatingBridge();

	// ---------------- 唯一入口 ----------------

	/**
	 * 转一步。
	 * Direction > 0 = 顺时针（俯视），< 0 = 逆时针；只认方向，不认大小。
	 *
	 * ShotCamera 是「这一次旋转从哪个机位看」，由发起旋转的操控台（M13）传进来。
	 *   传 nullptr = 这次不切镜头，只转盘 —— 转盘自己不保存任何默认机位。
	 *   机位只对这一次序列有效，下一次 RotateStep 会重新赋值。
	 *
	 * 序列进行中调用会被直接拒绝（不打断、不排队、不叠加）。
	 * 返回 true 表示这次请求被接受了。
	 */
	UFUNCTION(BlueprintCallable, Category = "LY|RotatingBridge")
	bool RotateStep(int32 Direction, ACameraActor* ShotCamera = nullptr);

	// ---------------- 查询 ----------------

	UFUNCTION(BlueprintPure, Category = "LY|RotatingBridge")
	ELY_BridgePhase GetBridgePhase() const { return Phase; }

	/** 当前朝向编号（0 ~ NumSteps-1）。旋转过程中返回的还是转之前的编号 */
	UFUNCTION(BlueprintPure, Category = "LY|RotatingBridge")
	int32 GetCurrentStepIndex() const { return CurrentStep; }

	UFUNCTION(BlueprintPure, Category = "LY|RotatingBridge")
	bool IsSequenceRunning() const { return Phase != ELY_BridgePhase::Idle; }

	/** 这个盘一圈分几步，由 StepAngle 算出来（90° -> 4 步） */
	UFUNCTION(BlueprintPure, Category = "LY|RotatingBridge")
	int32 GetNumSteps() const;

	// ---------------- 事件 ----------------

	UPROPERTY(BlueprintAssignable, Category = "LY|RotatingBridge")
	FLY_OnBridgePhaseChanged OnBridgePhaseChanged;

	/** 一步走完、新朝向的桥也长完了 */
	UPROPERTY(BlueprintAssignable, Category = "LY|RotatingBridge")
	FLY_OnBridgeSequenceFinished OnBridgeSequenceFinished;

	// ---------------- 表现钩子（蓝图实现，C++ 不写美术代码）----------------

	/** 蓝图在这里放卡位声、转盘音效、光效。只读阶段，绝不改状态 */
	UFUNCTION(BlueprintImplementableEvent, Category = "LY|RotatingBridge")
	void OnBridgePhaseChangedVisuals(ELY_BridgePhase NewPhase);

	// ---------------- 交互（恒为 false） ----------------
	// 注意：这两个是接口函数，只做 override，不要加 UFUNCTION，否则反射冲突。

	virtual bool CanInteract_Implementation(AActor* Interactor) const override;
	virtual FText GetInteractPrompt_Implementation(AActor* Interactor) const override;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// ---------------- 可调参数（关卡实例里改，不要改 BP Class Defaults）----------------

	/** 一步转多少度。90 -> 一圈 4 个朝向 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LY|RotatingBridge|Params",
		meta = (ClampMin = "1.0", ClampMax = "180.0"))
	float StepAngle = 90.f;

	/** 桥收回用时（秒） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LY|RotatingBridge|Params", meta = (ClampMin = "0.0"))
	float RetractDuration = 3.f;

	/** 盘旋转用时（秒） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LY|RotatingBridge|Params", meta = (ClampMin = "0.0"))
	float RotateDuration = 1.f;

	/** 桥生长用时（秒） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LY|RotatingBridge|Params", meta = (ClampMin = "0.0"))
	float GrowDuration = 3.f;

	/** 切到旋转机位的混合时长（秒）。只在本次旋转带了机位时生效 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LY|RotatingBridge|Params", meta = (ClampMin = "0.0"))
	float CameraBlendIn = 0.8f;

	/** 切回玩家相机的混合时长（秒）。混合播完才解锁输入 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LY|RotatingBridge|Params", meta = (ClampMin = "0.0"))
	float CameraBlendOut = 1.0f;

	/** 开局朝向编号 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LY|RotatingBridge|Params")
	int32 InitialStepIndex = 0;

	/**
	 * 朝向 -> 桥清单。填在关卡里的每台盘实例上（每台盘的桥都不一样）。
	 * StepIndex 用 0..NumSteps-1；某个朝向没有桥就留个空 Paths，或者干脆不写这一项。
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LY|RotatingBridge|Params")
	TArray<FLY_BridgeStep> BridgeSteps;

	/** 打开后会在输出日志里打每一段的起止，排查用 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LY|RotatingBridge|Params")
	bool bDebugRotatingBridge = false;

private:
	// ---------------- 阶段 ----------------
	void EnterRetracting();
	void EnterRotating();
	void EnterGrowing();
	void EnterIdle();

	void AdvancePhase();
	void TryAdvancePhase();

	/** 统一改阶段：先广播逻辑事件 OnBridgePhaseChanged，再调蓝图表现钩子 */
	void SetPhase(ELY_BridgePhase NewPhase);

	// ---------------- 镜头 ----------------
	// 机位由操控台随命令传进来，转盘不存默认机位：没传 = 不切镜头、也不锁输入。
	// 切入时机 = 收回一开始；切回时机 = 桥全部长完（Idle），切回混合播完才解锁输入。

	void BeginCameraShot(ACameraActor* ShotCamera);
	void EndCameraShot();
	void InterruptCameraShot();

	// ---------------- 工具 ----------------
	const FLY_BridgeStep* FindStep(int32 StepIndex) const;
	void BindPath(ALY_LightPath* Path);

	/** 桥的「收完了」回调 */
	UFUNCTION()
	void HandlePathRetractFinished();

	/** 桥的「长完了」回调 */
	UFUNCTION()
	void HandlePathGrowFinished();

	// ---------------- 运行时 ----------------

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LY|RotatingBridge", meta = (AllowPrivateAccess = "true"))
	ELY_BridgePhase Phase = ELY_BridgePhase::Idle;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LY|RotatingBridge", meta = (AllowPrivateAccess = "true"))
	int32 CurrentStep = 0;

	/** 这一步要转到哪 */
	int32 TargetStep = 0;

	/** 这一步要转多少度（带符号，-90 / +90） */
	float YawDelta = 0.f;

	/** 还有几根桥没给出「收完 / 长完」 */
	int32 PendingBridgeCount = 0;

	/**
	 * 正在启动某个阶段。
	 * 因为 Duration = 0 的桥会当场同步广播「完成」，如果不管，就会在循环还没跑完的时候
	 * 把阶段推进掉。这个旗标让那些同步回调只减计数、不推进阶段。
	 */
	bool bEnteringPhase = false;

	/** 旋转用的插值进度 */
	float RotateElapsed = 0.f;
	float StartYaw = 0.f;

	/** 本次旋转带的机位；序列结束就清掉 */
	TWeakObjectPtr<ACameraActor> ActiveShotCamera;

	/** 本盘是否正占着镜头（= 切出去了，还没切回来） */
	bool bCameraShotActive = false;

	/** 锁输入时被 DisableInput 的那个 Pawn；解锁要成对还给同一个 Pawn */
	TWeakObjectPtr<APawn> LockedPawn;

	/** 「切回混合播完再解锁输入」用的 Timer */
	FTimerHandle CameraUnlockTimer;
};
