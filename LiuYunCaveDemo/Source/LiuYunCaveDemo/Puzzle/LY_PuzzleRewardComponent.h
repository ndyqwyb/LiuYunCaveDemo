#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "TimerManager.h"
#include "LY_PuzzleRewardComponent.generated.h"

class ALY_Chest;
class ALY_BridgeConsole;
class ACameraActor;

/** 顺序谜题逐轮解封宝箱，环形谜题和教学谜题共用奖励镜头。 */
UCLASS()
class LIUYUNCAVEDEMO_API ULY_PuzzleRewardComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	/** 顺序谜题按顺序填宝箱 1、2、3，环形谜题只填宝箱 5。 */
	UPROPERTY(EditInstanceOnly, EditFixedSize, BlueprintReadOnly, Category="LY|Rewards",
		meta=(EditCondition="!IsTutorialReward()", EditConditionHides))
	TArray<TObjectPtr<ALY_Chest>> RewardChests;

	/** 开局锁定，环形谜题或教学谜题解开后永久解锁。 */
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="LY|Rewards",
		meta=(EditCondition="IsRingReward() || IsTutorialReward()", EditConditionHides))
	TObjectPtr<ALY_BridgeConsole> RewardConsole;

	/** 镜头到位后解封操控台，环形谜题还会同时解封宝箱。留空时直接解封。 */
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="LY|Rewards",
		meta=(EditCondition="IsRingReward() || IsTutorialReward()", EditConditionHides))
	TObjectPtr<ACameraActor> RewardCamera;

	/** 切入和切回各自的时长，单位秒。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="LY|Rewards",
		meta=(EditCondition="IsRingReward() || IsTutorialReward()", EditConditionHides, ClampMin="0.0", Units="s"))
	float RewardBlendTime = 0.8f;

	/** 从解封开始到切回玩家前的停留时长，单位秒。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="LY|Rewards",
		meta=(EditCondition="IsRingReward() || IsTutorialReward()", EditConditionHides, ClampMin="0.0", Units="s"))
	float RewardHoldTime = 2.f;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	bool IsRingReward() const;
	UFUNCTION()
	bool IsTutorialReward() const;

	UFUNCTION()
	void UnlockRound(int32 Round);
	UFUNCTION()
	void OnPuzzleSolved();

	void RevealRewards();
	void ReturnToPlayer();
	void InterruptShot();
	void FinishShot();

	FTimerHandle ShotTimer;
	TWeakObjectPtr<APlayerController> ShotController;
	TWeakObjectPtr<APawn> LockedPawn;
	bool bRewardStarted = false;
	bool bRevealed = false;
};
