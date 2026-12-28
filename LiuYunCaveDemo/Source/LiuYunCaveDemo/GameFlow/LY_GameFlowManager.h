#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFlow/LY_GameFlowTypes.h"
#include "LY_GameFlowManager.generated.h"

class ULY_CompletionComponent;
class ULY_RespawnComponent;
class UUserWidget;
class ULY_GameFlowComponent;
class ULY_ChestComponent;
class ULY_ChestGuideComponent;
class ULY_ObjectiveComponent;
class ULY_ObjectiveGuideComponent;
DECLARE_MULTICAST_DELEGATE(FLY_GuideVisibilityChanged);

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

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="LY|Objectives")
	TObjectPtr<ULY_ObjectiveGuideComponent> ObjectiveGuideComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="LY|Respawn")
	TObjectPtr<ULY_RespawnComponent> RespawnComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="LY|Completion")
	TObjectPtr<ULY_CompletionComponent> CompletionComponent;

#if WITH_EDITOR
	UFUNCTION(CallInEditor, Category="LY|Debug", meta=(DisplayName="PIE Test Completion (测试结算)"))
	void TestCompletion();

	UFUNCTION(CallInEditor, Category="LY|Debug", meta=(DisplayName="PIE Test Respawn (测试重生)"))
	void TestRespawn();
#endif

	void SetRespawnHidden(bool bHideGuides);
	FLY_GuideVisibilityChanged OnGuideVisibilityChanged;
	void SetTimedChallengeVisible(UUserWidget* Source, bool bVisible);
	bool AreGuidesSuppressed() const { return FlowState == ELY_FlowState::Completed || bRespawnHidden || !VisibleTimers.IsEmpty(); }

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

#if WITH_EDITORONLY_DATA
	/** 从 1 开始，按 Objectives 数组顺序。仅限 PIE，不参与打包，启用重生时同步定位，机关状态不变。越界时从头开始。 */
	UPROPERTY(EditInstanceOnly, NonPIEDuplicateTransient, Category="LY|Debug", meta=(ClampMin="1", DisplayName="PIE Start Objective (从第几项子任务开始)", EditCondition="bEnableObjectives"))
	int32 PIEStartObjective = 1;
#endif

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
	friend class ULY_CompletionComponent;
	UPROPERTY(Transient)
	TArray<TObjectPtr<ULY_GameFlowComponent>> Modules;

	TSet<TWeakObjectPtr<UUserWidget>> VisibleTimers;
	bool bRespawnHidden = false;
	FTimerHandle SyncTimer;
	bool bCanStart = false;
	bool bEndingPlay = false;

	FString CollectAndValidate();
	void TryStartFlow();
	void SetState(ELY_FlowState NewState);
	void RefreshDebug() const;
};
