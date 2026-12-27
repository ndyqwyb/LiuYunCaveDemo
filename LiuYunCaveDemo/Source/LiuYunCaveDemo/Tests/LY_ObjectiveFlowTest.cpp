#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFlow/LY_AreaObjectiveCondition.h"
#include "GameFlow/LY_ChestComponent.h"
#include "GameFlow/LY_ChestGuideComponent.h"
#include "GameFlow/LY_GameFlowManager.h"
#include "GameFlow/LY_ObjectiveComponent.h"
#include "GameFlow/LY_ObjectiveTrigger.h"
#include "Components/BoxComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "GameFlow/LY_PuzzleObjectiveConditions.h"
#include "GameFlow/LY_WindObjectiveCondition.h"
#include "Mechanics/LY_Chest.h"
#include "Puzzle/LY_SequencePuzzleManager.h"
#include "Puzzle/LY_ToggleRingPuzzleManager.h"
#include "Puzzle/LY_TutorialPuzzleManager.h"
#include "TimerManager.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLYObjectiveFlowTest, "LiuYun.GameFlow.Objectives",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FLYObjectiveFlowTest::RunTest(const FString&)
{
	UClass* FlowClass = LoadClass<ALY_GameFlowManager>(nullptr,
		TEXT("/Game/GameFlow/BP_LY_GameFlowManager.BP_LY_GameFlowManager_C"));
	if (!TestNotNull(TEXT("Flow blueprint"), FlowClass)) return false;

	auto WithWorld = [FlowClass](auto Scenario)
	{
		UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
		GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
		World->InitializeActorsForPlay(FURL());
		auto* Flow = World->SpawnActor<ALY_GameFlowManager>(FlowClass);
		Flow->bEnableObjectives = true;
		Scenario(World, Flow, Flow->ObjectiveComponent.Get());
		World->EndPlay(EEndPlayReason::Quit);
		GEngine->DestroyWorldContext(World);
		World->DestroyWorld(false);
	};
	auto Step = [](FName ID, ULY_ObjectiveCondition* Condition)
	{
		FLY_Objective Row;
		Row.ObjectiveID = ID;
		Row.Condition = Condition;
		return Row;
	};

	WithWorld([&](UWorld* World, ALY_GameFlowManager* Flow, ULY_ObjectiveComponent* Tasks)
	{
		// 谜题没有关卡配表，不分发其 BeginPlay。只改变真实管理器的状态并发送对应事件。
		auto* Tutorial = World->SpawnActor<ALY_TutorialPuzzleManager>();
		auto* Sequence = World->SpawnActor<ALY_SequencePuzzleManager>();
		auto* Ring = World->SpawnActor<ALY_ToggleRingPuzzleManager>();
		auto* EarlyRing = World->SpawnActor<ALY_ToggleRingPuzzleManager>();
		auto* Teach = NewObject<ULY_Condition_TutorialSolved>(Tasks);
		auto* Skip = NewObject<ULY_Condition_RingSolved>(Tasks);
		auto* Start = NewObject<ULY_Condition_ChallengeStarted>(Tasks);
		auto* Finish = NewObject<ULY_Condition_SequenceCompleted>(Tasks);
		auto* Last = NewObject<ULY_Condition_RingSolved>(Tasks);
		Teach->Puzzle = Tutorial;
		Skip->Puzzle = EarlyRing;
		Start->Puzzle = Sequence;
		Finish->Puzzle = Sequence;
		Last->Puzzle = Ring;
		Tasks->Objectives = {Step(TEXT("Teach"), Teach), Step(TEXT("Early"), Skip), Step(TEXT("Start"), Start),
			Step(TEXT("Finish"), Finish), Step(TEXT("Last"), Last)};
		Tasks->Objectives[2].GuideTarget = Sequence;
		Tasks->Objectives[2].RespawnPoint = Tutorial;

		auto* Chest = World->SpawnActor<ALY_Chest>();
		Flow->bEnableChests = true;
		Flow->bEnableChestGuide = true;
		Flow->ChestComponent->RegisteredChests.AddDefaulted_GetRef().ChestActor = Chest;
		World->SetBegunPlay(true);
		Chest->DispatchBeginPlay();
		Flow->DispatchBeginPlay();
		TestFalse(TEXT("No binding before initial sync"), Tutorial->OnSolved.IsBound());
		World->GetTimerManager().Tick(1.f / 60.f);
		TestEqual(TEXT("Running with both systems"), Flow->FlowState, ELY_FlowState::Running);
		TestFalse(TEXT("Objectives are event driven"), Tasks->PrimaryComponentTick.bCanEverTick);
		TestEqual(TEXT("First objective follows array order"), Tasks->GetCurrentObjectiveID(), FName(TEXT("Teach")));
		TestTrue(TEXT("Listening for tutorial"), Tutorial->OnSolved.IsBound());
		TestFalse(TEXT("Later steps do not listen"), EarlyRing->OnSolved.IsBound() || Ring->OnSolved.IsBound() ||
			Sequence->OnPuzzleStateChanged.IsBound() || Sequence->OnPuzzleCompleted.IsBound());

		Tasks->Objectives.Reset();
		TestEqual(TEXT("Runtime plan survives editor changes"), Tasks->GetTotalObjectiveCount(), 5);
		EarlyRing->bSolved = true;
		EarlyRing->OnSolved.Broadcast();
		TestEqual(TEXT("An early solve cannot advance the current objective"), Tasks->GetCompletedObjectiveCount(), 0);
		Tutorial->bSolved = true;
		Tutorial->OnSolved.Broadcast();
		Tutorial->OnSolved.Broadcast();
		TestEqual(TEXT("Skip satisfied step once"), Tasks->GetCurrentObjectiveIndex(), 2);
		TestTrue(TEXT("Skipped step recorded"), Tasks->IsObjectiveCompleted(TEXT("Early")));
		TestFalse(TEXT("Old listeners released"), Tutorial->OnSolved.IsBound() || EarlyRing->OnSolved.IsBound());
		FLY_Objective Current;
		TestTrue(TEXT("Current step carries its own targets"), Tasks->GetCurrentObjective(Current) &&
			Current.ObjectiveID == TEXT("Start") && Current.GuideTarget == Sequence && Current.RespawnPoint == Tutorial);
		TestTrue(TEXT("Only challenge start is bound"), Sequence->OnPuzzleStateChanged.IsBound() && !Sequence->OnPuzzleCompleted.IsBound());

		auto SetPuzzleState = [Sequence](ELY_PuzzleState State)
		{
			Sequence->PuzzleState = State;
			Sequence->OnPuzzleStateChanged.Broadcast(State);
		};
		SetPuzzleState(ELY_PuzzleState::ReleasingSeal);
		TestEqual(TEXT("Interaction accepted before demonstration"), Tasks->GetCurrentObjectiveID(), FName(TEXT("Finish")));
		TestTrue(TEXT("Waiting for all rounds"), !Sequence->OnPuzzleStateChanged.IsBound() && Sequence->OnPuzzleCompleted.IsBound());
		SetPuzzleState(ELY_PuzzleState::RoundFailed);
		Sequence->OnPuzzleFailed.Broadcast();
		SetPuzzleState(ELY_PuzzleState::Sealed);
		TestTrue(TEXT("Failure never restores start objective"), Tasks->IsObjectiveCompleted(TEXT("Start")) &&
			Tasks->GetCurrentObjectiveID() == TEXT("Finish"));
		SetPuzzleState(ELY_PuzzleState::ReleasingSeal);
		Sequence->CompletedRounds = 1;
		Sequence->OnRoundComplete.Broadcast(1);
		SetPuzzleState(ELY_PuzzleState::Sealed);
		TestTrue(TEXT("Inter-round seal still counts as started"), Start->IsSatisfied());
		TestEqual(TEXT("Retry and one round do not complete sequence"), Tasks->GetCompletedObjectiveCount(), 3);
		Sequence->CompletedRounds = 3;
		SetPuzzleState(ELY_PuzzleState::AllComplete);
		Sequence->OnPuzzleCompleted.Broadcast();
		Sequence->OnPuzzleCompleted.Broadcast();
		TestEqual(TEXT("Sequence advances once"), Tasks->GetCurrentObjectiveID(), FName(TEXT("Last")));
		TestTrue(TEXT("Only final ring is bound"), Ring->OnSolved.IsBound() && !Sequence->OnPuzzleCompleted.IsBound());
		Chest->Unlock();
		Ring->bSolved = true;
		Ring->OnSolved.Broadcast();
		Ring->OnSolved.Broadcast();
		TestTrue(TEXT("All objectives completed in order"), Tasks->AreAllObjectivesCompleted() &&
			Tasks->GetCompletedObjectiveIDs() == TArray<FName>{TEXT("Teach"), TEXT("Early"), TEXT("Start"), TEXT("Finish"), TEXT("Last")});
		TestFalse(TEXT("Last listener removed"), Ring->OnSolved.IsBound());
		TestTrue(TEXT("No stale current step"), !Tasks->GetCurrentObjective(Current) && Current.ObjectiveID.IsNone() &&
			Tasks->GetCurrentObjectiveID().IsNone() && Tasks->GetCurrentObjectiveIndex() == INDEX_NONE);
		TestEqual(TEXT("Main objectives do not finish the level"), Flow->FlowState, ELY_FlowState::Running);
		TestEqual(TEXT("Unopened chest remains guided"), Flow->ChestGuideComponent->GetCandidateCount(), 1);
		Chest->Open();
		TestTrue(TEXT("Chest progress still updates"), Flow->ChestComponent->AreAllRequiredChestsOpened());
		TestEqual(TEXT("Opening the chest removes the marker"), Flow->ChestGuideComponent->GetCandidateCount(), 0);
	});

	WithWorld([&](UWorld* World, ALY_GameFlowManager* Flow, ULY_ObjectiveComponent* Tasks)
	{
		auto* Tutorial = World->SpawnActor<ALY_TutorialPuzzleManager>();
		auto* Teach = NewObject<ULY_Condition_TutorialSolved>(Tasks);
		Teach->Puzzle = Tutorial;
		Tasks->Objectives = {Step(TEXT("Pending"), Teach)};
		World->SetBegunPlay(true);
		Flow->DispatchBeginPlay();
		World->GetTimerManager().Tick(1.f / 60.f);
		TestTrue(TEXT("Pending condition listens"), Tutorial->OnSolved.IsBound());
		Flow->Destroy();
		TestFalse(TEXT("Shutdown unbinds pending condition"), Tutorial->OnSolved.IsBound());
		Tutorial->OnSolved.Broadcast();
		TestTrue(TEXT("Shutdown clears runtime progress"), Tasks->GetTotalObjectiveCount() == 0 &&
			Tasks->GetCompletedObjectiveCount() == 0 && !Tasks->AreAllObjectivesCompleted());

		auto Reject = [&](TArray<FLY_Objective> Rows, const TCHAR* Error)
		{
			AddExpectedError(Error, EAutomationExpectedErrorFlags::Contains, 1);
			auto* Invalid = World->SpawnActorDeferred<ALY_GameFlowManager>(FlowClass, FTransform::Identity);
			Invalid->bEnableObjectives = true;
			Invalid->ObjectiveComponent->Objectives = MoveTemp(Rows);
			Invalid->FinishSpawning(FTransform::Identity);
			TestEqual(Error, Invalid->FlowState, ELY_FlowState::Error);
			TestFalse(TEXT("Invalid plan binds nothing"), Tutorial->OnSolved.IsBound());
			Invalid->Destroy();
		};
		auto* Valid = NewObject<ULY_Condition_TutorialSolved>();
		Valid->Puzzle = Tutorial;
		Reject({}, TEXT("Objectives is empty"));
		Reject({Step(NAME_None, Valid)}, TEXT("Missing Objective ID"));
		Reject({Step(TEXT("A"), Valid), Step(TEXT("A"), Valid)}, TEXT("Duplicate Objective ID"));
		Reject({Step(TEXT("A"), nullptr)}, TEXT("missing Condition"));
		Reject({Step(TEXT("A"), Valid), Step(TEXT("B"), NewObject<ULY_Condition_TutorialSolved>())}, TEXT("Missing tutorial puzzle manager"));
		Reject({Step(TEXT("A"), NewObject<ULY_Condition_ChallengeStarted>())}, TEXT("Missing sequence puzzle manager"));
		Reject({Step(TEXT("A"), NewObject<ULY_Condition_RingSolved>())}, TEXT("Missing ring puzzle manager"));
		Reject({Step(TEXT("A"), NewObject<ULY_Condition_ReachArea>())}, TEXT("Missing Trigger"));
		Reject({Step(TEXT("A"), NewObject<ULY_Condition_EnterWindField>())}, TEXT("Missing WindField"));
	});
	WithWorld([&](UWorld* World, ALY_GameFlowManager* Flow, ULY_ObjectiveComponent* Tasks)
	{
		UClass* TriggerClass = LoadClass<ALY_ObjectiveTrigger>(nullptr,
			TEXT("/Game/GameFlow/BP_LY_ObjectiveTrigger.BP_LY_ObjectiveTrigger_C"));
		if (!TestNotNull(TEXT("Trigger blueprint"), TriggerClass)) return;
		auto* A = World->SpawnActor<ALY_ObjectiveTrigger>(TriggerClass, FVector(1000,0,0), FRotator::ZeroRotator);
		auto* B = World->SpawnActor<ALY_ObjectiveTrigger>(TriggerClass, FVector(2000,0,0), FRotator::ZeroRotator);
		auto* PC = World->SpawnActor<APlayerController>();
		auto* Player = World->SpawnActor<ACharacter>();
		auto* Other = World->SpawnActor<ACharacter>(FVector(-1000,0,0), FRotator::ZeroRotator);
		PC->SetPawn(Player);
		auto* First = NewObject<ULY_Condition_ReachArea>(Tasks);
		auto* Second = NewObject<ULY_Condition_ReachArea>(Tasks);
		First->Trigger = A;
		Second->Trigger = B;
		Tasks->Objectives = {Step(TEXT("First"), First), Step(TEXT("Second"), Second)};
		TestFalse(TEXT("Both areas start disabled"), A->Box->IsQueryCollisionEnabled() || B->Box->IsQueryCollisionEnabled());
		World->SetBegunPlay(true);
		Player->DispatchBeginPlay();
		Other->DispatchBeginPlay();
		A->DispatchBeginPlay();
		B->DispatchBeginPlay();
		Flow->DispatchBeginPlay();
		World->GetTimerManager().Tick(1.f / 60.f);
		TestTrue(TEXT("Only A listens"), A->Box->IsQueryCollisionEnabled() && !B->Box->IsQueryCollisionEnabled());
		auto Move = [](ACharacter* Pawn, const FVector& Position)
		{
			Pawn->SetActorLocation(Position, false, nullptr, ETeleportType::TeleportPhysics);
		};
		Move(Player, B->GetActorLocation());
		Move(Player, FVector::ZeroVector);
		Move(Other, A->GetActorLocation());
		TestEqual(TEXT("No credit for future area or other pawn"), Tasks->GetCompletedObjectiveCount(), 0);
		Move(Other, FVector(-1000,0,0));
		Move(Player, A->GetActorLocation());
		TestTrue(TEXT("A releases before B listens"), !A->Box->IsQueryCollisionEnabled() && B->Box->IsQueryCollisionEnabled());
		TestEqual(TEXT("Early visit to B forgotten"), Tasks->GetCurrentObjectiveID(), FName(TEXT("Second")));
		Move(Player, B->GetActorLocation());
		TestTrue(TEXT("Current visit completes B"), Tasks->AreAllObjectivesCompleted());
		TestFalse(TEXT("Both areas released"), A->Box->IsQueryCollisionEnabled() || B->Box->IsQueryCollisionEnabled());
	});
	return true;
}
#endif
