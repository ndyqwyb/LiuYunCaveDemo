#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "LY_GuideWidget.generated.h"

class UCanvasPanel;
class UImage;

/** 设计器中的 Marker 位于画面中心，运行时根据目标投影平移。 */
UCLASS(Abstract, Blueprintable)
class LIUYUNCAVEDEMO_API ULY_GuideWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void PlaceMarker(FVector2D Offset, FVector2D Direction, bool bOffscreen);

protected:
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UCanvasPanel> Marker;

	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UImage> Arrow;
};
