#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LY_ObjectiveTrigger.generated.h"

class APawn;
class UBoxComponent;

/** 用 Box Extent 调整范围。只有当前子任务监听时才启用碰撞。 */
UCLASS(Blueprintable)
class LIUYUNCAVEDEMO_API ALY_ObjectiveTrigger : public AActor
{
	GENERATED_BODY()

public:
	ALY_ObjectiveTrigger();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="LY|Objective")
	TObjectPtr<UBoxComponent> Box;

	/** 运行时显示正在监听的区域边界，便于调整摆放。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="LY|Debug")
	bool bShowTriggerDebug = false;

	bool ContainsPlayer(const APawn* Pawn) const;
	void SetListening(bool bEnabled);

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& Event) override;
#endif
};
