#pragma once

#include "CoreMinimal.h"
#include "Mechanics/LY_MechanicBase.h"
#include "LY_BridgeConsole.generated.h"

class ALY_RotatingBridge;
class ACameraActor;
class UBoxComponent;
class UChildActorComponent;
class UMaterialInterface;
class UStaticMesh;
class UStaticMeshComponent;

/** 固定岛上的操作台。每次请求把本台的机位传给目标盘。 */
UCLASS(Blueprintable)
class LIUYUNCAVEDEMO_API ALY_BridgeConsole : public ALY_MechanicBase
{
	GENERATED_BODY()

public:
	ALY_BridgeConsole();

	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="LY|Console")
	TObjectPtr<ALY_RotatingBridge> TargetBridge;

	/** 从开始收桥拍到伸桥结束。留空时不切镜。 */
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="LY|Console")
	TObjectPtr<ACameraActor> ShotCamera;

	/** 供奖励来源在开局同步状态，兼容两边 BeginPlay 顺序。 */
	void InitializeRewardLock(bool bLocked);

	UFUNCTION(BlueprintCallable, Category="LY|Console")
	void Unlock();

	virtual bool CanInteract_Implementation(AActor* Interactor) const override;
	virtual void Interact_Implementation(AActor* Interactor) override;
	virtual TArray<FText> GetInteractOptions_Implementation(AActor* Interactor) const override;
	virtual bool InteractOption_Implementation(AActor* Interactor, int32 OptionIndex) override;

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="LY|Console")
	TObjectPtr<UStaticMeshComponent> ConsoleMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="LY|Console")
	TObjectPtr<UBoxComponent> InteractionBox;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="LY|Console")
	TObjectPtr<UBoxComponent> BodyBox;

	/** 在 BP_LY_BridgeConsole 中指定 BP_LY_Seal，显示状态由操控台控制。 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="LY|Console")
	TObjectPtr<UChildActorComponent> Seal;

	UPROPERTY(EditDefaultsOnly, Category="LY|Console")
	TObjectPtr<UStaticMesh> ConsoleModel;

	UPROPERTY(EditDefaultsOnly, Category="LY|Console")
	TObjectPtr<UMaterialInterface> LockedMaterial;

private:
	UFUNCTION()
	void HandleState(ALY_MechanicBase* Mechanic, ELY_MechanicState State);

	void UpdateAppearance(bool bAvailable);
};
