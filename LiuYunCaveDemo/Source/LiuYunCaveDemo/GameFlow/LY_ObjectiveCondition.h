#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "LY_ObjectiveCondition.generated.h"

class APawn;
class ULY_ObjectiveComponent;

/** 在任务数组内选择条件类并编辑参数。只有当前任务的条件会监听事件。 */
UCLASS(Abstract, BlueprintType, Blueprintable, EditInlineNew, DefaultToInstanced)
class LIUYUNCAVEDEMO_API ULY_ObjectiveCondition : public UObject
{
	GENERATED_BODY()

public:
	virtual UWorld* GetWorld() const override;

	/** 空字符串表示配置有效。校验时不读取进度或绑定事件。 */
	UFUNCTION(BlueprintNativeEvent, Category="LY|Objective")
	FString Validate() const;
	virtual FString Validate_Implementation() const { return {}; }

	/** 只在轮到此任务时检查当前状态。 */
	UFUNCTION(BlueprintNativeEvent, Category="LY|Objective")
	bool IsSatisfied() const;
	virtual bool IsSatisfied_Implementation() const { return false; }

	UFUNCTION(BlueprintNativeEvent, Category="LY|Objective")
	void StartListening();
	virtual void StartListening_Implementation() {}

	UFUNCTION(BlueprintNativeEvent, Category="LY|Objective")
	void StopListening();
	virtual void StopListening_Implementation() {}

protected:
	UFUNCTION(BlueprintPure, Category="LY|Objective")
	APawn* GetPlayerPawn() const;

	/** 仅当前正在监听的条件可以推进任务。 */
	UFUNCTION(BlueprintCallable, Category="LY|Objective")
	void NotifySatisfied();

private:
	friend class ULY_ObjectiveComponent;
	FSimpleDelegate OnSatisfied;
};
