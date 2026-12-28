#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "Engine/Engine.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Mechanics/LY_WindField.h"
#include "Mechanics/LY_Chest.h"
#include "Player/LY_PlayerCharacter.h"
#include "Player/LY_InteractComponent.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FLYWindTest, "LiuYun.Wind.RoundTrip",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FLYWindTest::RunTest(const FString&)
{
	UClass* WindClass = LoadClass<ALY_WindField>(nullptr,
		TEXT("/Game/Mechanics/WindField/BP_LY_WindField.BP_LY_WindField_C"));
	if (!TestNotNull(TEXT("Wind blueprint"), WindClass)) return false;
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
	World->InitializeActorsForPlay(FURL());
	auto AddIsland = [World](double X, double Z)
	{
		AActor* Island = World->SpawnActor<AActor>();
		auto* Box = NewObject<UBoxComponent>(Island);
		Island->SetRootComponent(Box);
		Box->SetBoxExtent(FVector(900, 900, 100));
		Box->SetCollisionProfileName(TEXT("BlockAll"));
		Box->SetWorldLocation(FVector(X, 0, Z - 100));
		Box->RegisterComponent();
	};
	AddIsland(-1360, 600);
	AddIsland(1360, 1200);
	auto* Field = World->SpawnActor<ALY_WindField>(WindClass, FVector(0,0,600), FRotator::ZeroRotator);
	auto* FX = Field->FindComponentByClass<UNiagaraComponent>();
	TestTrue(TEXT("Wind lines, wisps and dust"), FX && FX->GetAsset() &&
		FX->GetAsset()->GetEmitterHandles().Num() == 3 && FX->IsAttachedTo(Field->ColumnVisuals));
	auto* Column = Field->FindComponentByClass<UStaticMeshComponent>();
	if (TestNotNull(TEXT("Whitebox column"), Column))
	{
		TestTrue(TEXT("Attached to scaled visuals"), Column->GetAttachParent() == Field->ColumnVisuals);
		TestTrue(TEXT("No solid base or overlap"), Column->GetCollisionEnabled() == ECollisionEnabled::NoCollision
			&& !Column->GetGenerateOverlapEvents());
		TestTrue(TEXT("Translucent column"), Column->GetMaterial(0) &&
			Column->GetMaterial(0)->GetBlendMode() == BLEND_Translucent);
		TestTrue(TEXT("Default cylinder size"), Column->Bounds.BoxExtent.Equals(FVector(400,400,725), 1));
		TestTrue(TEXT("Default cylinder center"), Column->Bounds.Origin.Equals(FVector(0,0,1325), 1));
		TestTrue(TEXT("Visual extension does not lift the player"), Field->GetCeilingWorldZ() == 1650
			&& !Field->ContainsCenter(FVector(0,0,1850), false)
			&& Field->Volume->Bounds.Origin.Z + Field->Volume->Bounds.BoxExtent.Z == 1650);
		Field->VisualTopExtension = 150;
		Field->FieldRadius = 500;
		Field->ColumnHeight = 800;
		Field->OnConstruction(Field->GetActorTransform());
		TestTrue(TEXT("Niagara follows field dimensions"), FX &&
			FX->GetComponentScale().Equals(FVector(1.25,1.25,950./1450.), .001));
		TestTrue(TEXT("Resized cylinder"), Column->Bounds.BoxExtent.Equals(FVector(500,500,475), 1));
		TestTrue(TEXT("Resized detection"), Field->ContainsCenter(FVector(490,0,1390), false)
			&& !Field->ContainsCenter(FVector(510,0,1390), false) && !Field->ContainsCenter(FVector(0,0,1410), false));
		TestTrue(TEXT("Visual base stays at field origin"),
			FMath::IsNearlyEqual(Column->Bounds.Origin.Z - Column->Bounds.BoxExtent.Z, 600.0, 1.0));
		Field->VisualTopExtension = 400;
		Field->FieldRadius = 400;
		Field->ColumnHeight = 1050;
		Field->OnConstruction(Field->GetActorTransform());
	}
	auto* Player = World->SpawnActor<ALY_PlayerCharacter>(FVector(0,0,710), FRotator::ZeroRotator);
	auto* First = World->SpawnActor<ALY_Chest>(FVector(3000,0,0), FRotator::ZeroRotator);
	auto* Last = World->SpawnActor<ALY_Chest>(FVector(3500,0,0), FRotator::ZeroRotator);
	Field->RequiredChests = {Last, First};
	auto* FreeField = World->SpawnActor<ALY_WindField>(FVector(6000,0,0), FRotator::ZeroRotator);
	auto* AlreadyOpened = World->SpawnActor<ALY_WindField>(FVector(8000,0,0), FRotator::ZeroRotator);
	AlreadyOpened->RequiredChests = {First};
	World->SetBegunPlay(true);
	FreeField->DispatchBeginPlay();
	TestTrue(TEXT("Empty list activates on start"), FreeField->bIsActive);
	TestEqual(TEXT("No startup fade"), FreeField->ActivationAlpha, 1.f);
	First->DispatchBeginPlay();
	First->Unlock();
	First->Open();
	AlreadyOpened->DispatchBeginPlay();
	TestTrue(TEXT("Previously opened chest counts"), AlreadyOpened->bIsActive);
	TestEqual(TEXT("Restored field fully visible"), AlreadyOpened->ActivationAlpha, 1.f);
	Field->DispatchBeginPlay();
	Last->DispatchBeginPlay();
	Player->DispatchBeginPlay();
	auto* Move = Player->GetCharacterMovement();
	Move->bRunPhysicsWithNoController = true;
	Move->GravityScale = 1.25f;
	Move->AirControl = .27f;
	Move->BrakingDecelerationFalling = 77.f;
	Move->RotationRate.Yaw = 475.;
	auto Step = [Move, World](int Frames, float Direction)
	{
		for (int i = 0; i < Frames; ++i)
		{
			World->TimeSeconds += 1.0 / 60;
			Move->AddInputVector(FVector(Direction,0,0));
			Move->TickComponent(1.f/60, LEVELTICK_All, &Move->PrimaryComponentTick);
		}
	};
	TestTrue(TEXT("Inactive hides column"), Column && Column->bHiddenInGame);
	TestFalse(TEXT("Initially inactive"), Player->bIsInWindField);
	Field->SetFieldActive(true);
	TestFalse(TEXT("Cannot bypass unopened chest"), Field->bIsActive);
	Last->Unlock();
	TestFalse(TEXT("Unsealing alone does not activate"), Field->bIsActive);
	Last->Open();
	TestTrue(TEXT("Opening last required chest activates field"), Field->bIsActive);
	TestTrue(TEXT("Active shows particles"), FX && !FX->bHiddenInGame);
	TestTrue(TEXT("Active shows column"), Column && !Column->bHiddenInGame);
	TestTrue(TEXT("Activate around player"), Player->bIsInWindField);
	TestEqual(TEXT("Capture before fade"), Field->ActivationAlpha, 0.f);
	auto FadeOut = [](UPrimitiveComponent* Part)
	{
		return Part && Part->GetCustomPrimitiveData().Data.Num() > 0
			? Part->GetCustomPrimitiveData().Data[0] : -1.f;
	};
	TestEqual(TEXT("Column initially transparent"), FadeOut(Column), 1.f);
	TestEqual(TEXT("Particles initially transparent"), FadeOut(FX), 1.f);
	TestEqual(TEXT("Wind turn rate"), Move->RotationRate.Yaw, double(Player->WindTurnRate));
	TestTrue(TEXT("Suppress prompts"), Player->InteractComponent->IsWindSuppressed());
	Step(30, 1);
	TestEqual(TEXT("Horizontal limit"), Move->Velocity.Size2D(), 200.0);
	TestEqual(TEXT("Cruise speed"), Move->Velocity.Z, 600.0);
	Field->SetFieldActive(false);
	TestEqual(TEXT("Stop mid-fade"), Field->ActivationAlpha, 0.f);
	TestTrue(TEXT("Shutdown stops particles"), FX && FX->bHiddenInGame && !FX->IsActive());
	TestTrue(TEXT("Shutdown hides column"), Column && Column->bHiddenInGame);
	TestFalse(TEXT("Mid-flight shutdown"), Player->bIsInWindField);
	TestEqual(TEXT("Restore previous turn rate"), Move->RotationRate.Yaw, 475.);
	TestFalse(TEXT("Restore interaction"), Player->InteractComponent->IsWindSuppressed());
	Player->SetActorLocation(FVector(350,350,1000));
	Field->ActivationFadeDuration = 0.f;
	Field->SetFieldActive(true);
	TestEqual(TEXT("Zero duration immediate"), Field->ActivationAlpha, 1.f);
	TestEqual(TEXT("Column visible"), FadeOut(Column), 0.f);
	TestEqual(TEXT("Particles visible"), FadeOut(FX), 0.f);
	TestFalse(TEXT("Box corner"), Player->bIsInWindField);
	Move->Velocity = FVector(0,0,-1800);
	Player->SetActorLocation(FVector(280,280,1000));
	Step(1,0);
	TestTrue(TEXT("Airborne capture inside same box"), Player->bIsInWindField);
	Player->SetActorLocation(FVector(290,290,1000));
	Step(1,0);
	TestTrue(TEXT("Edge margin"), Player->bIsInWindField);
	Player->SetActorLocation(FVector(310,310,1000));
	Step(1,0);
	TestFalse(TEXT("Leave cylinder inside same box"), Player->bIsInWindField);
	Player->SetActorLocation(FVector(0,0,710));
	Move->Velocity = FVector::ZeroVector;
	for (int Direction : {1, -1})
	{
		Step(150, 0);
		const double Top = Player->GetActorLocation().Z;
		AddInfo(FString::Printf(TEXT("Hover Z %.2f"), Top));
		TestTrue(TEXT("Hover"), Player->bIsInWindField && Move->Velocity.Z == 0 && Top >= 1620 && Top <= 1650);
		Player->Jump();
		Step(30, 0);
		TestEqual(TEXT("Hold height"), Player->GetActorLocation().Z, Top);
		TestEqual(TEXT("Hover restores speed"), Move->MaxWalkSpeed, Player->LYMaxWalkSpeed);
		for (int i = 0; i < 300 && !Move->IsMovingOnGround(); ++i) Step(1, Direction);
		AddInfo(Player->GetActorLocation().ToString());
		TestFalse(TEXT("Exit"), Player->bIsInWindField);
		TestEqual(TEXT("Gravity"), Move->GravityScale, 1.25f);
		TestEqual(TEXT("Control"), Move->AirControl, .27f);
		TestEqual(TEXT("Braking"), Move->BrakingDecelerationFalling, 77.f);
		TestTrue(TEXT("Landed on destination"), Move->IsMovingOnGround() &&
			FMath::Abs(Player->GetActorLocation().Z - (Direction > 0 ? 1300 : 700)) < 20);
		if (Direction > 0)
		{
			for (int i = 0; i < 180 && !Player->bIsInWindField; ++i) Step(1, -1);
			TestTrue(TEXT("Walk in from upper island"), Player->bIsInWindField);
		}
	}
	for (int i = 0; i < 180 && !Player->bIsInWindField; ++i) Step(1, 1);
	TestTrue(TEXT("Walk in from lower island"), Player->bIsInWindField);
	Field->Destroy();
	Step(1, 0);
	TestFalse(TEXT("Destroy releases player"), Player->bIsInWindField);
	World->EndPlay(EEndPlayReason::Quit);
	GEngine->DestroyWorldContext(World);
	World->DestroyWorld(false);
	return true;
}
#endif
