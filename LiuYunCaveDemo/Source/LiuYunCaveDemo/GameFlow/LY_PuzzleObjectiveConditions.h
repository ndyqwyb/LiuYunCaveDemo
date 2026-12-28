#pragma once

#include "CoreMinimal.h"
#include "Core/LY_Types.h"
#include "GameFlow/LY_ObjectiveCondition.h"
#include "LY_PuzzleObjectiveConditions.generated.h"

class ALY_SequencePuzzleManager;
class ALY_Puzzle;

/** 任意谜题完成。可指定 ALY_Puzzle 的 C++ 或蓝图子类实例。 */
UCLASS(BlueprintType, EditInlineNew, meta=(DisplayName="Puzzle Solved"))
class LIUYUNCAVEDEMO_API ULY_Condition_PuzzleSolved : public ULY_ObjectiveCondition
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="LY|Objective")
	TObjectPtr<ALY_Puzzle> Puzzle;

	virtual FString Validate_Implementation() const override;
	virtual bool IsSatisfied_Implementation() const override;
	virtual void StartListening_Implementation() override;
	virtual void StopListening_Implementation() override;

private:
	UFUNCTION()
	void HandleSolved();
};

/** 顺序谜题已接受挑战请求，进入解除封印阶段时就完成。 */
UCLASS(BlueprintType, EditInlineNew, meta=(DisplayName="Challenge Started"))
class LIUYUNCAVEDEMO_API ULY_Condition_ChallengeStarted : public ULY_ObjectiveCondition
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="LY|Objective")
	TObjectPtr<ALY_SequencePuzzleManager> Puzzle;

	virtual FString Validate_Implementation() const override;
	virtual bool IsSatisfied_Implementation() const override;
	virtual void StartListening_Implementation() override;
	virtual void StopListening_Implementation() override;

private:
	UFUNCTION()
	void HandleStateChanged(ELY_PuzzleState State);
};
