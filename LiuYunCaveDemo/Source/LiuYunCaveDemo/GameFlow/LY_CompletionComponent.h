#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GameFlow/LY_GameFlowComponent.h"
#include "LY_CompletionComponent.generated.h"

class ALY_PlayerCharacter;
class UTextBlock;

UCLASS(Abstract, Blueprintable)
class LIUYUNCAVEDEMO_API ULY_CompletionWidget : public UUserWidget
{
	GENERATED_BODY()
public:
	void Present(const FText& Message);

protected:
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UTextBlock> Text_Congratulations;

	UPROPERTY(Transient, meta=(BindWidgetAnim))
	TObjectPtr<UWidgetAnimation> Anim_Completion;
};

UCLASS(BlueprintType)
class LIUYUNCAVEDEMO_API ULY_CompletionComponent : public ULY_GameFlowComponent
{
	GENERATED_BODY()
public:
	ULY_CompletionComponent();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="LY|Completion")
	TSubclassOf<ULY_CompletionWidget> CompletionWidgetClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="LY|Completion")
	FText CompletionMessage;

protected:
	virtual FString ValidateConfiguration() const override;
	virtual void StartFlow() override;
	virtual void ShutdownFlow() override;
	virtual FString GetDebugSummary() const override { return TEXT("Waiting for objectives"); }

private:
	friend class ALY_GameFlowManager;
	UFUNCTION()
	void CheckCompletion();
	void Present();

	UPROPERTY(Transient)
	TObjectPtr<ULY_CompletionWidget> Screen;

	TWeakObjectPtr<APlayerController> Controller;
	TWeakObjectPtr<ALY_PlayerCharacter> Character;
};
