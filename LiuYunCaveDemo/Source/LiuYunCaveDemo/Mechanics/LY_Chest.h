#pragma once

#include "CoreMinimal.h"
#include "Mechanics/LY_MechanicBase.h"
#include "LY_Chest.generated.h"

class ALY_Chest;
class UBoxComponent;
class UChildActorComponent;
class UStaticMeshComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FLY_ChestEvent, ALY_Chest*, Chest);

/** InitialState：Dormant 封印，Available 可开，Completed 已开。宝箱 4 直接设为 Available。 */
UCLASS(Blueprintable)
class LIUYUNCAVEDEMO_API ALY_Chest : public ALY_MechanicBase
{
	GENERATED_BODY()

public:
	ALY_Chest();

	UFUNCTION(BlueprintCallable, Category = "LY|Chest")
	void Unlock();

	UFUNCTION(BlueprintCallable, Category = "LY|Chest")
	void Open();

	UFUNCTION(BlueprintPure, Category = "LY|Chest")
	bool IsOpened() const { return GetMechanicState() == ELY_MechanicState::Completed; }

	UFUNCTION(BlueprintPure, Category = "LY|Chest")
	bool IsUnlocked() const { return GetMechanicState() == ELY_MechanicState::Available || IsOpened(); }

	/** 仅在运行中解锁时通知。初始化指引时用 IsUnlocked 和 IsOpened 查询。 */
	UPROPERTY(BlueprintAssignable, Category = "LY|Chest")
	FLY_ChestEvent OnChestUnlocked;

	/** 只在首次开箱时通知，可供流程总控计数。 */
	UPROPERTY(BlueprintAssignable, Category = "LY|Chest")
	FLY_ChestEvent OnChestOpened;

	virtual void Interact_Implementation(AActor* Interactor) override;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LY|Chest")
	TObjectPtr<UStaticMeshComponent> ChestBody;

	/** 蓝图用 Timeline 驱动相对旋转 Roll，关闭 0 度，开启 -100 度。 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LY|Chest")
	TObjectPtr<UStaticMeshComponent> ChestLid;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LY|Chest")
	TObjectPtr<UBoxComponent> BodyBox;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LY|Chest")
	TObjectPtr<UBoxComponent> InteractionBox;

	/** 在蓝图里指定 BP_LY_Seal。 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "LY|Chest")
	TObjectPtr<UChildActorComponent> Seal;

private:
	UFUNCTION()
	void HandleChestState(ALY_MechanicBase* Mechanic, ELY_MechanicState NewState);

	void SyncChest(bool bInstant);
};
