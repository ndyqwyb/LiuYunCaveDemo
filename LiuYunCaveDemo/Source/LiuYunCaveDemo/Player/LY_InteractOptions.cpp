#include "Player/LY_InteractOptions.h"
#include "Animation/WidgetAnimation.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"

namespace
{
	void SetRow(UUserWidget* Row, const FText& Text, bool bSelected)
	{
		if (!Row) return;
		// 单行 WBP 自带全屏 Canvas。嵌套时由外层 Designer 决定位置。
		UWidget* Root = Row->GetWidgetFromName(TEXT("PromptRoot"));
		UWidget* Key = Row->GetWidgetFromName(TEXT("KeyCapBg"));
		auto* Label = Cast<UTextBlock>(Row->GetWidgetFromName(TEXT("PromptText")));
		auto* Slot = Root ? Cast<UCanvasPanelSlot>(Root->Slot) : nullptr;
		if (!Slot || !Key || !Label) return;
		Slot->SetAnchors(FAnchors(0,0));
		Slot->SetAlignment(FVector2D::ZeroVector);
		Slot->SetPosition(FVector2D::ZeroVector);
		Root->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		Root->SetRenderOpacity(1.f);
		Key->SetVisibility(bSelected ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
		Label->SetText(Text);
	}
}

void ULY_InteractOptions::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	// 两行由蓝图同时播放同一动画，监听一行即可。不要用固定延时猜动画长度。
	if (OptionTop)
	{
		const auto* Property = FindFProperty<FObjectPropertyBase>(OptionTop->GetClass(), TEXT("PulseKey"));
		KeyPulse = Property ? Cast<UWidgetAnimation>(Property->GetObjectPropertyValue_InContainer(OptionTop)) : nullptr;
		if (KeyPulse)
		{
			FWidgetAnimationDynamicEvent Finished;
			Finished.BindDynamic(this, &ULY_InteractOptions::OnPulseFinished);
			OptionTop->BindToAnimationFinished(KeyPulse, Finished);
		}
	}
}

void ULY_InteractOptions::NativePreConstruct()
{
	Super::NativePreConstruct();
	if (IsDesignTime())
	{
		SetRow(OptionTop, FText::FromString(TEXT("逆时针旋转 90°")), PreviewSelection == 0);
		SetRow(OptionBottom, FText::FromString(TEXT("顺时针旋转 90°")), PreviewSelection == 1);
	}
}

void ULY_InteractOptions::SetOptions(const TArray<FText>& Options, int32 SelectedIndex)
{
	if (!ensure(OptionTop && OptionBottom && ScrollHint && Options.IsValidIndex(SelectedIndex))) return;
	SetRow(OptionTop, Options[0], SelectedIndex == 0);
	const bool bMultiple = Options.Num() > 1;
	OptionBottom->SetVisibility(bMultiple ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	ScrollHint->SetVisibility(bMultiple ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	if (bMultiple)
	{
		SetRow(OptionBottom, Options[1], SelectedIndex == 1);
	}

	// 超过两项时，沿用设计器中前两行的间距。
	const int32 ExtraCount = FMath::Max(0, Options.Num() - 2);
	while (ExtraRows.Num() > ExtraCount)
	{
		ExtraRows.Pop()->RemoveFromParent();
	}
	for (int32 i = 0; i < ExtraCount; ++i)
	{
		if (!ExtraRows.IsValidIndex(i))
		{
			auto* Canvas = Cast<UCanvasPanel>(OptionBottom->GetParent());
			auto* Top = Cast<UCanvasPanelSlot>(OptionTop->Slot);
			auto* Bottom = Cast<UCanvasPanelSlot>(OptionBottom->Slot);
			if (!ensure(Canvas && Top && Bottom)) return;
			auto* Row = CreateWidget<UUserWidget>(this, OptionBottom->GetClass());
			if (!ensure(Row)) return;
			auto* RowSlot = Canvas->AddChildToCanvas(Row);
			RowSlot->SetLayout(Bottom->GetLayout());
			RowSlot->SetPosition(Bottom->GetPosition() + (Bottom->GetPosition() - Top->GetPosition()) * (i + 1));
			ExtraRows.Add(Row);
		}
		SetRow(ExtraRows[i], Options[i + 2], SelectedIndex == i + 2);
	}

	if (DisplayState != EDisplayState::Showing)
	{
		// 快速移出又移回时从当前帧反向播放，避免透明度跳回起点。
		const EDisplayState Previous = DisplayState;
		DisplayState = EDisplayState::Showing;
		SetVisibility(ESlateVisibility::HitTestInvisible);
		if (Previous == EDisplayState::Hidden || (Previous == EDisplayState::FadingOut && !ReverseActiveFade()))
		{
			PlayAnimation(FadeIn);
		}
	}
}

void ULY_InteractOptions::ConfirmSelection()
{
	if (DisplayState != EDisplayState::Showing) return;
	// 调用 WBP 中已有的无参函数，避免同名 C++ 事件覆盖蓝图定义。
	UFunction* Pulse = FindFunction(TEXT("PlayKeyPulse"));
	if (ensure(Pulse && Pulse->NumParms == 0))
	{
		ProcessEvent(Pulse, nullptr);
	}
}

void ULY_InteractOptions::HideOptions(bool bImmediate)
{
	if (DisplayState == EDisplayState::Hidden) return;
	if (bImmediate)
	{
		// 直接切到单行提示时不让两个框在同一位置叠加。
		DisplayState = EDisplayState::Hidden;
		StopAnimation(FadeIn);
		StopAnimation(FadeOut);
		SetVisibility(ESlateVisibility::Collapsed);
	}
	else if (DisplayState == EDisplayState::Showing)
	{
		if (KeyPulse && OptionTop->IsAnimationPlaying(KeyPulse))
		{
			DisplayState = EDisplayState::WaitingForPulse;
		}
		else
		{
			BeginFadeOut();
		}
	}
}

void ULY_InteractOptions::OnPulseFinished()
{
	if (DisplayState == EDisplayState::WaitingForPulse)
	{
		BeginFadeOut();
	}
}

bool ULY_InteractOptions::ReverseActiveFade()
{
	for (UWidgetAnimation* Fade : {FadeIn.Get(), FadeOut.Get()})
	{
		if (IsAnimationPlaying(Fade))
		{
			ReverseAnimation(Fade);
			return true;
		}
	}
	return false;
}

void ULY_InteractOptions::BeginFadeOut()
{
	DisplayState = EDisplayState::FadingOut;
	if (!ReverseActiveFade() && (!FadeOut || !PlayAnimation(FadeOut)))
	{
		HideOptions(true);
	}
}

void ULY_InteractOptions::OnAnimationFinished_Implementation(const UWidgetAnimation* Animation)
{
	Super::OnAnimationFinished_Implementation(Animation);
	if ((Animation == FadeOut || Animation == FadeIn) && DisplayState == EDisplayState::FadingOut)
	{
		DisplayState = EDisplayState::Hidden;
		SetVisibility(ESlateVisibility::Collapsed);
	}
}
