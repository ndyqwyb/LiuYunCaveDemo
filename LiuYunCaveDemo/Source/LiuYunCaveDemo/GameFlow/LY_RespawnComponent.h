#pragma once
#include "CoreMinimal.h"
#include "GameFlow/LY_GameFlowComponent.h"
#include "LY_RespawnComponent.generated.h"

class ALY_PlayerCharacter;
class ULY_ObjectiveComponent;

DECLARE_MULTICAST_DELEGATE(FLY_RespawnStarted);

UCLASS(BlueprintType)
class LIUYUNCAVEDEMO_API ULY_RespawnComponent : public ULY_GameFlowComponent
{
	GENERATED_BODY()
public:
	ULY_RespawnComponent();
	static ULY_RespawnComponent* Find(const UObject* Context);
	FLY_RespawnStarted OnRespawnStarted;
	FSimpleMulticastDelegate OnRespawnFinished;

	UPROPERTY(EditAnywhere, Category="LY|Respawn", meta=(ClampMin="0", Units="s"))
	float FadeOutTime = .35f;

	UPROPERTY(EditAnywhere, Category="LY|Respawn", meta=(ClampMin="0", Units="s"))
	float BlackTime = .3f;

	UPROPERTY(EditAnywhere, Category="LY|Respawn", meta=(ClampMin="0", Units="s"))
	float FadeInTime = .5f;

	UPROPERTY(VisibleInstanceOnly, Transient, BlueprintReadOnly, Category="LY|Respawn")
	TObjectPtr<AActor> CurrentPoint;

	UPROPERTY(VisibleInstanceOnly, Transient, BlueprintReadOnly, Category="LY|Respawn")
	bool bRespawning = false;

	bool RequestRespawn(ALY_PlayerCharacter* Player);

protected:
	virtual void SyncInitialState() override;
	virtual void StartFlow() override;
	virtual void ShutdownFlow() override;
	virtual FString GetDebugSummary() const override;

private:
	UFUNCTION()
	void UpdatePoint(FName ID);
	UFUNCTION()
	void UseFinalPoint();
	void MovePlayer();
	void FadeIn();
	void Finish();
	void Schedule(float Delay, void (ULY_RespawnComponent::*Callback)());
	bool Place(ALY_PlayerCharacter* Player, AActor* Point);

	TWeakObjectPtr<ULY_ObjectiveComponent> Objectives;
	TWeakObjectPtr<ALY_PlayerCharacter> Character;
	TWeakObjectPtr<APlayerController> Controller;
	TWeakObjectPtr<AActor> Destination;
	FTransform InitialSpawn;
	bool bHasSpawn = false;
	FTimerHandle Timer;
};
