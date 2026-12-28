#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFlow/LY_AreaObjectiveCondition.h"
#include "GameFlow/LY_ChestComponent.h"
#include "GameFlow/LY_ChestGuideComponent.h"
#include "GameFlow/LY_CompletionComponent.h"
#include "Components/TextBlock.h"
#include "GameFlow/LY_GameFlowManager.h"
#include "GameFlow/LY_ObjectiveComponent.h"
#include "GameFlow/LY_ObjectiveGuideComponent.h"
#include "GameFlow/LY_RespawnComponent.h"
#include "Puzzle/LY_PuzzleConfigDataAsset.h"
#include "Player/LY_ObjectiveGuideWidget.h"
#include "Player/LY_ChallengeHUD.h"
#include "Animation/UMGSequencePlayer.h"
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
	const auto* Completion = FlowClass->GetDefaultObject<ALY_GameFlowManager>()->CompletionComponent.Get();
	if (!TestNotNull(TEXT("Completion widget class"), Completion->CompletionWidgetClass.Get())) return false;
	TestFalse(TEXT("Completion message configured"), Completion->CompletionMessage.IsEmptyOrWhitespace());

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
		auto* Teach = NewObject<ULY_Condition_PuzzleSolved>(Tasks);
		auto* Skip = NewObject<ULY_Condition_PuzzleSolved>(Tasks);
		auto* Start = NewObject<ULY_Condition_ChallengeStarted>(Tasks);
		auto* Finish = NewObject<ULY_Condition_PuzzleSolved>(Tasks);
		auto* Last = NewObject<ULY_Condition_PuzzleSolved>(Tasks);
		Teach->Puzzle = Tutorial;
		Skip->Puzzle = EarlyRing;
		Start->Puzzle = Sequence;
		Finish->Puzzle = Sequence;
		Last->Puzzle = Ring;
		Tasks->Objectives = {Step(TEXT("Teach"), Teach), Step(TEXT("Early"), Skip), Step(TEXT("Start"), Start),
			Step(TEXT("Finish"), Finish), Step(TEXT("Last"), Last)};
#if WITH_EDITOR
		// 此处是 Game 世界，即便有测试值也必须从第一项开始。
		Flow->PIEStartObjective = 3;
