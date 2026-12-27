#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFlow/LY_ChestComponent.h"
#include "GameFlow/LY_ChestGuideComponent.h"
#include "GameFlow/LY_GameFlowManager.h"
#include "TimerManager.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLYGameFlowTest, "LiuYun.GameFlow.Lifecycle",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FLYGameFlowTest::RunTest(const FString&)
{
	UClass* Class = LoadClass<ALY_GameFlowManager>(nullptr,
		TEXT("/Game/GameFlow/BP_LY_GameFlowManager.BP_LY_GameFlowManager_C"));
	if (!TestNotNull(TEXT("Flow blueprint"), Class)) return false;

	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
	World->InitializeActorsForPlay(FURL());
	auto Spawn = [&]() { return World->SpawnActor<ALY_GameFlowManager>(Class); };
	auto* Flow = Spawn();
	World->SetBegunPlay(true);
	Flow->DispatchBeginPlay();
	TestFalse(TEXT("No manager Tick"), Flow->PrimaryActorTick.bCanEverTick);
	TestEqual(TEXT("Deferred initialization"), Flow->FlowState, ELY_FlowState::Initializing);
	World->GetTimerManager().Tick(1.f / 60.f);
	TestEqual(TEXT("Empty setup runs"), Flow->FlowState, ELY_FlowState::Running);
	TestFalse(TEXT("Disabled chest guide stays asleep"), Flow->ChestGuideComponent->IsComponentTickEnabled());
	Flow->InitializeFlow();
	TestEqual(TEXT("No repeated startup"), Flow->FlowState, ELY_FlowState::Running);
	Flow->SetFlowDebugVisible(true);
	const uint64 Key = Flow->GetUniqueID();
	if (GEngine->bEnableOnScreenDebugMessages)
		TestTrue(TEXT("Show flow debug"), GEngine->OnScreenDebugMessageExists(Key));
	Flow->SetFlowDebugVisible(false);
	TestFalse(TEXT("Hide flow debug"), GEngine->OnScreenDebugMessageExists(Key));

	AddExpectedError(TEXT("Duplicate GameFlowManager"), EAutomationExpectedErrorFlags::Contains, 1);
	auto* Duplicate = Spawn();
	TestEqual(TEXT("Reject second manager"), Duplicate->FlowState, ELY_FlowState::Error);
	TestEqual(TEXT("Original stays running"), Flow->FlowState, ELY_FlowState::Running);
	Duplicate->Destroy();
	Flow->SetFlowDebugVisible(true);
	Flow->Destroy();
	TestFalse(TEXT("EndPlay clears debug"), GEngine->OnScreenDebugMessageExists(Key));

	auto* Manual = World->SpawnActorDeferred<ALY_GameFlowManager>(Class, FTransform::Identity);
	Manual->bAutoInitialize = false;
	Manual->FinishSpawning(FTransform::Identity);
	TestEqual(TEXT("Manual startup"), Manual->FlowState, ELY_FlowState::Uninitialized);
	Manual->InitializeFlow();
	TestEqual(TEXT("Manual init accepted"), Manual->FlowState, ELY_FlowState::Initializing);
	Manual->Destroy();
	TestEqual(TEXT("Cancel before sync"), Manual->FlowState, ELY_FlowState::Uninitialized);

	AddExpectedError(TEXT("Respawn requires Objectives"), EAutomationExpectedErrorFlags::Contains, 1);
	auto* Invalid = World->SpawnActorDeferred<ALY_GameFlowManager>(Class, FTransform::Identity);
	Invalid->bEnableRespawn = true;
	Invalid->FinishSpawning(FTransform::Identity);
	TestEqual(TEXT("Dependency validation"), Invalid->FlowState, ELY_FlowState::Error);
	Invalid->Destroy();

	AddExpectedError(TEXT("Missing component"), EAutomationExpectedErrorFlags::Contains, 1);
	auto* Missing = World->SpawnActorDeferred<ALY_GameFlowManager>(Class, FTransform::Identity);
	Missing->bEnableChests = true;
	Missing->ChestComponent->DestroyComponent();
	Missing->FinishSpawning(FTransform::Identity);
	TestEqual(TEXT("Reject enabled but missing component"), Missing->FlowState, ELY_FlowState::Error);
	World->EndPlay(EEndPlayReason::Quit);
	GEngine->DestroyWorldContext(World);
	World->DestroyWorld(false);
	return true;
}
#endif
