#include "LevelExit.h"
#include "Kismet/GameplayStatics.h"
#include "Components/SceneComponent.h"
#include "Components/BoxComponent.h"
#include "Components/ArrowComponent.h"
#include "Components/StaticMeshComponent.h"
#include "NiagaraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "TimerManager.h"
#include "SoulGameInstance.h"
#include "GameFramework/PlayerController.h"
#include "Misc/PackageName.h"
#include "Engine/World.h"

ALevelExit::ALevelExit()
{
	// The exit is purely event-driven, so it never needs to tick
	PrimaryActorTick.bCanEverTick = false;

	// Plain scene root so the trigger, mesh and effect can be positioned independently
	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	// Trigger volume that detects the player entering the exit
	ExitTrigger = CreateDefaultSubobject<UBoxComponent>(TEXT("ExitTrigger"));
	ExitTrigger->SetupAttachment(SceneRoot);

	// Visual portal mesh
	PortalMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PortalMesh"));
	PortalMesh->SetupAttachment(SceneRoot);

	// Portal particle effect, playing from the moment the actor spawns
	PortalEffect = CreateDefaultSubobject<UNiagaraComponent>(TEXT("PortalEffect"));
	PortalEffect->SetupAttachment(SceneRoot);
	PortalEffect->SetAutoActivate(true);

	// Arrow component that indicates where the player pawn should spawn when entering the next level
	SpawnPoint = CreateDefaultSubobject<UArrowComponent>(TEXT("SpawnPoint"));
	SpawnPoint->SetupAttachment(SceneRoot);
	SpawnPoint->SetRelativeLocation(FVector(150.f, 0.f, 0.f));
}

void ALevelExit::BeginPlay()
{
	Super::BeginPlay();

	// Warn if the portal ID is not set, which would prevent the player from arriving at this portal after a level transition
	if (PortalID.IsNone())
	{
		UE_LOG(LogTemp, Warning, TEXT("Portal %s: PortalID is not set. This portal cannot be used as an arrival point."), *GetName());
	}

	// Warn if only one of NextLevel or DestinationPortalID is set, which would prevent the transition from working correctly
	if (NextLevel.IsNull() != DestinationPortalID.IsNone())
	{
		UE_LOG(LogTemp, Warning, TEXT("Portal %s: Incomplete departure configuration. NextLevel and DestinationPortalID must both be set or both be empty."), *GetName());
	}

	if (IsValid(ExitTrigger))
	{
		// Listen for overlaps on the trigger to start the level transition
		ExitTrigger->OnComponentBeginOverlap.AddUniqueDynamic(this, &ALevelExit::OnComponentBeginOverlap);
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("Portal %s: ExitTrigger is missing."), *GetName());
	}
}

void ALevelExit::OnComponentBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	// Only the player pawn may use the exit; ignore every other actor
	if (OtherActor == nullptr || OtherActor != UGameplayStatics::GetPlayerPawn(this, 0))
	{
		return;
	}

	// Transition already in progress - don't start it again
	if (bTriggered)
	{
		return;
	}

	// Arrival-only portal (no departure configured) - valid setup, nothing to do
	if (NextLevel.IsNull() && DestinationPortalID.IsNone())
	{
		return;
	}

	// Partially configured exit or missing destination level - nothing to load
	if (!IsDestinationLevelValid() || DestinationPortalID.IsNone())
	{
		UE_LOG(LogTemp, Warning, TEXT("Portal %s: Invalid destination level or missing DestinationPortalID. Transition not started."), *GetName());
		return;
	}

	// Camera manager is needed for the fade-out
	APlayerCameraManager* CameraManager = UGameplayStatics::GetPlayerCameraManager(this, 0);

	if (CameraManager == nullptr)
	{
		UE_LOG(LogTemp, Error, TEXT("Portal %s: PlayerCameraManager not found. Transition not started."), *GetName());
		return;
	}

	USoulGameInstance* SoulGameInstance = Cast<USoulGameInstance>(UGameplayStatics::GetGameInstance(this));

	if (SoulGameInstance == nullptr)
	{
		UE_LOG(LogTemp, Error, TEXT("Portal %s: GameInstance is missing or not a USoulGameInstance. Transition not started."), *GetName());
		return;
	}

	APlayerController* PlayerController = UGameplayStatics::GetPlayerController(this, 0);

	if (PlayerController == nullptr)
	{
		UE_LOG(LogTemp, Error, TEXT("Portal %s: PlayerController not found. Transition not started."), *GetName());
		return;
	}

	// Lock the exit so repeated overlaps don't restart the transition
	bTriggered = true;

	// Block movement and look input during the transition
	PlayerController->SetIgnoreLookInput(true);
	PlayerController->SetIgnoreMoveInput(true);

	// Fade the camera to black over FadeDuration seconds, then open the next level
	CameraManager->StartCameraFade(0.f, 1.f, FadeDuration, FLinearColor::Black, false, true);

	// Set a timer to open the next level after the fade-out completes
	GetWorldTimerManager().SetTimer(FadeTimerHandle, this, &ALevelExit::OpenNextLevel, FadeDuration, false);

}

void ALevelExit::OpenNextLevel()
{
	// Safety check in case the destination was cleared after the transition started
	if (!IsDestinationLevelValid() || DestinationPortalID.IsNone())
	{
		UE_LOG(LogTemp, Warning, TEXT("Portal %s: Invalid destination level or missing DestinationPortalID. Cancelling transition."), *GetName());
		CancelTransition();
		return;
	}

	USoulGameInstance* SoulGameInstance = Cast<USoulGameInstance>(UGameplayStatics::GetGameInstance(this));

	if (SoulGameInstance == nullptr)
	{
		UE_LOG(LogTemp, Error, TEXT("Portal %s: GameInstance is missing or not a USoulGameInstance. Cancelling transition."), *GetName());
		CancelTransition();
		return;
	}

	SoulGameInstance->SetPendingPortalID(DestinationPortalID);

	// Load the target level, replacing the current one
	UGameplayStatics::OpenLevelBySoftObjectPtr(this, NextLevel);
}

void ALevelExit::CancelTransition()
{
	bTriggered = false;

	APlayerCameraManager* CameraManager = UGameplayStatics::GetPlayerCameraManager(this, 0);

	APlayerController* PlayerController = UGameplayStatics::GetPlayerController(this, 0);

	if (IsValid(PlayerController))
	{
		PlayerController->SetIgnoreLookInput(false);
		PlayerController->SetIgnoreMoveInput(false);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("Portal %s: PlayerController not found when cancelling transition."), *GetName());
	}

	if (IsValid(CameraManager))
	{
		CameraManager->StartCameraFade(1.f, 0.f, FadeDuration, FLinearColor::Black, false, false);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("Portal %s: PlayerCameraManager not found when cancelling transition."), *GetName());
	}
}

FName ALevelExit::GetPortalID() const
{
	return PortalID;
}

FTransform ALevelExit::GetSpawnTransform() const
{
	return SpawnPoint->GetComponentTransform();
}

bool ALevelExit::IsDestinationLevelValid() const
{
	if (NextLevel.IsNull())
	{
		return false;
	}

	const FString NextLevelPackageName = UWorld::RemovePIEPrefix(NextLevel.GetLongPackageName());

	return FPackageName::DoesPackageExist(NextLevelPackageName);
}