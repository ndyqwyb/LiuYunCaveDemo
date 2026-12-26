#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LY_ChestGuideManager.generated.h"

class ALY_Chest;
class ULY_ChestGuideWidget;

/** 仅追踪当前关卡中手动指定的宝箱。三维距离决定目标，镜头投影决定显示位置。 */
UCLASS(Blueprintable)
class LIUYUNCAVEDEMO_API ALY_ChestGuideManager : public AActor
{
	GENERATED_BODY()

public:
	ALY_ChestGuideManager();

	/** 只填需要指引的宝箱。开局可开启的独立宝箱可不填。 */
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category="LY|Chest Guide")
	TArray<TObjectPtr<ALY_Chest>> TrackedChests;

	/** 另一个宝箱至少近这么多才切换。当前目标失效时不受限制。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="LY|Chest Guide", meta=(ClampMin="0", Units="cm"))
	float SwitchBufferDistance = 50.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="LY|Chest Guide", meta=(Units="cm"))
	float MarkerHeight = 125.f;

	/** 屏幕边缘到图标中心的距离，单位为 UMG 布局单位。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="LY|Chest Guide", meta=(ClampMin="44"))
	float EdgePadding = 68.f;

	/** 切换时单次淡出或淡入时长。 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="LY|Chest Guide", meta=(ClampMin="0", Units="s"))
	float SwitchFadeTime = 0.15f;

	UPROPERTY(EditDefaultsOnly, Category="LY|Chest Guide")
	TSubclassOf<ULY_ChestGuideWidget> GuideWidgetClass;

	UFUNCTION(BlueprintPure, Category="LY|Chest Guide")
	ALY_Chest* GetGuideTarget() const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaTime) override;

private:
	UFUNCTION()
	void RefreshChest(ALY_Chest* Chest);

	ALY_Chest* ChooseTarget(const FVector& Origin) const;
	bool ProjectMarker(APlayerController* PC, const ALY_Chest* Chest) const;

	UPROPERTY(Transient)
	TObjectPtr<ULY_ChestGuideWidget> Guide;

	TArray<TWeakObjectPtr<ALY_Chest>> Candidates;
	TWeakObjectPtr<ALY_Chest> Target;
	TWeakObjectPtr<ALY_Chest> Displayed;
	bool bActiveGuide = false;
	bool bInitialSync = true;
	float Alpha = 0.f;
};
