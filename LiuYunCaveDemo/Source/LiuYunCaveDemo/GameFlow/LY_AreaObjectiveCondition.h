#pragma once

#include "CoreMinimal.h"
#include "GameFlow/LY_ObjectiveCondition.h"
#include "LY_AreaObjectiveCondition.generated.h"

class AActor;
class ALY_ObjectiveTrigger;
class UPrimitiveComponent;
struct FHitResult;

/** 玩家胶囊进入当前任务指定的检测盒即完成。 */
UCLASS(BlueprintType, EditInlineNew, meta=(DisplayName="Reach Area"))
class LIUYUNCAVEDEMO_API ULY_Condition_ReachArea : public ULY_ObjectiveCondition
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="LY|Objective")
	TObjectPtr<ALY_ObjectiveTrigger> Trigger;

	virtual FString Validate_Implementation() const override;
	virtual bool IsSatisfied_Implementation() const override;
	virtual void StartListening_Implementation() override;
	virtual void StopListening_Implementation() override;

private:
	TWeakObjectPtr<ALY_ObjectiveTrigger> ListeningTrigger;

	UFUNCTION()
	void HandleEnter(UPrimitiveComponent* Component, AActor* Other, UPrimitiveComponent* OtherComp,
		int32 BodyIndex, bool bFromSweep, const FHitResult& Hit);
};
