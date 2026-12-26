#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "LY_ChestGuideWidget.generated.h"

class UCanvasPanel;
class UImage;

/** 设计器中的 Marker 位于画面中心，运行时根据宝箱投影平移。 */
UCLASS(Abstract, Blueprintable)
class LIUYUNCAVEDEMO_API ULY_ChestGuideWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void PlaceMarker(FVector2D Offset, FVector2D Direction, bool bOffscreen);
	void StartReveal();
	void ResetReveal();

protected:
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UCanvasPanel> Marker;

	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UImage> Arrow;

	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UImage> ChestIcon;

	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UImage> Diamond;

	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UImage> Flash;

	UPROPERTY(Transient, meta=(BindWidgetAnim))
	TObjectPtr<UWidgetAnimation> AnimAppear;
};
