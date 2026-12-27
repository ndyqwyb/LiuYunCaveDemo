#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LY_WindField.generated.h"

class UBoxComponent;
class ACameraActor;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FLY_WindStateChanged, bool, bActive);

/** 原点放在风柱底面中心。关卡总控累计开四箱后激活。 */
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

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="LY|Wind")
	bool bIsActive = false;

	/** Optional activation shot for the flow manager. */
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="LY|Wind")
	TObjectPtr<ACameraActor> ActivationCamera;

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
	void UpdateVisualScale();
	void UpdateWindEffects();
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
