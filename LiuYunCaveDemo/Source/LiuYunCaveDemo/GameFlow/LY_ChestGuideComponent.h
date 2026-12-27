#pragma once

#include "CoreMinimal.h"
#include "Core/LY_Types.h"
#include "GameFlow/LY_GameFlowComponent.h"
#include "LY_ChestGuideComponent.generated.h"

class ALY_Chest;
class ULY_ChestComponent;
class ULY_ChestGuideWidget;

/** 候选来自宝箱进度事件。按角色位置选目标，按当前镜头投影。 */
UCLASS(BlueprintType)
class LIUYUNCAVEDEMO_API ULY_ChestGuideComponent : public ULY_GameFlowComponent
{
	GENERATED_BODY()

public:
	ULY_ChestGuideComponent();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="LY|Chest Guide")
	TSubclassOf<ULY_ChestGuideWidget> GuideWidgetClass;

	/** 新目标至少比当前目标近这么多时才切换。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="LY|Chest Guide", meta=(ClampMin="0", Units="cm"))
	float SwitchBufferDistance = 50.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="LY|Chest Guide", meta=(Units="cm"))
	float MarkerHeight = 125.f;

	/** 屏幕边缘到图标中心的距离，单位为 UMG 布局单位。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="LY|Chest Guide", meta=(ClampMin="44"))
	float EdgePadding = 68.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="LY|Chest Guide", meta=(ClampMin="0", Units="s"))
	float SwitchFadeTime = 0.15f;

	UFUNCTION(BlueprintPure, Category="LY|Chest Guide")
	ALY_Chest* GetGuideTarget() const;

	UFUNCTION(BlueprintPure, Category="LY|Chest Guide")
	int32 GetCandidateCount() const { return Candidates.Num(); }

protected:
	virtual FString ValidateConfiguration() const override;
	virtual void InitializeFlow() override;
	virtual void SyncInitialState() override;
	virtual void StartFlow() override;
	virtual void ShutdownFlow() override;
	virtual FString GetDebugSummary() const override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* TickFunction) override;

private:
	UFUNCTION()
	void HandleChestChanged(int32 ChestID, ALY_Chest* ChestActor, ELY_MechanicState CurrentState);

	void UpdateTick();
	void HideMarker();
	int32 ChooseTarget(const FVector& Origin) const;

	UPROPERTY(Transient)
	TObjectPtr<ULY_ChestComponent> Chests;

	UPROPERTY(Transient)
	TObjectPtr<ULY_ChestGuideWidget> Guide;

	TMap<int32, TWeakObjectPtr<ALY_Chest>> Candidates;
	int32 TargetID = INDEX_NONE;
	TWeakObjectPtr<ALY_Chest> Displayed;
	bool bStarted = false;
	float Alpha = 0.f;
};
