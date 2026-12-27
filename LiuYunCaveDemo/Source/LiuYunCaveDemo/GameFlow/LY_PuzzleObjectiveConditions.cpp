#include "GameFlow/LY_PuzzleObjectiveConditions.h"
#include "Puzzle/LY_SequencePuzzleManager.h"
#include "Puzzle/LY_ToggleRingPuzzleManager.h"
#include "Puzzle/LY_TutorialPuzzleManager.h"

FString ULY_Condition_TutorialSolved::Validate_Implementation() const
{
	return IsValid(Puzzle) ? FString() : TEXT("Missing tutorial puzzle manager");
}

bool ULY_Condition_TutorialSolved::IsSatisfied_Implementation() const
{
	return IsValid(Puzzle) && Puzzle->bSolved;
}

void ULY_Condition_TutorialSolved::StartListening_Implementation()
{
	if (IsValid(Puzzle)) Puzzle->OnSolved.AddUniqueDynamic(this, &ULY_Condition_TutorialSolved::HandleSolved);
}

void ULY_Condition_TutorialSolved::StopListening_Implementation()
{
	if (IsValid(Puzzle)) Puzzle->OnSolved.RemoveDynamic(this, &ULY_Condition_TutorialSolved::HandleSolved);
}

void ULY_Condition_TutorialSolved::HandleSolved()
{
	NotifySatisfied();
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

FString ULY_Condition_SequenceCompleted::Validate_Implementation() const
{
	return IsValid(Puzzle) ? FString() : TEXT("Missing sequence puzzle manager");
}

bool ULY_Condition_SequenceCompleted::IsSatisfied_Implementation() const
{
	return IsValid(Puzzle) && Puzzle->PuzzleState == ELY_PuzzleState::AllComplete;
}

void ULY_Condition_SequenceCompleted::StartListening_Implementation()
{
	if (IsValid(Puzzle)) Puzzle->OnPuzzleCompleted.AddUniqueDynamic(this, &ULY_Condition_SequenceCompleted::HandleCompleted);
}

void ULY_Condition_SequenceCompleted::StopListening_Implementation()
{
	if (IsValid(Puzzle)) Puzzle->OnPuzzleCompleted.RemoveDynamic(this, &ULY_Condition_SequenceCompleted::HandleCompleted);
}

void ULY_Condition_SequenceCompleted::HandleCompleted()
{
	NotifySatisfied();
}

FString ULY_Condition_RingSolved::Validate_Implementation() const
{
	return IsValid(Puzzle) ? FString() : TEXT("Missing ring puzzle manager");
}

bool ULY_Condition_RingSolved::IsSatisfied_Implementation() const
{
	return IsValid(Puzzle) && Puzzle->bSolved;
}

void ULY_Condition_RingSolved::StartListening_Implementation()
{
	if (IsValid(Puzzle)) Puzzle->OnSolved.AddUniqueDynamic(this, &ULY_Condition_RingSolved::HandleSolved);
}

void ULY_Condition_RingSolved::StopListening_Implementation()
{
	if (IsValid(Puzzle)) Puzzle->OnSolved.RemoveDynamic(this, &ULY_Condition_RingSolved::HandleSolved);
}

void ULY_Condition_RingSolved::HandleSolved()
{
	NotifySatisfied();
}
