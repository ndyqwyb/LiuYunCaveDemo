#include "Puzzle/LY_Puzzle.h"

void ALY_Puzzle::MarkPuzzleSolved()
{
	if (bSolved) return;
	bSolved = true;
	OnPuzzleSolved.Broadcast();
}
