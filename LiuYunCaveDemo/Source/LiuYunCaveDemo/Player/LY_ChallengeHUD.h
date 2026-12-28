#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "LY_ChallengeHUD.generated.h"

class UOverlay;
class ALY_GameFlowManager;

/** 只监听计时面板和 HUD 自身的可见性，结果横幅不屏蔽指引。 */
UCLASS(Abstract, Blueprintable)
class LIUYUNCAVEDEMO_API ULY_ChallengeHUD : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(BlueprintReadOnly, Category="Challenge", meta=(BindWidget))
	TObjectPtr<UOverlay> Overlay_Timer;

private:
	TWeakObjectPtr<ALY_GameFlowManager> Manager;
	FTimerHandle PendingUpdate;
	void UpdateTimerVisibility();
};
