#pragma once

#include "CoreMinimal.h"
#include "Core/LY_Types.h"
#include "GameFlow/LY_ObjectiveCondition.h"
#include "LY_PuzzleObjectiveConditions.generated.h"

class ALY_SequencePuzzleManager;
class ALY_ToggleRingPuzzleManager;
class ALY_TutorialPuzzleManager;

/** 指定教学方碑谜题已完成。 */
UCLASS(BlueprintType, EditInlineNew, meta=(DisplayName="Tutorial Solved"))
class LIUYUNCAVEDEMO_API ULY_Condition_TutorialSolved : public ULY_ObjectiveCondition
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="LY|Objective")
	TObjectPtr<ALY_TutorialPuzzleManager> Puzzle;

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

/** 顺序谜题所有轮次都已通过。 */
UCLASS(BlueprintType, EditInlineNew, meta=(DisplayName="Sequence Completed"))
class LIUYUNCAVEDEMO_API ULY_Condition_SequenceCompleted : public ULY_ObjectiveCondition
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
	void HandleCompleted();
};

/** 指定环形方碑谜题已完成。 */
UCLASS(BlueprintType, EditInlineNew, meta=(DisplayName="Ring Solved"))
class LIUYUNCAVEDEMO_API ULY_Condition_RingSolved : public ULY_ObjectiveCondition
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="LY|Objective")
	TObjectPtr<ALY_ToggleRingPuzzleManager> Puzzle;

	virtual FString Validate_Implementation() const override;
	virtual bool IsSatisfied_Implementation() const override;
	virtual void StartListening_Implementation() override;
	virtual void StopListening_Implementation() override;

private:
	UFUNCTION()
	void HandleSolved();
};
