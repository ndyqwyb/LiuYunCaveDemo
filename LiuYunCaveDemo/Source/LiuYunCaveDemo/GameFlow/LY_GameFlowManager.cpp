#include "GameFlow/LY_GameFlowManager.h"
#include "GameFlow/LY_RespawnComponent.h"
#include "GameFlow/LY_CompletionComponent.h"
#include "Player/LY_PlayerCharacter.h"
#include "Kismet/GameplayStatics.h"
#include "GameFlow/LY_GameFlowComponent.h"
#include "GameFlow/LY_ChestComponent.h"
#include "GameFlow/LY_ChestGuideComponent.h"
#include "GameFlow/LY_ObjectiveComponent.h"
#include "GameFlow/LY_ObjectiveGuideComponent.h"
#include "Blueprint/UserWidget.h"
#include "Components/BillboardComponent.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "EngineUtils.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

DEFINE_LOG_CATEGORY_STATIC(LogLYFlow, Log, All);

ALY_GameFlowManager::ALY_GameFlowManager()
{
	PrimaryActorTick.bCanEverTick = false;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	ChestComponent = CreateDefaultSubobject<ULY_ChestComponent>(TEXT("ChestComponent"));
	ChestGuideComponent = CreateDefaultSubobject<ULY_ChestGuideComponent>(TEXT("ChestGuideComponent"));
	ObjectiveComponent = CreateDefaultSubobject<ULY_ObjectiveComponent>(TEXT("ObjectiveComponent"));
	ObjectiveGuideComponent = CreateDefaultSubobject<ULY_ObjectiveGuideComponent>(TEXT("ObjectiveGuideComponent"));
	CompletionComponent = CreateDefaultSubobject<ULY_CompletionComponent>(TEXT("CompletionComponent"));
	RespawnComponent = CreateDefaultSubobject<ULY_RespawnComponent>(TEXT("RespawnComponent"));
#if WITH_EDITORONLY_DATA
	if (auto* Icon = CreateEditorOnlyDefaultSubobject<UBillboardComponent>(TEXT("FlowIcon")))
	{
		Icon->SetupAttachment(RootComponent);
		Icon->SetHiddenInGame(true);
		static ConstructorHelpers::FObjectFinderOptional<UTexture2D> Sprite(TEXT("/Engine/EditorResources/S_LevelSequence.S_LevelSequence"));
		Icon->SetSprite(Sprite.Get());
	}
#endif
}

void ALY_GameFlowManager::BeginPlay()
{
	bEndingPlay = false;
	Super::BeginPlay();
	if (bAutoInitialize) InitializeFlow();
}

ULY_GameFlowComponent* ALY_GameFlowManager::GetFlowComponent(ELY_FlowFeature Feature) const
{
	for (ULY_GameFlowComponent* Module : Modules)
	{
		if (IsValid(Module) && Module->GetFeature() == Feature) return Module;
	}
	return nullptr;
}

FString ALY_GameFlowManager::CollectAndValidate()
{
	for (TActorIterator<ALY_GameFlowManager> It(GetWorld()); It; ++It)
	{
		if (*It != this && IsValid(*It))
			return FString::Printf(TEXT("Duplicate GameFlowManager: %s and %s"), *GetName(), *It->GetName());
	}

	if (bEnableChestGuide && !bEnableChests) return TEXT("ChestGuide requires Chests");
	if (bEnableObjectiveGuide && !bEnableObjectives) return TEXT("ObjectiveGuide requires Objectives");
	if (bEnableRespawn && !bEnableObjectives) return TEXT("Respawn requires Objectives");
	if (bEnableCompletion && !bEnableObjectives) return TEXT("Completion requires Objectives");

	const bool Enabled[] = { bEnableChests, bEnableObjectives, bEnableChestGuide,
		bEnableObjectiveGuide, bEnableRespawn, bEnableCompletion };
	static_assert(UE_ARRAY_COUNT(Enabled) == int32(ELY_FlowFeature::Count));
	TInlineComponentArray<ULY_GameFlowComponent*> Attached(this);
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Enabled); ++Index)
	{
		if (!Enabled[Index]) continue;
		const auto Feature = static_cast<ELY_FlowFeature>(Index);
		ULY_GameFlowComponent* Match = nullptr;
		for (auto* Module : Attached)
		{
			if (Module->GetFeature() != Feature) continue;
			if (Match) return FString::Printf(TEXT("Duplicate flow component: %s"), *Module->GetName());
			Match = Module;
		}
		if (!Match) return FString::Printf(TEXT("Missing component: %s"), *UEnum::GetValueAsString(Feature));
		Modules.Add(Match);
	}
	for (ULY_GameFlowComponent* Module : Modules)
	{
		const FString Error = Module->ValidateConfiguration();
		if (!Error.IsEmpty()) return Module->GetName() + TEXT(": ") + Error;
	}
	return {};
}

void ALY_GameFlowManager::InitializeFlow()
{
	if (bEndingPlay || FlowState != ELY_FlowState::Uninitialized ||
		(!HasActorBegunPlay() && !IsActorBeginningPlay())) return;

	LastError = CollectAndValidate();
	if (!LastError.IsEmpty())
	{
		Modules.Reset();
		UE_LOG(LogLYFlow, Error, TEXT("%s: %s"), *GetName(), *LastError);
		SetState(ELY_FlowState::Error);
		return;
	}

	SetState(ELY_FlowState::Initializing);
	if (bEndingPlay) return;
	for (ULY_GameFlowComponent* Module : Modules) Module->InitializeFlow();

	// 给已放置的机关一次完成 BeginPlay 的机会。额外的异步依赖由组件事件唤醒。
	SyncTimer = GetWorldTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		bCanStart = true;
		TryStartFlow();
	}));
}

