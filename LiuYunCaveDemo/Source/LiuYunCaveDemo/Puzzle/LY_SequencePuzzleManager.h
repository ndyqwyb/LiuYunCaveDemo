#pragma once

#include "CoreMinimal.h"
#include "Core/LY_Types.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"
#include "LY_SequencePuzzleManager.generated.h"

class ALY_FirePillar;
class ULY_PuzzleRewardComponent;
class ACameraActor;
class APlayerController;
class APawn;
class ULY_PuzzleConfigDataAsset;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FLY_SequenceStateChanged, ELY_PuzzleState, State);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FLY_SequenceTimeChanged, float, Remaining);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FLY_SequenceRoundEvent, int32, Round);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FLY_SequenceFlashEvent, int32, Index);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FLY_SequenceEvent);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(FLY_ChallengeStarted, int32, Round, int32, TotalRounds, int32, TargetCount, float, TimeLimit);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FLY_SequenceProgress, int32, RemainingCount, int32, TargetCount);

UCLASS(Blueprintable)
class LIUYUNCAVEDEMO_API ALY_SequencePuzzleManager : public AActor
{
	GENERATED_BODY()

public:
	ALY_SequencePuzzleManager();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LY|Puzzle")
	TObjectPtr<ULY_PuzzleRewardComponent> PuzzleRewards;

	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "LY|Puzzle")
	TArray<TObjectPtr<ALY_FirePillar>> Pillars;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LY|Puzzle")
	TObjectPtr<ULY_PuzzleConfigDataAsset> PuzzleConfig;

	/** 关卡中对准五根方碑的演示机位。 */
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "LY|Puzzle")
	TObjectPtr<ACameraActor> ShotCamera;

	/** 与封印蓝图的解封动画时长一致。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "LY|Puzzle", meta = (ClampMin = "0", Units = "s"))
	float SealReleaseDuration = 1.f;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "LY|Puzzle")
	ELY_PuzzleState PuzzleState = ELY_PuzzleState::Sealed;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "LY|Puzzle")
	int32 CompletedRounds = 0;

	UFUNCTION(BlueprintPure, Category = "LY|Puzzle")
	bool CanStartRound() const;

	/** 开关每次只启动一轮。 */
	UFUNCTION(BlueprintCallable, Category = "LY|Puzzle")
	bool StartPuzzle();

	UFUNCTION(BlueprintPure, Category = "LY|Puzzle")
	float GetRemainingTime() const;

	UPROPERTY(BlueprintAssignable, Category = "LY|Puzzle")
	FLY_SequenceStateChanged OnPuzzleStateChanged;

	UPROPERTY(BlueprintAssignable, Category = "LY|Puzzle")
	FLY_SequenceTimeChanged OnCountdownTick;

	UPROPERTY(BlueprintAssignable, Category = "LY|Puzzle")
	FLY_ChallengeStarted OnChallengeStarted;

	UPROPERTY(BlueprintAssignable, Category = "LY|Puzzle")
	FLY_SequenceProgress OnProgressChanged;

	UPROPERTY(BlueprintAssignable, Category = "LY|Puzzle")
	FLY_SequenceEvent OnSequenceStarted;

	/** 参数是方碑的 MechIndex，从 1 开始。 */
	UPROPERTY(BlueprintAssignable, Category = "LY|Puzzle")
	FLY_SequenceFlashEvent OnPillarFlashing;

	/** 轮次从 1 开始，对应宝箱 1、2、3。 */
	UPROPERTY(BlueprintAssignable, Category = "LY|Puzzle")
	FLY_SequenceRoundEvent OnRoundComplete;

	UPROPERTY(BlueprintAssignable, Category = "LY|Puzzle")
	FLY_SequenceEvent OnPuzzleFailed;

	UPROPERTY(BlueprintAssignable, Category = "LY|Puzzle")
	FLY_SequenceEvent OnRoundSealed;

	UPROPERTY(BlueprintAssignable, Category = "LY|Puzzle")
	FLY_SequenceEvent OnPuzzleCompleted;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	bool HasValidSetup() const;
	void InitializePillars();
	void SetState(ELY_PuzzleState NewState);
	void SetPillarsSealed(bool bSealed);
	void BeginDemonstration();
	void ReturnCamera();
	void RestorePlayer();
	void ShowNextPillar();
	void EndFlash();
	void AcceptInput();
	void OnPillarPressed(ALY_FirePillar* Pillar);
	void LockPillarInput();
	void UpdateCountdown();
	void OnCountdownExpired();
	void FinishRound(bool bSuccess);
	void SealAfterSuccess();
	void ClearTimers();

	TArray<int32> Sequence;
	int32 Cursor = 0;
	bool bReady = false;
	TWeakObjectPtr<APlayerController> ShotController;
	TWeakObjectPtr<APawn> LockedPawn;
	TWeakObjectPtr<AActor> PreviousView;
	FTimerHandle PlaybackTimer;
	FTimerHandle ExpiryTimer;
	FTimerHandle DisplayTimer;
};
