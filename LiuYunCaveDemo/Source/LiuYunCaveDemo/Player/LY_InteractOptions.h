#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "LY_InteractOptions.generated.h"

class UImage;

/** Designer 中摆放原提示实例，单行提示自己的淡入淡出仅由玩家蓝图播放。 */
UCLASS(Abstract, Blueprintable)
class LIUYUNCAVEDEMO_API ULY_InteractOptions : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetOptions(const TArray<FText>& Options, int32 SelectedIndex);
	void ConfirmSelection();
	void HideOptions(bool bImmediate);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativePreConstruct() override;
	virtual void OnAnimationFinished_Implementation(const UWidgetAnimation* Animation) override;

	UPROPERTY(Transient, meta=(BindWidgetAnim))
	TObjectPtr<UWidgetAnimation> FadeIn;

	UPROPERTY(Transient, meta=(BindWidgetAnim))
	TObjectPtr<UWidgetAnimation> FadeOut;

	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UUserWidget> OptionTop;

	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UUserWidget> OptionBottom;

	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UImage> ScrollHint;

	UPROPERTY(EditAnywhere, Category="Preview", meta=(ClampMin="0", ClampMax="1"))
	int32 PreviewSelection = 0;

private:
	enum class EDisplayState : uint8 { Hidden, Showing, WaitingForPulse, FadingOut };
	EDisplayState DisplayState = EDisplayState::Hidden;

	UPROPERTY(Transient)
	TObjectPtr<UWidgetAnimation> KeyPulse;

	UFUNCTION()
	void OnPulseFinished();

	void BeginFadeOut();
	bool ReverseActiveFade();

	UPROPERTY(Transient)
	TArray<TObjectPtr<UUserWidget>> ExtraRows;
};
