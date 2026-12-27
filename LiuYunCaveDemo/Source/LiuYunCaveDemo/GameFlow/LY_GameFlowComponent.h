#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameFlow/LY_GameFlowTypes.h"
#include "LY_GameFlowComponent.generated.h"

class ALY_GameFlowManager;

/** 由所属总控统一调度。子类在构造函数中指定 Feature，不在 BeginPlay 推进流程。 */
UCLASS(Abstract, BlueprintType)
class LIUYUNCAVEDEMO_API ULY_GameFlowComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	ULY_GameFlowComponent();

	UFUNCTION(BlueprintPure, Category="LY|Flow")
	ALY_GameFlowManager* GetFlowManager() const;

	ELY_FlowFeature GetFeature() const { return Feature; }

protected:
	ELY_FlowFeature Feature = ELY_FlowFeature::Count;

	/** 返回非空错误原因会阻止整个流程启动。 */
	virtual FString ValidateConfiguration() const { return {}; }
	virtual void InitializeFlow() {}
	virtual void SyncInitialState() {}
	virtual void StartFlow() {}
	virtual void ShutdownFlow() {}
	virtual FString GetDebugSummary() const { return {}; }

	/** 等待异步机关时在 InitializeFlow 中设置，收到就绪事件后取消等待。 */
	void SetWaitingForSource(bool bWaiting);
	void RefreshFlowDebug() const;

private:
	friend class ALY_GameFlowManager;
	bool bWaitingForSource = false;
};