#endif
		Flow->bEnableObjectiveGuide = true;
		Tasks->Objectives[0].GuideTarget = Tutorial;
		Tasks->Objectives[4].GuideTarget = Ring;
		Tasks->Objectives[2].GuideTarget = Sequence;
		Flow->bEnableRespawn = true;
		for (auto& Row : Tasks->Objectives) Row.RespawnPoint = Tutorial;
		Tasks->Objectives[3].RespawnPoint = Sequence;
		Tasks->Objectives[4].RespawnPoint = Ring;

		auto* Chest = World->SpawnActor<ALY_Chest>();
		Flow->bEnableChests = true;
		Flow->bEnableChestGuide = true;
		Flow->ChestComponent->RegisteredChests.AddDefaulted_GetRef().ChestActor = Chest;
		World->SetBegunPlay(true);
		Chest->DispatchBeginPlay();
		Flow->DispatchBeginPlay();
		TestFalse(TEXT("No binding before initial sync"), Tutorial->OnPuzzleSolved.IsBound());
		World->GetTimerManager().Tick(1.f / 60.f);
		TestEqual(TEXT("Running with both systems"), Flow->FlowState, ELY_FlowState::Running);
		TestFalse(TEXT("Objectives are event driven"), Tasks->PrimaryComponentTick.bCanEverTick);
		TestEqual(TEXT("First objective follows array order"), Tasks->GetCurrentObjectiveID(), FName(TEXT("Teach")));
		auto* Guide = Flow->ObjectiveGuideComponent.Get();
		TestTrue(TEXT("Initial respawn point"), Flow->RespawnComponent->CurrentPoint == Tutorial);
		TestTrue(TEXT("Initial guide after startup"), Guide->GetGuideTarget() == Tutorial);
		TestEqual(TEXT("Main marker size"), Guide->MarkerSize, 46.f);
		TestTrue(TEXT("Inner track"), Guide->EdgePadding > Flow->ChestGuideComponent->EdgePadding);
		TestTrue(TEXT("Listening for tutorial"), Tutorial->OnPuzzleSolved.IsBound());
		TestFalse(TEXT("Later steps do not listen"), EarlyRing->OnPuzzleSolved.IsBound() || Ring->OnPuzzleSolved.IsBound() ||
			Sequence->OnPuzzleStateChanged.IsBound() || Sequence->OnPuzzleSolved.IsBound());

		Tasks->Objectives.Reset();
		TestEqual(TEXT("Runtime plan survives editor changes"), Tasks->GetTotalObjectiveCount(), 5);
		EarlyRing->MarkPuzzleSolved();
		TestEqual(TEXT("An early solve cannot advance the current objective"), Tasks->GetCompletedObjectiveCount(), 0);
		Tutorial->MarkPuzzleSolved();
		Tutorial->MarkPuzzleSolved();
		TestEqual(TEXT("Skip satisfied step once"), Tasks->GetCurrentObjectiveIndex(), 2);
		TestTrue(TEXT("Skipped step recorded"), Tasks->IsObjectiveCompleted(TEXT("Early")));
		TestFalse(TEXT("Old listeners released"), Tutorial->OnPuzzleSolved.IsBound() || EarlyRing->OnPuzzleSolved.IsBound());
		TestTrue(TEXT("Guide skips satisfied objective"), Guide->GetGuideTarget() == Sequence);
		FLY_Objective Current;
		TestTrue(TEXT("Current step carries its own targets"), Tasks->GetCurrentObjective(Current) &&
			Current.ObjectiveID == TEXT("Start") && Current.GuideTarget == Sequence && Current.RespawnPoint == Tutorial);
		TestTrue(TEXT("Only challenge start is bound"), Sequence->OnPuzzleStateChanged.IsBound() && !Sequence->OnPuzzleSolved.IsBound());

		auto SetPuzzleState = [Sequence](ELY_PuzzleState State)
		{
			Sequence->PuzzleState = State;
			Sequence->OnPuzzleStateChanged.Broadcast(State);
		};
		SetPuzzleState(ELY_PuzzleState::ReleasingSeal);
		TestEqual(TEXT("Interaction accepted before demonstration"), Tasks->GetCurrentObjectiveID(), FName(TEXT("Finish")));
		TestTrue(TEXT("Unguided step updates respawn"), Flow->RespawnComponent->CurrentPoint == Sequence);
		TestNull(TEXT("No marker while solving"), Guide->GetGuideTarget());
		TestTrue(TEXT("Waiting for all rounds"), !Sequence->OnPuzzleStateChanged.IsBound() && Sequence->OnPuzzleSolved.IsBound());
		SetPuzzleState(ELY_PuzzleState::RoundFailed);
		Sequence->OnPuzzleFailed.Broadcast();
		SetPuzzleState(ELY_PuzzleState::Sealed);
		TestTrue(TEXT("Failure never restores start objective"), Tasks->IsObjectiveCompleted(TEXT("Start")) &&
			Tasks->GetCurrentObjectiveID() == TEXT("Finish"));
		SetPuzzleState(ELY_PuzzleState::ReleasingSeal);
		TestFalse(TEXT("Failure does not solve the puzzle"), Sequence->IsPuzzleSolved());
		Sequence->CompletedRounds = 1;
		Sequence->OnRoundComplete.Broadcast(1);
		SetPuzzleState(ELY_PuzzleState::Sealed);
		TestTrue(TEXT("Inter-round seal still counts as started"), Start->IsSatisfied());
		TestEqual(TEXT("Retry and one round do not complete sequence"), Tasks->GetCompletedObjectiveCount(), 3);
		Sequence->PuzzleConfig = NewObject<ULY_PuzzleConfigDataAsset>(Sequence);
		SetPuzzleState(ELY_PuzzleState::WaitingInput);
		Sequence->InterruptRound();
		Sequence->InterruptRound();
		TestTrue(TEXT("Death interrupts only the current round"), Sequence->CompletedRounds == 1 &&
			Sequence->PuzzleState == ELY_PuzzleState::Sealed && Tasks->GetCurrentObjectiveID() == TEXT("Finish"));
		Sequence->CompletedRounds = 3;
		auto* Source = CreateWidget<ULY_ObjectiveGuideWidget>(World, Guide->GuideWidgetClass);
		if (!TestNotNull(TEXT("Objective marker widget"), Source)) return;
		auto MarkerSlate = Source->TakeWidget();
		Source->PlaceMarker(FVector2D(0, 0), FVector2D(1, 0), true);
		Source->Reveal(false);
		Source->FlushAnimations();
		auto* Icon = Source->GetWidgetFromName(TEXT("ObjectiveIcon"));
		auto* Focus = Source->GetWidgetFromName(TEXT("Focus"));
		auto* Flash = Source->GetWidgetFromName(TEXT("Flash"));
		if (!TestTrue(TEXT("Reveal animation bound"), Icon && Focus && Flash && Source->ActiveSequencePlayers.Num() == 1)) return;
		auto* Player = Source->ActiveSequencePlayers[0].Get();
		auto Advance = [Player, Source](float Seconds)
		{
			Player->Tick(Seconds);
			Source->FlushAnimations();
		};
		TestTrue(TEXT("Icon starts transparent"), Icon->GetRenderOpacity() < .01f);
		Advance(.25f);
		TestTrue(TEXT("Focus contracts and icon stays full size"), Focus->GetRenderTransform().Scale.X < .5 &&
			Icon->GetRenderOpacity() > .98f && Icon->GetRenderTransform().Scale.X == 1.);
		Advance(.18f);
		TestTrue(TEXT("Flash after contraction"), Flash->GetRenderOpacity() > .9f && Focus->GetRenderOpacity() < .01f);
		Advance(.2f);
		TestTrue(TEXT("Settles back to icon"), Flash->GetRenderOpacity() < .01f && Icon->GetRenderOpacity() > .98f);
		Flow->SetTimedChallengeVisible(Source, true);
		SetPuzzleState(ELY_PuzzleState::AllComplete);
		Sequence->MarkPuzzleSolved();
		Sequence->MarkPuzzleSolved();
		TestEqual(TEXT("Sequence advances once"), Tasks->GetCurrentObjectiveID(), FName(TEXT("Last")));
		TestTrue(TEXT("Only final ring is bound"), Ring->OnPuzzleSolved.IsBound() && !Sequence->OnPuzzleSolved.IsBound());
		Chest->Unlock();
		TestTrue(TEXT("Suppression keeps targets but stops both projections"), Guide->GetGuideTarget() == Ring &&
			!Guide->IsComponentTickEnabled() && !Flow->ChestGuideComponent->IsComponentTickEnabled());
		Flow->SetTimedChallengeVisible(Source, false);
		TestTrue(TEXT("Both markers resume"), Guide->IsComponentTickEnabled() && Flow->ChestGuideComponent->IsComponentTickEnabled());
		Ring->MarkPuzzleSolved();
		Ring->MarkPuzzleSolved();
		TestTrue(TEXT("All objectives completed in order"), Tasks->AreAllObjectivesCompleted() &&
			Tasks->GetCompletedObjectiveIDs() == TArray<FName>{TEXT("Teach"), TEXT("Early"), TEXT("Start"), TEXT("Finish"), TEXT("Last")});
		TestTrue(TEXT("Final respawn survives completion"), Flow->RespawnComponent->CurrentPoint == Ring);
		TestNull(TEXT("Clear final objective guide"), Guide->GetGuideTarget());
		TestFalse(TEXT("Last listener removed"), Ring->OnPuzzleSolved.IsBound());
		TestTrue(TEXT("No stale current step"), !Tasks->GetCurrentObjective(Current) && Current.ObjectiveID.IsNone() &&
			Tasks->GetCurrentObjectiveID().IsNone() && Tasks->GetCurrentObjectiveIndex() == INDEX_NONE);
		TestEqual(TEXT("Main objectives do not finish the level"), Flow->FlowState, ELY_FlowState::Running);
		TestEqual(TEXT("Unopened chest remains guided"), Flow->ChestGuideComponent->GetCandidateCount(), 1);
		Chest->Open();
		TestTrue(TEXT("Chest progress still updates"), Flow->ChestComponent->AreAllChestsOpened());
		TestEqual(TEXT("Opening the chest removes the marker"), Flow->ChestGuideComponent->GetCandidateCount(), 0);
	});

	WithWorld([&](UWorld* World, ALY_GameFlowManager* Flow, ULY_ObjectiveComponent* Tasks)
	{
		auto* Tutorial = World->SpawnActor<ALY_TutorialPuzzleManager>();
		auto* Teach = NewObject<ULY_Condition_PuzzleSolved>(Tasks);
		Teach->Puzzle = Tutorial;
		Tasks->Objectives = {Step(TEXT("Pending"), Teach)};
		World->SetBegunPlay(true);
		Flow->DispatchBeginPlay();
		World->GetTimerManager().Tick(1.f / 60.f);
		TestTrue(TEXT("Pending condition listens"), Tutorial->OnPuzzleSolved.IsBound());
		Flow->Destroy();
		TestFalse(TEXT("Shutdown unbinds pending condition"), Tutorial->OnPuzzleSolved.IsBound());
		Tutorial->MarkPuzzleSolved();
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
			TestFalse(TEXT("Invalid plan binds nothing"), Tutorial->OnPuzzleSolved.IsBound());
			Invalid->Destroy();
		};
		auto* Valid = NewObject<ULY_Condition_PuzzleSolved>();
		Valid->Puzzle = Tutorial;
		Reject({}, TEXT("Objectives is empty"));
		Reject({Step(NAME_None, Valid)}, TEXT("Missing Objective ID"));
		Reject({Step(TEXT("A"), Valid), Step(TEXT("A"), Valid)}, TEXT("Duplicate Objective ID"));
		Reject({Step(TEXT("A"), nullptr)}, TEXT("missing Condition"));
		Reject({Step(TEXT("A"), Valid), Step(TEXT("B"), NewObject<ULY_Condition_PuzzleSolved>())}, TEXT("Missing puzzle"));
		Reject({Step(TEXT("A"), NewObject<ULY_Condition_ChallengeStarted>())}, TEXT("Missing sequence puzzle manager"));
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
	WithWorld([&](UWorld* World, ALY_GameFlowManager* Flow, ULY_ObjectiveComponent*)
	{
		auto* Class = LoadClass<ULY_ChallengeHUD>(nullptr,
			TEXT("/Game/UI/HUD/WBP_LY_SequencePuzzleHUD.WBP_LY_SequencePuzzleHUD_C"));
		if (!TestNotNull(TEXT("Challenge HUD"), Class)) return;
		auto* HUD = CreateWidget<ULY_ChallengeHUD>(World, Class);
		if (!TestNotNull(TEXT("Create challenge HUD"), HUD)) return;
		auto Slate = HUD->TakeWidget();
		UWidget* Timer = HUD->GetWidgetFromName(TEXT("Overlay_Timer"));
		if (!TestNotNull(TEXT("Timer panel"), Timer)) return;
		TestFalse(TEXT("HUD alone does not hide guides"), Flow->AreGuidesSuppressed());
		Timer->SetVisibility(ESlateVisibility::HitTestInvisible);
		World->GetTimerManager().Tick(1.f / 60.f);
		TestTrue(TEXT("Visible timer suppresses guides"), Flow->AreGuidesSuppressed());
	});
	WithWorld([&](UWorld* World, ALY_GameFlowManager*, ULY_ObjectiveComponent*)
	{
		auto* Screen = CreateWidget<ULY_CompletionWidget>(World, Completion->CompletionWidgetClass);
		if (!TestNotNull(TEXT("Create completion widget"), Screen)) return;
		auto Slate = Screen->TakeWidget();
		auto* Message = Cast<UTextBlock>(Screen->GetWidgetFromName(TEXT("Text_Congratulations")));
		auto* Dim = Screen->GetWidgetFromName(TEXT("Image_DimBackground"));
		if (!TestNotNull(TEXT("Completion text"), Message) || !TestNotNull(TEXT("Dim layer"), Dim)) return;
		TestNotNull(TEXT("Completion font asset"), Message->GetFont().FontObject.Get());
		TestEqual(TEXT("No initial text flash"), Message->GetRenderOpacity(), 0.f);
		TestEqual(TEXT("Scene initially visible"), Dim->GetRenderOpacity(), 0.f);
	});
	return true;
}
#endif
