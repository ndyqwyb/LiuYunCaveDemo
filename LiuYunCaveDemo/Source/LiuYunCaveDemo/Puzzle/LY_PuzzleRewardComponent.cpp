#include "Puzzle/LY_PuzzleRewardComponent.h"

#include "Mechanics/LY_Chest.h"
#include "Puzzle/LY_SequencePuzzleManager.h"
#include "Puzzle/LY_ToggleRingPuzzleManager.h"

void ULY_PuzzleRewardComponent::BeginPlay()
{
	Super::BeginPlay();

	if (auto* Sequence = Cast<ALY_SequencePuzzleManager>(GetOwner()))
	{
		Sequence->OnRoundComplete.AddUniqueDynamic(this, &ULY_PuzzleRewardComponent::UnlockRound);
	}
	else if (auto* Ring = Cast<ALY_ToggleRingPuzzleManager>(GetOwner()))
	{
		Ring->OnSolved.AddUniqueDynamic(this, &ULY_PuzzleRewardComponent::UnlockRing);
	}
}

void ULY_PuzzleRewardComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (auto* Sequence = Cast<ALY_SequencePuzzleManager>(GetOwner()))
	{
		Sequence->OnRoundComplete.RemoveDynamic(this, &ULY_PuzzleRewardComponent::UnlockRound);
	}
	else if (auto* Ring = Cast<ALY_ToggleRingPuzzleManager>(GetOwner()))
	{
		Ring->OnSolved.RemoveDynamic(this, &ULY_PuzzleRewardComponent::UnlockRing);
	}
	Super::EndPlay(EndPlayReason);
}

void ULY_PuzzleRewardComponent::UnlockRound(int32 Round)
{
	if (Round < 1 || !RewardChests.IsValidIndex(Round - 1) || !IsValid(RewardChests[Round - 1]))
	{
		UE_LOG(LogTemp, Warning, TEXT("%s: No reward chest assigned for round %d."), *GetNameSafe(GetOwner()), Round);
		return;
	}
	RewardChests[Round - 1]->Unlock();
}

void ULY_PuzzleRewardComponent::UnlockRing()
{
	UnlockRound(1);
}
