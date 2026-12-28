#pragma once

#include "CoreMinimal.h"
#include "GameFlow/LY_GameFlowComponent.h"
#include "LY_ObjectiveGuideComponent.generated.h"

class ULY_ObjectiveComponent;
class ULY_ObjectiveGuideWidget;

UCLASS(BlueprintType)
class LIUYUNCAVEDEMO_API ULY_ObjectiveGuideComponent : public ULY_GameFlowComponent
{
	GENERATED_BODY()

public:
	ULY_ObjectiveGuideComponent();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="LY|Objective Guide")
	TSubclassOf<ULY_ObjectiveGuideWidget> GuideWidgetClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="LY|Objective Guide", meta=(ClampMin="44"))
	float EdgePadding = 120.f;

	/** 主线菱形尺寸（UMG 布局单位）。同步缩放聚焦、闪光和箭头。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="LY|Objective Guide", meta=(ClampMin="1", UIMin="24", UIMax="72"))
	float MarkerSize = 46.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="LY|Objective Guide")
	bool bEnableGlow = true;

	UFUNCTION(BlueprintPure, Category="LY|Objective Guide")
	AActor* GetGuideTarget() const { return Target.Get(); }

protected:
	virtual FString ValidateConfiguration() const override;
	virtual void StartFlow() override;
	virtual void ShutdownFlow() override;
	virtual FString GetDebugSummary() const override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* TickFunction) override;

private:
	UFUNCTION()
	void SelectObjective(FName ID);
	UFUNCTION()
	void ClearObjective();
	void UpdateVisibility();

	UPROPERTY(Transient)
	TObjectPtr<ULY_ObjectiveComponent> Objectives;
	UPROPERTY(Transient)
	TObjectPtr<ULY_ObjectiveGuideWidget> Guide;

	TWeakObjectPtr<AActor> Target;
	FVector Offset = FVector::ZeroVector;
	bool bPendingReveal = false;
};
