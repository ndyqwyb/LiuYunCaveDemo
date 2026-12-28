#include "Player/LY_ObjectiveGuideWidget.h"
#include "Animation/WidgetAnimation.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"

void ULY_ObjectiveGuideWidget::SetMarkerSize(float Size)
{
	const float Width = CastChecked<UCanvasPanelSlot>(Marker->Slot)->GetSize().X;
	if (Width > 0.f) Marker->SetRenderScale(FVector2D(Size / Width, Size / Width));
}

void ULY_ObjectiveGuideWidget::Reveal(bool bGlow)
{
	StopAnimation(AnimAppear);
	PlayAnimation(AnimAppear);
	if (bGlow && !IsAnimationPlaying(AnimGlow)) PlayAnimation(AnimGlow, 0.f, 0);
	else if (!bGlow) StopAnimation(AnimGlow);
}
