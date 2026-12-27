#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFlow/LY_GameFlowTypes.h"
#include "LY_GameFlowManager.generated.h"

class ULY_GameFlowComponent;
class ULY_ChestComponent;
class ULY_ChestGuideComponent;
class ULY_ObjectiveComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FLY_FlowReady);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FLY_FlowStateChanged, ELY_FlowState, State);

/** 每个游戏世界手动放置一个实例。仅协调组件和跨系统规则。 */
UCLASS(Blueprintable)
class LIUYUNCAVEDEMO_API ALY_GameFlowManager : public AActor
{
	GENERATED_BODY()

public:
	ALY_GameFlowManager();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="LY|Chest")
	TObjectPtr<ULY_ChestComponent> ChestComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="LY|Chest")
	TObjectPtr<ULY_ChestGuideComponent> ChestGuideComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="LY|Objectives")
	TObjectPtr<ULY_ObjectiveComponent> ObjectiveComponent;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="LY|Flow")
	bool bAutoInitialize = true;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category="LY|Flow")
	ELY_FlowState FlowState = ELY_FlowState::Uninitialized;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category="LY|Flow")
	FString LastError;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="LY|Features")
	bool bEnableChests = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="LY|Features")
	bool bEnableChestGuide = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="LY|Features")
	bool bEnableObjectives = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="LY|Features")
	bool bEnableObjectiveGuide = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="LY|Features")
	bool bEnableRespawn = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="LY|Features")
	bool bEnableCompletion = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="LY|Debug")
	bool bShowFlowDebug = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="LY|Debug")
	bool bEnableDebugLog = false;

	UPROPERTY(BlueprintAssignable, Category="LY|Flow")
	FLY_FlowReady OnFlowReady;

	UPROPERTY(BlueprintAssignable, Category="LY|Flow")
	FLY_FlowStateChanged OnFlowStateChanged;

	/** BeginPlay 后可手动启动，重复调用不重复绑定。 */
	UFUNCTION(BlueprintCallable, Category="LY|Flow")
	void InitializeFlow();

	UFUNCTION(BlueprintCallable, Category="LY|Debug")
	void SetFlowDebugVisible(bool bVisible);

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& Event) override;
#endif

	UFUNCTION(BlueprintPure, Category="LY|Flow")
	ULY_GameFlowComponent* GetFlowComponent(ELY_FlowFeature Feature) const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	void CompleteFlow();

private:
	friend class ULY_GameFlowComponent;
	UPROPERTY(Transient)
	TArray<TObjectPtr<ULY_GameFlowComponent>> Modules;

	FTimerHandle SyncTimer;
	bool bCanStart = false;
	bool bEndingPlay = false;

	FString CollectAndValidate();
	void TryStartFlow();
	void SetState(ELY_FlowState NewState);
	void RefreshDebug() const;
};
