#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"
#include "LY_ToggleRingPuzzleManager.generated.h"

class ALY_FirePillar;
class ULY_PuzzleRewardComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FLY_RingPillarToggled, int32, PillarNumber);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FLY_RingSolved);

/** ⑩号岛联动谜题。玩家只能点亮暗柱，左右邻柱随之翻转。 */
UCLASS(Blueprintable)
class LIUYUNCAVEDEMO_API ALY_ToggleRingPuzzleManager : public AActor
{
	GENERATED_BODY()

public:
	ALY_ToggleRingPuzzleManager();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LY|ToggleRing")
	TObjectPtr<ULY_PuzzleRewardComponent> PuzzleRewards;

	/** 按环上的顺序填入六根不同的方碑。下标 0、2、4 开局点亮，首尾相邻。 */
	UPROPERTY(EditInstanceOnly, EditFixedSize, BlueprintReadOnly, Category = "LY|ToggleRing")
	TArray<TObjectPtr<ALY_FirePillar>> RingPillars;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "LY|ToggleRing")
	bool bSolved = false;

	/** 三根方碑都更新后广播。PillarNumber 是玩家所点方碑的环上序号（1～6）。 */
	UPROPERTY(BlueprintAssignable, Category = "LY|ToggleRing")
	FLY_RingPillarToggled OnPillarToggled;

	/** 全亮后只广播一次，由 PuzzleRewards 处理奖励镜头与解封。 */
	UPROPERTY(BlueprintAssignable, Category = "LY|ToggleRing")
	FLY_RingSolved OnSolved;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	static constexpr int32 RingSize = 6;
	void InitializeRing();
	void OnPillarPressed(ALY_FirePillar* Pillar);
	void RefreshInput();
	FTimerHandle InitializeTimer;
};
