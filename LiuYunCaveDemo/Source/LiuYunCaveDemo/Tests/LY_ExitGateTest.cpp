#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Mechanics/LY_Chest.h"
#include "Puzzle/LY_ExitGatePuzzle.h"
#include "GameFlow/LY_PuzzleObjectiveConditions.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLYExitGateTest, "LiuYun.GameFlow.ExitGate",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FLYExitGateTest::RunTest(const FString&)
{
	auto* Class = LoadClass<ALY_ExitGatePuzzle>(nullptr, TEXT("/Game/Puzzle/ExitGate/BP_LY_ExitGatePuzzle.BP_LY_ExitGatePuzzle_C"));
	if (!TestNotNull(TEXT("Exit gate blueprint"), Class)) return false;
	auto* World = UWorld::CreateWorld(EWorldType::Game, false);
	GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
	World->InitializeActorsForPlay(FURL());
	auto* Gate = World->SpawnActor<ALY_ExitGatePuzzle>(Class, FVector::ZeroVector, FRotator::ZeroRotator);
	auto* Free = World->SpawnActor<ALY_ExitGatePuzzle>(Class, FVector(1800,0,0), FRotator::ZeroRotator);
	auto* PC = World->SpawnActor<APlayerController>();
	auto* Player = World->SpawnActor<ACharacter>(FVector(500,0,100), FRotator::ZeroRotator);
	auto* Other = World->SpawnActor<ACharacter>(FVector(-500,0,100), FRotator::ZeroRotator);
	PC->Possess(Player);
	for (int32 Index = 0; Index < 5; ++Index)
		Gate->RequiredChests.Add(World->SpawnActor<ALY_Chest>(FVector(Index * 300,1000,0), FRotator::ZeroRotator));
	auto* Condition = NewObject<ULY_Condition_PuzzleSolved>();
	Condition->Puzzle = Gate;
	World->SetBegunPlay(true);
	Player->DispatchBeginPlay();
	Other->DispatchBeginPlay();
	for (ALY_Chest* Chest : Gate->RequiredChests)
	{
		Chest->DispatchBeginPlay();
		Chest->Unlock();
	}
	Gate->RequiredChests[3]->Open();
	Gate->DispatchBeginPlay();
	Free->DispatchBeginPlay();
	TestTrue(TEXT("Empty list starts open but unsolved"), Free->bIsOpen && !Free->IsPuzzleSolved());
	for (int32 Index : {1, 4, 0}) Gate->RequiredChests[Index]->Open();
	TestTrue(TEXT("Four opens and one unlock still block"), !Gate->bIsOpen &&
		Gate->Blocker->IsQueryCollisionEnabled() && !Gate->EntranceTrigger->IsQueryCollisionEnabled());
	Player->SetActorLocation(FVector(0,0,100), true);
	TestTrue(TEXT("Locked barrier stops player"), Player->GetActorLocation().X > 45.);
	Gate->RequiredChests[2]->Open();
	TestTrue(TEXT("Open without solving at the threshold"), Gate->bIsOpen &&
		!Gate->Blocker->IsQueryCollisionEnabled() && Gate->EntranceTrigger->IsQueryCollisionEnabled() && !Condition->IsSatisfied());
	Other->SetActorLocation(FVector(0,0,100));
	TestFalse(TEXT("Non-player ignored"), Condition->IsSatisfied());
	Other->SetActorLocation(FVector(-500,0,100));
	Player->SetActorLocation(FVector(0,0,100), true);
	TestTrue(TEXT("Player enters and completes once"), Condition->IsSatisfied() && !Gate->EntranceTrigger->IsQueryCollisionEnabled());
	World->EndPlay(EEndPlayReason::Quit);
	GEngine->DestroyWorldContext(World);
	World->DestroyWorld(false);
	return true;
}
#endif