void ALY_GameFlowManager::TryStartFlow()
{
	if (!bCanStart || bEndingPlay || FlowState != ELY_FlowState::Initializing) return;
	for (ULY_GameFlowComponent* Module : Modules)
	{
		if (Module->bWaitingForSource) return;
	}
	bCanStart = false;
	for (ULY_GameFlowComponent* Module : Modules) Module->SyncInitialState();
	for (ULY_GameFlowComponent* Module : Modules)
	{
		Module->StartFlow();
		if (bEndingPlay) return;
	}
	SetState(ELY_FlowState::Running);
	if (!bEndingPlay && FlowState == ELY_FlowState::Running) OnFlowReady.Broadcast();
}

void ALY_GameFlowManager::CompleteFlow()
{
	if (!bEndingPlay && FlowState == ELY_FlowState::Running)
	{
		SetState(ELY_FlowState::Completed);
		OnGuideVisibilityChanged.Broadcast();
	}
}

void ALY_GameFlowManager::SetState(ELY_FlowState NewState)
{
	FlowState = NewState;
	if (bEnableDebugLog)
		UE_LOG(LogLYFlow, Display, TEXT("%s -> %s"), *GetName(), *UEnum::GetValueAsString(NewState));
	RefreshDebug();
	OnFlowStateChanged.Broadcast(NewState);
}

void ALY_GameFlowManager::SetFlowDebugVisible(bool bVisible)
{
	bShowFlowDebug = bVisible;
	RefreshDebug();
}

#if WITH_EDITOR
void ALY_GameFlowManager::PostEditChangeProperty(FPropertyChangedEvent& Event)
{
	Super::PostEditChangeProperty(Event);
	if (Event.GetPropertyName() == GET_MEMBER_NAME_CHECKED(ALY_GameFlowManager, bShowFlowDebug) && HasActorBegunPlay())
	{
		RefreshDebug();
	}
}
#endif

void ALY_GameFlowManager::RefreshDebug() const
{
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
	if (!GEngine || !GetWorld() || !GetWorld()->IsGameWorld() || GetNetMode() == NM_DedicatedServer) return;
	const uint64 Key = GetUniqueID();
	if (!bShowFlowDebug || bEndingPlay || FlowState == ELY_FlowState::Completed)
	{
		GEngine->RemoveOnScreenDebugMessage(Key);
		return;
	}
	FString Text = FString::Printf(TEXT("[Game Flow] %s  |  %d components"),
		*StaticEnum<ELY_FlowState>()->GetNameStringByValue(int64(FlowState)), Modules.Num());
	if (!LastError.IsEmpty()) Text += TEXT("\n") + LastError;
	for (ULY_GameFlowComponent* Module : Modules)
	{
		if (!IsValid(Module)) continue;
		Text += TEXT("\n") + Module->GetName() + TEXT("  ");
		Text += Module->bWaitingForSource ? TEXT("Waiting") : Module->GetDebugSummary();
	}
	GEngine->AddOnScreenDebugMessage(Key, MAX_flt, LastError.IsEmpty() ? FColor::Cyan : FColor::Red, Text);
#endif
}

void ALY_GameFlowManager::EndPlay(const EEndPlayReason::Type Reason)
{
	bEndingPlay = true;
	bCanStart = false;
	GetWorldTimerManager().ClearTimer(SyncTimer);
	for (int32 Index = Modules.Num() - 1; Index >= 0; --Index)
	{
		if (ULY_GameFlowComponent* Module = Modules[Index]; IsValid(Module))
		{
			Module->ShutdownFlow();
			Module->bWaitingForSource = false;
		}
	}
	Modules.Reset();
	RefreshDebug();
	FlowState = ELY_FlowState::Uninitialized;
	Super::EndPlay(Reason);
}

void ALY_GameFlowManager::SetTimedChallengeVisible(UUserWidget* Source, bool bVisible)
{
	if (!Source) return;
	const bool bWasHidden = AreGuidesSuppressed();
	if (bVisible) VisibleTimers.Add(Source);
	else VisibleTimers.Remove(Source);
	if (bWasHidden != AreGuidesSuppressed())
	{
		OnGuideVisibilityChanged.Broadcast();
		RefreshDebug();
	}
}

void ALY_GameFlowManager::SetRespawnHidden(bool bHideGuides)
{
	const bool bWasHidden = AreGuidesSuppressed();
	bRespawnHidden = bHideGuides;
	if (bWasHidden != AreGuidesSuppressed()) OnGuideVisibilityChanged.Broadcast();
	RefreshDebug();
}

#if WITH_EDITOR
void ALY_GameFlowManager::TestCompletion()
{
	if (GetWorld()->WorldType == EWorldType::PIE && bEnableCompletion)
		CompletionComponent->Present();
}

void ALY_GameFlowManager::TestRespawn()
{
	if (GetWorld()->WorldType == EWorldType::PIE && bEnableRespawn)
		RespawnComponent->RequestRespawn(Cast<ALY_PlayerCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)));
}
#endif
