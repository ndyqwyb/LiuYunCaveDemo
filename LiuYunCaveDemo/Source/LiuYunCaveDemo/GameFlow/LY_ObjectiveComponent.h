#pragma once

#include "CoreMinimal.h"
#include "GameFlow/LY_GameFlowComponent.h"
#include "LY_ObjectiveComponent.generated.h"

class ACameraActor;
class APawn;
class APlayerController;
class ULY_ObjectiveCondition;

USTRUCT(BlueprintType)
struct LIUYUNCAVEDEMO_API FLY_Objective
{
	GENERATED_BODY()

	/** 唯一标识。执行顺序只取决于在数组中的位置。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Basic")
	FName ObjectiveID;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Basic")
	FText ObjectiveName;

	UPROPERTY(EditAnywhere, Instanced, BlueprintReadOnly, Category="Completion")
	TObjectPtr<ULY_ObjectiveCondition> Condition;

	/** 可选。可直接指定机关，或使用 TargetPoint。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Guide")
	TObjectPtr<AActor> GuideTarget;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Guide", meta=(Units="cm"))
	FVector GuideOffset = FVector::ZeroVector;

	/** 可选的任务开始镜头。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Camera")
	TObjectPtr<ACameraActor> CameraActor;

	/** 整个任务期间使用同一个安全点。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Respawn")
	TObjectPtr<AActor> RespawnPoint;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FLY_ObjectiveEvent, FName, ObjectiveID);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FLY_AllObjectivesCompleted);

/** 顺序主线。每次只绑定一项，完成后解绑并推进，不轮询场景机关。 */
UCLASS(BlueprintType)
class LIUYUNCAVEDEMO_API ULY_ObjectiveComponent : public ULY_GameFlowComponent
{
	GENERATED_BODY()

public:
	ULY_ObjectiveComponent();

	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="LY|Objectives", meta=(TitleProperty="{ObjectiveID}  {ObjectiveName}"))
	TArray<FLY_Objective> Objectives;

	/** 已经满足的任务直接完成，不发激活事件。 */
	UPROPERTY(BlueprintAssignable, Category="LY|Objectives")
	FLY_ObjectiveEvent OnObjectiveActivated;

	UPROPERTY(BlueprintAssignable, Category="LY|Objectives")
	FLY_ObjectiveEvent OnObjectiveCompleted;

	UPROPERTY(BlueprintAssignable, Category="LY|Objectives")
	FLY_AllObjectivesCompleted OnAllObjectivesCompleted;

	UFUNCTION(BlueprintPure, Category="LY|Objectives")
	bool GetCurrentObjective(FLY_Objective& Objective) const;

	UFUNCTION(BlueprintPure, Category="LY|Objectives")
	FName GetCurrentObjectiveID() const;

	UFUNCTION(BlueprintPure, Category="LY|Objectives")
	int32 GetCurrentObjectiveIndex() const { return ActiveIndex; }

	UFUNCTION(BlueprintPure, Category="LY|Objectives")
	AActor* GetLastRespawnPoint() const { return Steps.IsEmpty() ? nullptr : Steps.Last().RespawnPoint.Get(); }

	UFUNCTION(BlueprintPure, Category="LY|Objectives")
	int32 GetTotalObjectiveCount() const { return Steps.Num(); }

	UFUNCTION(BlueprintPure, Category="LY|Objectives")
	int32 GetCompletedObjectiveCount() const { return CompletedIDs.Num(); }

	UFUNCTION(BlueprintPure, Category="LY|Objectives")
	TArray<FName> GetCompletedObjectiveIDs() const { return CompletedIDs; }

	UFUNCTION(BlueprintPure, Category="LY|Objectives")
	bool IsObjectiveCompleted(FName ObjectiveID) const { return CompletedIDs.Contains(ObjectiveID); }

	UFUNCTION(BlueprintPure, Category="LY|Objectives")
	bool AreAllObjectivesCompleted() const { return Steps.Num() > 0 && CompletedIDs.Num() == Steps.Num(); }

protected:
	virtual FString ValidateConfiguration() const override;
	virtual void InitializeFlow() override;
	virtual void StartFlow() override;
	virtual void ShutdownFlow() override;
	virtual FString GetDebugSummary() const override;

private:
	UPROPERTY(Transient)
	TArray<FLY_Objective> Steps;

	TArray<FName> CompletedIDs;
	TWeakObjectPtr<APlayerController> Controller;
	int32 ActiveIndex = INDEX_NONE;
	bool bAdvancing = false;
	bool bSatisfied = false;

	void Advance();
	void HandleSatisfied();
	void ListenToCurrent();
	void StopCurrentCondition();
	void HandlePawnChanged(APawn* NewPawn);
};
