#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LY_Puzzle.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FLY_PuzzleSolved);

/** 所有谜题共享的最终完成状态。阶段、轮次和奖励由子类管理。 */
UCLASS(Abstract, Blueprintable)
class LIUYUNCAVEDEMO_API ALY_Puzzle : public AActor
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category="LY|Puzzle")
	FLY_PuzzleSolved OnPuzzleSolved;

	UFUNCTION(BlueprintPure, Category="LY|Puzzle")
	bool IsPuzzleSolved() const { return bSolved; }

protected:
	/** 子类满足最终条件时调用。先更新状态，再通知监听者，重复调用无效。 */
	UFUNCTION(BlueprintCallable, Category="LY|Puzzle", meta=(BlueprintProtected))
	void MarkPuzzleSolved();

private:
	friend class FLYObjectiveFlowTest;

	UPROPERTY(VisibleInstanceOnly, Transient, Category="LY|Puzzle")
	bool bSolved = false;
};
