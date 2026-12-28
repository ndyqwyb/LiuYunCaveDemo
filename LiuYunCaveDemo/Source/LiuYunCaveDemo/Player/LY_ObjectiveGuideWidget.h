#pragma once

#include "CoreMinimal.h"
#include "Player/LY_GuideWidget.h"
#include "LY_ObjectiveGuideWidget.generated.h"

UCLASS(Abstract, Blueprintable)
class LIUYUNCAVEDEMO_API ULY_ObjectiveGuideWidget : public ULY_GuideWidget
{
	GENERATED_BODY()

public:
	void SetMarkerSize(float Size);
	void Reveal(bool bGlow);

protected:
	UPROPERTY(Transient, meta=(BindWidgetAnim))
	TObjectPtr<UWidgetAnimation> AnimAppear;

	UPROPERTY(Transient, meta=(BindWidgetAnim))
	TObjectPtr<UWidgetAnimation> AnimGlow;
};
