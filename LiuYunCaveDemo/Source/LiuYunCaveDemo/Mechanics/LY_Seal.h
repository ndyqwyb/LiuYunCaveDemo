#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LY_Seal.generated.h"

class UStaticMeshComponent;

/** 方碑、宝箱共用的封印表现。宿主负责交互规则，只把目标状态交给封印。 */
UCLASS(Blueprintable)
class LIUYUNCAVEDEMO_API ALY_Seal : public AActor
{
	GENERATED_BODY()

public:
	ALY_Seal();

	UFUNCTION(BlueprintCallable, Category = "LY|Seal")
	void ActivateSeal();

	UFUNCTION(BlueprintCallable, Category = "LY|Seal")
	void ReleaseSeal(bool bPlayDissolve = true);

	/** 跳过动画，直接同步到指定状态。也可用于中断正在播放的动画。 */
	UFUNCTION(BlueprintCallable, Category = "LY|Seal")
	void SetInstant(bool bActive);

protected:
	virtual void BeginPlay() override;

	/** 在 BP_LY_Seal 中指定环形网格和材质。独立根节点便于只放大环带。 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LY|Seal")
	TObjectPtr<UStaticMeshComponent> SealRing;

	/** 目标状态。解封动画播放期间已经为 false。 */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "LY|Seal")
	bool bIsActive = false;

	/** 蓝图先停止旧 Timeline，再按 bInstant 决定直接设置终值或播放动画。 */
	UFUNCTION(BlueprintImplementableEvent, Category = "LY|Seal")
	void OnSealVisuals(bool bActive, bool bInstant);

private:
	void ApplySealState(bool bActive, bool bInstant);

	bool bHasInitialState = false;
	bool bVisualsReady = false;
};
