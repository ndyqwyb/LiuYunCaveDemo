#include "GameFlow/LY_CompletionComponent.h"
#include "GameFlow/LY_GameFlowManager.h"
#include "GameFlow/LY_ObjectiveComponent.h"
#include "GameFlow/LY_RespawnComponent.h"
#include "Player/LY_PlayerCharacter.h"
#include "Player/LY_ChallengeHUD.h"
#include "Player/LY_InteractOptions.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Components/TextBlock.h"
#include "GameFramework/PlayerController.h"

void ULY_CompletionWidget::Present(const FText& Message)
{
	Text_Congratulations->SetText(Message);
	SetVisibility(ESlateVisibility::HitTestInvisible);
	AddToViewport(100);
	PlayAnimation(Anim_Completion);
}

ULY_CompletionComponent::ULY_CompletionComponent()
{
	Feature = ELY_FlowFeature::Completion;
	CompletionMessage = NSLOCTEXT("LiuYun", "CompletionMessage", "冒险者，恭喜你完成了试炼");
}

FString ULY_CompletionComponent::ValidateConfiguration() const
{
	if (!CompletionWidgetClass || CompletionWidgetClass->HasAnyClassFlags(CLASS_Abstract))
		return TEXT("Completion requires a valid Completion Widget Class");
	if (CompletionMessage.IsEmptyOrWhitespace()) return TEXT("Completion Message is empty");
	return {};
}

void ULY_CompletionComponent::StartFlow()
{
	auto* Flow = GetFlowManager();
	Flow->ObjectiveComponent->OnAllObjectivesCompleted.AddUniqueDynamic(this, &ULY_CompletionComponent::CheckCompletion);
	// 启动时可能已经跳过所有满足条件的任务。
	Flow->OnFlowReady.AddUniqueDynamic(this, &ULY_CompletionComponent::CheckCompletion);
	// 传送落点可能触发最后一个区域目标，等重生释放输入后再接管。
	if (Flow->bEnableRespawn)
		Flow->RespawnComponent->OnRespawnFinished.AddUObject(this, &ULY_CompletionComponent::CheckCompletion);
}

void ULY_CompletionComponent::CheckCompletion()
{
	if (GetFlowManager()->ObjectiveComponent->AreAllObjectivesCompleted()) Present();
}

void ULY_CompletionComponent::Present()
{
	auto* Flow = GetFlowManager();
	if (Screen || Flow->FlowState != ELY_FlowState::Running || Flow->RespawnComponent->bRespawning) return;
	auto* PC = GetWorld()->GetFirstPlayerController();
	if (!PC) return;
	Screen = CreateWidget<ULY_CompletionWidget>(PC, CompletionWidgetClass);
	if (!ensure(Screen)) return;
	Flow->CompleteFlow();
	Controller = PC;
	PC->SetIgnoreMoveInput(true);
	PC->SetIgnoreLookInput(true);
	if (auto* Player = Cast<ALY_PlayerCharacter>(PC->GetPawn()))
	{
		Character = Player;
		Player->DisableInput(PC);
		Player->SuspendGameplay();
	}

	for (auto* Type : { ULY_ChallengeHUD::StaticClass(), ULY_InteractOptions::StaticClass() })
	{
		TArray<UUserWidget*> Widgets;
		UWidgetBlueprintLibrary::GetAllWidgetsOfClass(this, Widgets, Type, true);
		for (auto* Widget : Widgets) Widget->RemoveFromParent();
	}
	Screen->Present(CompletionMessage);
}

void ULY_CompletionComponent::ShutdownFlow()
{
	auto* Flow = GetFlowManager();
	Flow->OnFlowReady.RemoveDynamic(this, &ULY_CompletionComponent::CheckCompletion);
	Flow->RespawnComponent->OnRespawnFinished.RemoveAll(this);
	Flow->ObjectiveComponent->OnAllObjectivesCompleted.RemoveDynamic(this, &ULY_CompletionComponent::CheckCompletion);
	if (Screen) Screen->RemoveFromParent();
	Screen = nullptr;
	if (Controller.IsValid())
	{
		Controller->SetIgnoreMoveInput(false);
		Controller->SetIgnoreLookInput(false);
		if (Character.IsValid() && Controller->GetPawn() == Character.Get())
		{
			Character->ResumeGameplay();
			Character->EnableInput(Controller.Get());
		}
	}
	Character.Reset();
	Controller.Reset();
}
