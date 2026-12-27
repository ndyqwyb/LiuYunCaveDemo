#pragma once

#include "CoreMinimal.h"
#include "Core/LY_Types.h"
#include "GameFlow/LY_GameFlowComponent.h"
#include "LY_ChestComponent.generated.h"

class ALY_Chest;

USTRUCT(BlueprintType)
struct LIUYUNCAVEDEMO_API FLY_RegisteredChest
{
	GENERATED_BODY()

	/** 关卡内唯一的正整数，允许跳号和重排。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="LY|Chest", meta=(ClampMin="1"))
	int32 ChestID = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="LY|Chest")
	TObjectPtr<ALY_Chest> ChestActor;

	/** 仅在解封且未开启期间参与最近目标选择。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="LY|Chest")
	bool bEnableGuide = true;

	/** 关闭时仍记录开箱进度，可独立选择是否指引。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="LY|Chest")
	bool bRequiredForCompletion = true;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FLY_ChestStateChanged, int32, ChestID, ALY_Chest*, ChestActor, ELY_MechanicState, CurrentState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FLY_ChestProgressChanged, int32, OpenedCount, int32, TotalCount);

/** 关卡总控下唯一的宝箱登记表。宝箱自身负责解封和开启。 */
UCLASS(BlueprintType)
class LIUYUNCAVEDEMO_API ULY_ChestComponent : public ULY_GameFlowComponent
{
	GENERATED_BODY()

public:
	ULY_ChestComponent();

	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="LY|Chest", meta=(TitleProperty="ID {ChestID}  {ChestActor}"))
	TArray<FLY_RegisteredChest> RegisteredChests;

	UPROPERTY(BlueprintAssignable, Category="LY|Chest")
	FLY_ChestStateChanged OnChestStateChanged;

	/** 初始同步完成后发送一次，之后仅在开启新宝箱时发送。 */
	UPROPERTY(BlueprintAssignable, Category="LY|Chest")
	FLY_ChestProgressChanged OnChestProgressChanged;

	UFUNCTION(BlueprintPure, Category="LY|Chest")
	int32 GetTotalChestCount() const { return Registry.Num(); }

	UFUNCTION(BlueprintPure, Category="LY|Chest")
	int32 GetOpenedChestCount() const { return OpenedIDs.Num(); }

	UFUNCTION(BlueprintPure, Category="LY|Chest")
	TArray<int32> GetOpenedChestIDs() const;

	UFUNCTION(BlueprintPure, Category="LY|Chest")
	bool IsChestOpened(int32 ChestID) const { return OpenedIDs.Contains(ChestID); }

	UFUNCTION(BlueprintPure, Category="LY|Chest")
	bool IsChestUnlocked(int32 ChestID) const;

	UFUNCTION(BlueprintPure, Category="LY|Chest")
	bool AreAllChestsOpened() const { return bSynced && GetOpenedChestCount() == GetTotalChestCount(); }

	UFUNCTION(BlueprintPure, Category="LY|Chest")
	ALY_Chest* GetChestByID(int32 ChestID) const;

	UFUNCTION(BlueprintPure, Category="LY|Chest")
	int32 GetRequiredChestCount() const;

	UFUNCTION(BlueprintPure, Category="LY|Chest")
	int32 GetOpenedRequiredChestCount() const;

	/** 有效登记表中所有宝箱均为可选时，宝箱条件自动满足。 */
	UFUNCTION(BlueprintPure, Category="LY|Chest")
	bool AreAllRequiredChestsOpened() const;

	const TMap<int32, FLY_RegisteredChest>& GetRegistry() const { return Registry; }

protected:
	virtual FString ValidateConfiguration() const override;
	virtual void InitializeFlow() override;
	virtual void SyncInitialState() override;
	virtual void StartFlow() override;
	virtual void ShutdownFlow() override;
	virtual FString GetDebugSummary() const override;

private:
	UFUNCTION()
	void HandleChestChanged(ALY_Chest* Chest);

	/** 与本次事件绑定一致。PIE 期间改动编辑器数组不会改变正在监听的宝箱。 */
	UPROPERTY(Transient)
	TMap<int32, FLY_RegisteredChest> Registry;

	TSet<int32> OpenedIDs;
	bool bSynced = false;
};
