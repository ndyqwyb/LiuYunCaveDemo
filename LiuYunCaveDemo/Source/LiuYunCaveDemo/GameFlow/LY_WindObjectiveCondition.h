#pragma once

#include "CoreMinimal.h"
#include "GameFlow/LY_ObjectiveCondition.h"
#include "LY_WindObjectiveCondition.generated.h"

class ALY_PlayerCharacter;
class ALY_WindField;

/** 只在本地玩家实际进入指定风场时满足。 */
UCLASS(BlueprintType, EditInlineNew, meta=(DisplayName="Enter Wind Field"))
class LIUYUNCAVEDEMO_API ULY_Condition_EnterWindField : public ULY_ObjectiveCondition
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="LY|Objective")
	TObjectPtr<ALY_WindField> WindField;

	virtual FString Validate_Implementation() const override;
	virtual bool IsSatisfied_Implementation() const override;
	virtual void StartListening_Implementation() override;
	virtual void StopListening_Implementation() override;

private:
	TWeakObjectPtr<ALY_PlayerCharacter> ListeningPlayer;

	UFUNCTION()
	void HandleEnteredWindField(ALY_WindField* Field);
};
