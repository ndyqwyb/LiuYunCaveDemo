#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LY_TutorialPuzzleManager.generated.h"

class ALY_FirePillar;
class ULY_PuzzleRewardComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FLY_TutorialSolved);

/** ②号岛教学谜题。只监听指定方碑，奖励组件负责解封操控台。 */
UCLASS(Blueprintable)
class LIUYUNCAVEDEMO_API ALY_TutorialPuzzleManager : public AActor
{
	GENERATED_BODY()

public:
	ALY_TutorialPuzzleManager();

	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="LY|Tutorial")
	TObjectPtr<ALY_FirePillar> TutorialPillar;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="LY|Tutorial")
	TObjectPtr<ULY_PuzzleRewardComponent> PuzzleRewards;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="LY|Tutorial")
	bool bSolved = false;

	UPROPERTY(BlueprintAssignable, Category="LY|Tutorial")
	FLY_TutorialSolved OnSolved;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void HandleLit(bool bLit);
};
