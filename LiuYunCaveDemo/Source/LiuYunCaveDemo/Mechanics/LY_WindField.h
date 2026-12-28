#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/LY_Types.h"
#include "LY_WindField.generated.h"

class UBoxComponent;
class ALY_Chest;
class ALY_MechanicBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FLY_WindStateChanged, bool, bActive);

/** 原点放在风柱底面中心。指定宝箱全部开启后自动激活。 */
UCLASS(Blueprintable)
class ALY_WindField : public AActor
{
	GENERATED_BODY()

public:
	ALY_WindField();
	virtual void PostRegisterAllComponents() override;
	virtual void OnConstruction(const FTransform& Transform) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="LY|Wind")
	TObjectPtr<UBoxComponent> Volume;

	/** Attach visuals authored at radius 100 and height 100 with origin at the base. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="LY|Wind")
	TObjectPtr<USceneComponent> ColumnVisuals;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="LY|Wind", meta=(ClampMin="1"))
	float FieldRadius = 400.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="LY|Wind", meta=(ClampMin="1"))
	float ColumnHeight = 1050.f;

	/** 气流在悬停高度上方额外延伸的距离，仅影响表现。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="LY|Wind", meta=(ClampMin="0", Units="cm"))
	float VisualTopExtension = 400.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="LY|Wind", meta=(ClampMin="1"))
	float RiseSpeed = 600.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="LY|Wind", meta=(ClampMin="0"))
	float CeilingTolerance = 30.f;

	/** 留空则开局激活。全部实际开箱后激活，仅解除封印不算。 */
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="LY|Wind")
	TArray<TObjectPtr<ALY_Chest>> RequiredChests;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category="LY|Wind")
	bool bIsActive = false;

	/** 运行中激活时的视觉淡入时长，0 表示立即显示。开局已激活时跳过。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="LY|Wind", meta=(ClampMin="0", Units="s"))
	float ActivationFadeDuration = 1.5f;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category="LY|Wind")
	float ActivationAlpha = 0.f;

#if WITH_EDITOR
	UFUNCTION(CallInEditor, Category="LY|Debug", meta=(DisplayName="PIE Replay Wind Fade (重播风场淡入)"))
	void ReplayWindFade();
#endif

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="LY|Wind", meta=(ClampMin="1"))
	float RisingHorizontalSpeed = 200.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="LY|Wind", meta=(ClampMin="0"))
	float EntryBlendTime = .2f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="LY|Wind", meta=(ClampMin="0"))
	float ExitMargin = 15.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="LY|Wind", meta=(ClampMin="0"))
	float BottomMargin = 100.f;

	bool ContainsCenter(const FVector& Center, bool bAlreadyInside) const;

	UPROPERTY(BlueprintAssignable, Category="LY|Wind")
	FLY_WindStateChanged OnWindStateChanged;

	UFUNCTION(BlueprintCallable, Category="LY|Wind")
	void SetFieldActive(bool bNewActive);

	UFUNCTION(BlueprintPure, Category="LY|Wind")
	double GetCeilingWorldZ() const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	bool AreRequiredChestsOpened() const;

	UFUNCTION()
	void HandleChestState(ALY_MechanicBase* Mechanic, ELY_MechanicState NewState);

	void UpdateVisualScale();
	void ApplyFieldState(bool bNewActive, bool bFadeIn);
	void UpdateWindEffects(bool bFadeIn);
	void UpdateFade();
	void SetActivationAlpha(float Alpha);
	double FadeStartTime = 0;
	FTimerHandle FadeTimer;
	void RefreshOccupants();

#if WITH_EDITORONLY_DATA
	UPROPERTY()
	TObjectPtr<class USplineComponent> Preview;
#endif

	UFUNCTION()
	void HandleEnter(UPrimitiveComponent* Component, AActor* Other, UPrimitiveComponent* OtherComp,
		int32 BodyIndex, bool bFromSweep, const FHitResult& Hit);

	UFUNCTION()
	void HandleExit(UPrimitiveComponent* Component, AActor* Other, UPrimitiveComponent* OtherComp, int32 BodyIndex);
};
