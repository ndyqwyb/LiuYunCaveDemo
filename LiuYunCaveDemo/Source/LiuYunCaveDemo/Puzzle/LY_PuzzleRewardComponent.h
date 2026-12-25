#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "LY_PuzzleRewardComponent.generated.h"

class ALY_Chest;

/** 监听所属谜题的成功事件。只负责解封，开箱仍由玩家交互触发。 */
UCLASS()
class LIUYUNCAVEDEMO_API ULY_PuzzleRewardComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	/** 按通关顺序填写。顺序谜题填宝箱 1、2、3，环形谜题只填宝箱 5。 */
	UPROPERTY(EditInstanceOnly, EditFixedSize, BlueprintReadOnly, Category = "LY|Rewards")
	TArray<TObjectPtr<ALY_Chest>> RewardChests;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void UnlockRound(int32 Round);

	UFUNCTION()
	void UnlockRing();
};
