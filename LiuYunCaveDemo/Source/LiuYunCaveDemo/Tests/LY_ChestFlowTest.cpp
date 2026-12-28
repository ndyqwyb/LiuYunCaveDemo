#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFlow/LY_ChestComponent.h"
#include "GameFlow/LY_ChestGuideComponent.h"
#include "GameFlow/LY_GameFlowManager.h"
#include "Mechanics/LY_Chest.h"
#include "Player/LY_ChestGuideWidget.h"
#include "TimerManager.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLYChestFlowTest, "LiuYun.GameFlow.Chests",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FLYChestFlowTest::RunTest(const FString&)
{
	UClass* FlowClass = LoadClass<ALY_GameFlowManager>(nullptr,
		TEXT("/Game/GameFlow/BP_LY_GameFlowManager.BP_LY_GameFlowManager_C"));
	UClass* WidgetClass = LoadClass<ULY_ChestGuideWidget>(nullptr,
		TEXT("/Game/UI/HUD/WBP_LY_ChestGuide.WBP_LY_ChestGuide_C"));
	if (!TestNotNull(TEXT("Flow blueprint"), FlowClass) || !TestNotNull(TEXT("Guide widget"), WidgetClass)) return false;

	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
	World->InitializeActorsForPlay(FURL());
	auto SpawnChest = [World](double X)
	{
		return World->SpawnActor<ALY_Chest>(FVector(X, 0, 0), FRotator::ZeroRotator);
	};
	auto Entry = [](int32 ID, ALY_Chest* Actor, bool bGuide = true)
	{
		FLY_RegisteredChest Row;
		Row.ChestID = ID;
		Row.ChestActor = Actor;
		Row.bEnableGuide = bGuide;
		return Row;
	};
	auto* Early = SpawnChest(500);
	auto* DuringInit = SpawnChest(1000);
	auto* Available = SpawnChest(1500);
	auto* Unguided = SpawnChest(2000);
	auto* Extra = SpawnChest(2500);
	auto* Flow = World->SpawnActor<ALY_GameFlowManager>(FlowClass);
	Flow->bEnableChests = true;
	Flow->bEnableChestGuide = true;
	auto* Progress = Flow->ChestComponent.Get();
	auto* Guide = Flow->ChestGuideComponent.Get();
	TestTrue(TEXT("Blueprint reuses the M6 guide widget"), Guide->GuideWidgetClass.Get() == WidgetClass);
	Progress->RegisteredChests = {Entry(12, Early), Entry(8, Extra),
		Entry(5, Unguided, false), Entry(2, DuringInit), Entry(1, Available)};

	World->SetBegunPlay(true);
	Early->DispatchBeginPlay();
	Early->Unlock();
	Early->Open();
	Flow->DispatchBeginPlay();
	DuringInit->DispatchBeginPlay();
	DuringInit->Unlock();
	DuringInit->Open();
	Available->Unlock();
	Available->DispatchBeginPlay();
	Unguided->DispatchBeginPlay();
	Extra->DispatchBeginPlay();
	TestFalse(TEXT("Guide sleeps before initial sync"), Guide->IsComponentTickEnabled());
	World->GetTimerManager().Tick(1.f / 60.f);
	TestEqual(TEXT("Flow running"), Flow->FlowState, ELY_FlowState::Running);
	TestFalse(TEXT("Progress is event driven"), Progress->PrimaryComponentTick.bCanEverTick);
	TestEqual(TEXT("Sparse IDs count by registration"), Progress->GetTotalChestCount(), 5);
	TestTrue(TEXT("Lookup by ID"), Progress->GetChestByID(8) == Extra);
	TestNull(TEXT("Missing ID"), Progress->GetChestByID(4));
	TestFalse(TEXT("Missing ID is locked"), Progress->IsChestUnlocked(4));
	TestTrue(TEXT("Initial sync includes both early opens"), Progress->GetOpenedChestIDs() == TArray<int32>{2, 12});
	TestTrue(TEXT("Initial availability"), Progress->IsChestUnlocked(1) && !Progress->IsChestOpened(1));
	TestEqual(TEXT("One initial candidate"), Guide->GetCandidateCount(), 1);
	TestTrue(TEXT("Initial candidate enables tick"), Guide->IsComponentTickEnabled());

	// 模拟在 PIE 运行时重排或清空编辑器中的配置，当前绑定和查询应保持一致。
	Progress->RegisteredChests.Reset();
	TestTrue(TEXT("Runtime registry survives editor changes"), Progress->GetChestByID(12) == Early);

	Available->Open();
	Available->Open();
	Available->OnChestOpened.Broadcast(Available);
	TestEqual(TEXT("Repeated opens count once"), Progress->GetOpenedChestCount(), 3);
	TestFalse(TEXT("No candidates stops tick"), Guide->IsComponentTickEnabled());
	Unguided->Unlock();
	TestEqual(TEXT("Unguided chest stays out of candidates"), Guide->GetCandidateCount(), 0);
	TestFalse(TEXT("Unlock alone does not satisfy completion"), Progress->AreAllChestsOpened());
	Extra->Unlock();
	TestTrue(TEXT("Extra candidate wakes guide"), Guide->IsComponentTickEnabled());
	TestEqual(TEXT("Extra candidate included"), Guide->GetCandidateCount(), 1);
	Unguided->Open();
	TestEqual(TEXT("Unguided chest counts toward progress"), Progress->GetOpenedChestCount(), 4);
	TestFalse(TEXT("Extra chest still unopened"), Progress->AreAllChestsOpened());
	Extra->Open();
	TestTrue(TEXT("All registered chests opened"), Progress->AreAllChestsOpened());
	TestTrue(TEXT("Stable sorted IDs"), Progress->GetOpenedChestIDs() == TArray<int32>{1, 2, 5, 8, 12});
	TestFalse(TEXT("Guide sleeps after last open"), Guide->IsComponentTickEnabled());

	Flow->Destroy();
	TestEqual(TEXT("Shutdown clears registration"), Progress->GetTotalChestCount(), 0);
	TestEqual(TEXT("Shutdown clears progress"), Progress->GetOpenedChestCount(), 0);
	TestFalse(TEXT("Inactive progress is incomplete"), Progress->AreAllChestsOpened());
	TestFalse(TEXT("Shutdown detaches guide"), Progress->OnChestStateChanged.IsBound());
	TestFalse(TEXT("Shutdown detaches chest listeners"), Extra->OnChestUnlocked.IsBound() || Extra->OnChestOpened.IsBound());

	auto Reject = [&](TArray<FLY_RegisteredChest> Rows, const TCHAR* Error)
	{
		AddExpectedError(Error, EAutomationExpectedErrorFlags::Contains, 1);
		auto* Invalid = World->SpawnActorDeferred<ALY_GameFlowManager>(FlowClass, FTransform::Identity);
		Invalid->bEnableChests = true;
		Invalid->ChestComponent->RegisteredChests = MoveTemp(Rows);
		Invalid->FinishSpawning(FTransform::Identity);
		TestEqual(Error, Invalid->FlowState, ELY_FlowState::Error);
		TestFalse(TEXT("Validation precedes binding"), Early->OnChestOpened.IsBound());
		Invalid->Destroy();
	};
	Reject({}, TEXT("RegisteredChests is empty"));
	Reject({Entry(0, Early)}, TEXT("Invalid Chest ID"));
	Reject({Entry(1, nullptr)}, TEXT("Missing chest actor"));
	Reject({Entry(1, Early), Entry(1, Extra)}, TEXT("Duplicate Chest ID"));
	Reject({Entry(1, Early), Entry(2, Early)}, TEXT("Duplicate chest actor"));

	World->EndPlay(EEndPlayReason::Quit);
	GEngine->DestroyWorldContext(World);
	World->DestroyWorld(false);
	return true;
}
#endif
