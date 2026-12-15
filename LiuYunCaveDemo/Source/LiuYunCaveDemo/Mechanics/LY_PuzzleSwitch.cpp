#include "Mechanics/LY_PuzzleSwitch.h"

#include "Mechanics/LY_SequencePuzzleManager.h"

ALY_PuzzleSwitch::ALY_PuzzleSwitch()
{
	bOneShot = false;
	InteractPrompt = NSLOCTEXT("LY", "StartSequenceChallenge", "按 E 开始挑战");
}

bool ALY_PuzzleSwitch::CanInteract_Implementation(AActor* Interactor) const
{
	return Super::CanInteract_Implementation(Interactor) &&
		IsValid(PuzzleManager) && PuzzleManager->CanStartRound();
}

void ALY_PuzzleSwitch::Interact_Implementation(AActor* Interactor)
{
	if (CanInteract_Implementation(Interactor))
	{
		PuzzleManager->StartPuzzle();
	}
}
