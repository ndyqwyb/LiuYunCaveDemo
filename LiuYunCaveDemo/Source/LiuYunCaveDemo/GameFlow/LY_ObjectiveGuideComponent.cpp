#include "GameFlow/LY_ObjectiveGuideComponent.h"
#include "GameFlow/LY_GameFlowManager.h"
#include "GameFlow/LY_GuideProjection.h"
#include "GameFlow/LY_ObjectiveComponent.h"
#include "GameFramework/PlayerController.h"
#include "Player/LY_ObjectiveGuideWidget.h"

ULY_ObjectiveGuideComponent::ULY_ObjectiveGuideComponent()
{
	Feature = ELY_FlowFeature::ObjectiveGuide;
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	PrimaryComponentTick.TickGroup = TG_PostUpdateWork;
}

FString ULY_ObjectiveGuideComponent::ValidateConfiguration() const
{
	if (!GuideWidgetClass || GuideWidgetClass->HasAnyClassFlags(CLASS_Abstract)) return TEXT("Missing or abstract objective GuideWidgetClass");
	return {};
}

void ULY_ObjectiveGuideComponent::StartFlow()
{
	if (GetNetMode() == NM_DedicatedServer) return;
	auto* Manager = GetFlowManager();
	Objectives = CastChecked<ULY_ObjectiveComponent>(Manager->GetFlowComponent(ELY_FlowFeature::Objectives));
	Objectives->OnObjectiveActivated.AddUniqueDynamic(this, &ULY_ObjectiveGuideComponent::SelectObjective);
	Objectives->OnAllObjectivesCompleted.AddUniqueDynamic(this, &ULY_ObjectiveGuideComponent::ClearObjective);
	Manager->OnGuideVisibilityChanged.AddUObject(this, &ULY_ObjectiveGuideComponent::UpdateVisibility);
	// 主线先启动，首项激活事件可能已经发生。
	SelectObjective(Objectives->GetCurrentObjectiveID());
}

void ULY_ObjectiveGuideComponent::SelectObjective(FName ID)
{
	FLY_Objective Step;
	if (!Objectives || !Objectives->GetCurrentObjective(Step) || !IsValid(Step.GuideTarget))
	{
		ClearObjective();
		return;
	}
	Target = Step.GuideTarget;
	Offset = Step.GuideOffset;
	bPendingReveal = true;
	UpdateVisibility();
}

void ULY_ObjectiveGuideComponent::ClearObjective()
{
	Target.Reset();
	bPendingReveal = false;
	UpdateVisibility();
}

void ULY_ObjectiveGuideComponent::UpdateVisibility()
{
	const bool bShow = Target.IsValid() && !GetFlowManager()->AreGuidesSuppressed();
	SetComponentTickEnabled(bShow);
	if (!bShow && Guide) Guide->SetVisibility(ESlateVisibility::Collapsed);
}

void ULY_ObjectiveGuideComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* TickFunction)
{
	Super::TickComponent(DeltaTime, TickType, TickFunction);
	if (!Target.IsValid())
	{
		ClearObjective();
		return;
	}
	auto* PC = GetWorld()->GetFirstPlayerController();
	LY_GuideProjection::FMarker Marker;
	if (!PC || !PC->IsLocalController() ||
		!LY_GuideProjection::Project(*PC, Target->GetActorLocation() + Offset, EdgePadding, Marker))
	{
		if (Guide) Guide->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}
	if (!Guide)
	{
		Guide = CreateWidget<ULY_ObjectiveGuideWidget>(PC, GuideWidgetClass);
		if (!Guide) return;
		Guide->SetMarkerSize(MarkerSize);
		Guide->AddToViewport();
	}
	Guide->PlaceMarker(Marker.Offset, Marker.Direction, Marker.bOffscreen);
	Guide->SetVisibility(ESlateVisibility::HitTestInvisible);
	if (bPendingReveal)
	{
		Guide->Reveal(bEnableGlow);
		bPendingReveal = false;
	}
}

FString ULY_ObjectiveGuideComponent::GetDebugSummary() const
{
	return GetFlowManager()->AreGuidesSuppressed() ? TEXT("Hidden") : GetNameSafe(Target.Get());
}

void ULY_ObjectiveGuideComponent::ShutdownFlow()
{
	GetFlowManager()->OnGuideVisibilityChanged.RemoveAll(this);
	if (IsValid(Objectives))
	{
		Objectives->OnObjectiveActivated.RemoveDynamic(this, &ULY_ObjectiveGuideComponent::SelectObjective);
		Objectives->OnAllObjectivesCompleted.RemoveDynamic(this, &ULY_ObjectiveGuideComponent::ClearObjective);
	}
	Objectives = nullptr;
	ClearObjective();
	if (Guide) Guide->RemoveFromParent();
	Guide = nullptr;
}
