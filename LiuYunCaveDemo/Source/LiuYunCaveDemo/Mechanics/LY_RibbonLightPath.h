#pragma once

#include "CoreMinimal.h"
#include "Mechanics/LY_LightPath.h"
#include "LY_RibbonLightPath.generated.h"

class UProceduralMeshComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;

/** V2 光桥。原点是转盘侧桥口，另一端用局部坐标指定。 */
UCLASS(Abstract, Blueprintable)
class LIUYUNCAVEDEMO_API ALY_RibbonLightPath : public ALY_LightPath
{
	GENERATED_BODY()

public:
	ALY_RibbonLightPath();

	virtual void OnConstruction(const FTransform& Transform) override;

	/** BP 的生长和回收事件分别传入目标 1 和 0。 */
	UFUNCTION(BlueprintCallable, Category="LY|Ribbon")
	void AnimateWipe(float Target, float Duration);

	UFUNCTION(BlueprintPure, Category="LY|Ribbon")
	float GetCurrentWipe() const { return CurrentWipe; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="LY|Ribbon")
	TObjectPtr<UProceduralMeshComponent> Ribbon;

	/** 拖动远端菱形手柄调整跨度、方向和落差，单位 cm。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="LY|Ribbon", meta=(MakeEditWidget=true))
	FVector EndOffset = FVector(1400, 0, 455);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="LY|Ribbon", meta=(ClampMin="20", ClampMax="2000", Units="cm"))
	float WidthCm = 240.f;

	/** 两端转为水平的程度。0 保持线性，1 时在桥口放平。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="LY|Ribbon", meta=(ClampMin="0", ClampMax="1"))
	float EndEase = 1.f;

	/** 额外拱高，负值时下垂。陡坡会限制拱高。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="LY|Ribbon", meta=(Units="cm"))
	float ArchCm = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="LY|Ribbon")
	TObjectPtr<UMaterialInterface> RibbonMaterial;

	/** 仅预览。游戏开始后改由父类的 Start Shown 和转盘驱动。 */
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="LY|Ribbon", meta=(ClampMin="0", ClampMax="1"))
	float PreviewWipe = 1.f;

private:
	void BuildRibbon();
	void SetWipe(float Value);
	void AdvanceWipe();

	UFUNCTION()
	void SyncWalkable(UPrimitiveComponent* ChangedComponent);

	UFUNCTION()
	void FinishWipe();

	UPROPERTY(Transient, DuplicateTransient)
	TObjectPtr<UMaterialInstanceDynamic> ActiveMaterial;

	FTimerHandle WipeTimer;
	double StartTime = 0;
	float CurrentWipe = 1.f;
	float StartWipe = 1.f;
	float EndWipe = 1.f;
	float WipeDuration = 0.f;
};
