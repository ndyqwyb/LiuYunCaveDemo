#include "Player/LY_ChestGuideWidget.h"

#include "Animation/WidgetAnimation.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"

void ULY_ChestGuideWidget::StartReveal()
{
	PlayAnimation(AnimAppear);
}

void ULY_ChestGuideWidget::ResetReveal()
{
	StopAnimation(AnimAppear);
	ChestIcon->SetRenderOpacity(1.f);
	ChestIcon->SetRenderScale(FVector2D(1, 1));
	Diamond->SetRenderOpacity(0.f);
	Flash->SetRenderOpacity(0.f);
}
