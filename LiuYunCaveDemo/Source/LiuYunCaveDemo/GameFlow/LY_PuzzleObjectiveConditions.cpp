#include "GameFlow/LY_PuzzleObjectiveConditions.h"
#include "Puzzle/LY_SequencePuzzleManager.h"
#include "Puzzle/LY_Puzzle.h"

FString ULY_Condition_PuzzleSolved::Validate_Implementation() const
{
	return IsValid(Puzzle) ? FString() : TEXT("Missing puzzle");
}

bool ULY_Condition_PuzzleSolved::IsSatisfied_Implementation() const
{
	return IsValid(Puzzle) && Puzzle->IsPuzzleSolved();
}

void ULY_Condition_PuzzleSolved::StartListening_Implementation()
{
	if (IsValid(Puzzle)) Puzzle->OnPuzzleSolved.AddUniqueDynamic(this, &ULY_Condition_PuzzleSolved::HandleSolved);
}

void ULY_Condition_PuzzleSolved::StopListening_Implementation()
{
	if (IsValid(Puzzle)) Puzzle->OnPuzzleSolved.RemoveDynamic(this, &ULY_Condition_PuzzleSolved::HandleSolved);
}

void ULY_Condition_PuzzleSolved::HandleSolved()
{
	if (IsSatisfied()) NotifySatisfied();
}

FString ULY_Condition_ChallengeStarted::Validate_Implementation() const
{
	return IsValid(Puzzle) ? FString() : TEXT("Missing sequence puzzle manager");
}

bool ULY_Condition_ChallengeStarted::IsSatisfied_Implementation() const
{
	// 两轮之间会回到 Sealed，此时已完成的轮次仍能证明挑战开始过。
	return IsValid(Puzzle) && (Puzzle->CompletedRounds > 0 || Puzzle->PuzzleState != ELY_PuzzleState::Sealed);
}

void ULY_Condition_ChallengeStarted::StartListening_Implementation()
{
	if (IsValid(Puzzle)) Puzzle->OnPuzzleStateChanged.AddUniqueDynamic(this, &ULY_Condition_ChallengeStarted::HandleStateChanged);
}

void ULY_Condition_ChallengeStarted::StopListening_Implementation()
{
	if (IsValid(Puzzle)) Puzzle->OnPuzzleStateChanged.RemoveDynamic(this, &ULY_Condition_ChallengeStarted::HandleStateChanged);
}

void ULY_Condition_ChallengeStarted::HandleStateChanged(ELY_PuzzleState State)
{
	// OnChallengeStarted 要等到演示结束，任务应在交互成功时立即推进。
	if (State == ELY_PuzzleState::ReleasingSeal) NotifySatisfied();
}
