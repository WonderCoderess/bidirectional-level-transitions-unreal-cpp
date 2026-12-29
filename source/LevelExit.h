#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "UObject/SoftObjectPtr.h"

#include "LevelExit.generated.h"

class UBoxComponent;
class USceneComponent;
class UStaticMeshComponent;
class UNiagaraComponent;
class UArrowComponent;
class UWorld;

/*
 * Level exit portal. When the player pawn enters the trigger volume,
 * the camera fades to black and the configured next level is opened.
 */
UCLASS()
class ASOULINTHREE_API ALevelExit : public AActor
{
	GENERATED_BODY()

public:
	ALevelExit();

	/* Returns the unique identifier of this portal. */
	FName GetPortalID() const;

	/* Returns the world-space transform of the portal's spawn point. */
	FTransform GetSpawnTransform() const;

protected:

	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	/* Root component that the trigger, mesh and effect are attached to. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USceneComponent> SceneRoot;

	/* Trigger volume that starts the level transition when the player overlaps it. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UBoxComponent> ExitTrigger;

	/* Destination level asset. An empty reference disables the exit. */
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Level Transition")
	TSoftObjectPtr<UWorld> NextLevel;

	/* Unique identifier for this portal. */
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Level Transition")
	FName PortalID = NAME_None;

	/* Unique identifier for the destination portal. */
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Level Transition")
	FName DestinationPortalID = NAME_None;

	/* Defines the player's arrival location and rotation at this portal. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UArrowComponent> SpawnPoint;

	/* Visual mesh of the portal. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> PortalMesh;

	/* Niagara effect played on the portal; activates automatically. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UNiagaraComponent> PortalEffect;

	/* Called when something begins overlapping ExitTrigger; starts the transition for the player pawn. */
	UFUNCTION()
	void OnComponentBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	/* Opens the destination level once the camera fade has finished. */
	void OpenNextLevel();

	/* Timer that delays opening the next level until the fade-out completes. */
	FTimerHandle FadeTimerHandle;

	/* True once the transition has started; prevents triggering it more than once. */
	bool bTriggered = false;

	/* Duration in seconds of the camera fade-out before travel, and of the fade-in when a transition is cancelled. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Level Transition", meta = (ClampMin = "0.1"))
	float FadeDuration = 1.0f;

private:
	/* Restores the portal state and camera visibility if the transition fails. */
	void CancelTransition();

	/* Checks whether the configured destination level exists. */
	bool IsDestinationLevelValid() const;

};
