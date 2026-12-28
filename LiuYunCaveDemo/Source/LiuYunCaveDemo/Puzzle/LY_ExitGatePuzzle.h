#pragma once

#include "CoreMinimal.h"
#include "Core/LY_Types.h"
#include "Puzzle/LY_Puzzle.h"
#include "LY_ExitGatePuzzle.generated.h"

class ALY_Chest;
class ALY_MechanicBase;
class UBoxComponent;
class UStaticMeshComponent;
class UMaterialInterface;

/** 门底中心为原点，沿局部 X 轴通行。开门与进入是两个独立事件。 */
UCLASS(Blueprintable)
class LIUYUNCAVEDEMO_API ALY_ExitGatePuzzle : public ALY_Puzzle
{
	GENERATED_BODY()
public:
	ALY_ExitGatePuzzle();

	/** 所有指定宝箱开启后放行。空数组开局放行，空引用或重复引用视作配置错误。 */
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="LY|Gate")
	TArray<TObjectPtr<ALY_Chest>> RequiredChests;

	UPROPERTY(VisibleInstanceOnly, Transient, BlueprintReadOnly, Category="LY|Gate")
	bool bIsOpen = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="LY|Gate")
	TObjectPtr<UBoxComponent> EntranceTrigger;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="LY|Gate")
	TObjectPtr<UStaticMeshComponent> Blocker;

#if WITH_EDITOR
	/** 只影响当前 PIE 世界，不修改关卡配置。 */
	UFUNCTION(CallInEditor, Category="LY|Debug", meta=(DisplayName="PIE Open Next Chest (开启下一个所需宝箱)"))
	void TestOpenNextChest();
#endif

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="LY|Gate")
	TObjectPtr<UStaticMeshComponent> LeftPost;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="LY|Gate")
	TObjectPtr<UStaticMeshComponent> RightPost;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="LY|Gate")
	TObjectPtr<UStaticMeshComponent> Lintel;

	UPROPERTY(EditDefaultsOnly, Category="LY|Gate")
	TObjectPtr<UMaterialInterface> OpenMaterial;

private:
	UFUNCTION()
	void HandleChestState(ALY_MechanicBase* Chest, ELY_MechanicState State);

	UFUNCTION()
	void HandleEntry(UPrimitiveComponent* Component, AActor* Other, UPrimitiveComponent* OtherComp,
		int32 BodyIndex, bool bFromSweep, const FHitResult& Hit);

	void TryOpen();
	void UnbindChests();
};
