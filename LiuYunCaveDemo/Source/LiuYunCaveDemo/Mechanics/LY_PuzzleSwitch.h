#pragma once

#include "CoreMinimal.h"
#include "Mechanics/LY_MechanicBase.h"
#include "LY_PuzzleSwitch.generated.h"

class ALY_SequencePuzzleManager;

/** 每轮交互一次，是否可用由关联的谜题总控决定。 */
UCLASS(Blueprintable)
class LIUYUNCAVEDEMO_API ALY_PuzzleSwitch : public ALY_MechanicBase
{
	GENERATED_BODY()

public:
	ALY_PuzzleSwitch();

	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "LY|Puzzle")
	TObjectPtr<ALY_SequencePuzzleManager> PuzzleManager;

	virtual bool CanInteract_Implementation(AActor* Interactor) const override;
	virtual void Interact_Implementation(AActor* Interactor) override;
};
