#include "Puzzle/LY_TutorialPuzzleManager.h"

#include "Mechanics/LY_FirePillar.h"
#include "Puzzle/LY_PuzzleRewardComponent.h"

ALY_TutorialPuzzleManager::ALY_TutorialPuzzleManager()
{
	PuzzleRewards = CreateDefaultSubobject<ULY_PuzzleRewardComponent>(TEXT("PuzzleRewards"));
}

void ALY_TutorialPuzzleManager::BeginPlay()
{
	Super::BeginPlay();
	if (!IsValid(TutorialPillar))
	{
		UE_LOG(LogTemp, Warning, TEXT("%s: TutorialPillar is missing."), *GetName());
		return;
	}

	TutorialPillar->OnLitChanged.AddUniqueDynamic(this, &ALY_TutorialPuzzleManager::HandleLit);
	HandleLit(TutorialPillar->IsLit());
}

void ALY_TutorialPuzzleManager::HandleLit(bool bLit)
{
	if (bLit && !bSolved)
	{
		bSolved = true;
		OnSolved.Broadcast();
	}
}

void ALY_TutorialPuzzleManager::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (IsValid(TutorialPillar))
	{
		TutorialPillar->OnLitChanged.RemoveDynamic(this, &ALY_TutorialPuzzleManager::HandleLit);
	}
	Super::EndPlay(EndPlayReason);
}
