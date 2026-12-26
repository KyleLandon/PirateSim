#include "Sailor.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputCoreTypes.h"
#include "InputActionValue.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Net/UnrealNetwork.h"
#include "PirateGameState.h"
#include "Ship.h"

ASailor::ASailor()
{
	PrimaryActorTick.bCanEverTick = true;
	GetCapsuleComponent()->InitCapsuleSize(30.f, 88.f);

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(GetCapsuleComponent());
	Camera->SetRelativeLocation(FVector(0.f, 0.f, 68.f));
	Camera->bUsePawnControlRotation = true;
	Camera->SetFieldOfView(95.f);

	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->MaxWalkSpeed = 280.f;
	Move->MaxAcceleration = 1400.f;
	Move->BrakingDecelerationWalking = 1400.f;
	Move->SetWalkableFloorAngle(60.f); // the deck heels
}

void ASailor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ASailor, bAtHelm);
}

void ASailor::EndPlay(const EEndPlayReason::Type Reason)
{
	if (AShip* Ship = HasAuthority() ? FindShip() : nullptr)
	{
		Ship->LeaveHelm(this);
	}
	Super::EndPlay(Reason);
}

AShip* ASailor::FindShip() const
{
	const UWorld* World = GetWorld();
	const APirateGameState* State = World ? World->GetGameState<APirateGameState>() : nullptr;
	return State ? State->Ship.Get() : nullptr;
}

void ASailor::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	const APlayerController* Player = Cast<APlayerController>(GetController());
	const ULocalPlayer* Local = Player ? Player->GetLocalPlayer() : nullptr;
	if (!Input || !Local)
	{
		return;
	}

	// Built in code so the greybox needs no input assets. Move to assets when we add rebinding.
	Mapping = NewObject<UInputMappingContext>(this);
	const auto MakeAction = [this](EInputActionValueType Type)
	{
		UInputAction* Action = NewObject<UInputAction>(this);
		Action->ValueType = Type;
		return Action;
	};
	ForwardAction = MakeAction(EInputActionValueType::Axis1D);
	RightAction = MakeAction(EInputActionValueType::Axis1D);
	LookAction = MakeAction(EInputActionValueType::Axis2D);
	InteractAction = MakeAction(EInputActionValueType::Boolean);
	CrewTrimAction = MakeAction(EInputActionValueType::Boolean);
	SailsAction = MakeAction(EInputActionValueType::Boolean);

	Mapping->MapKey(ForwardAction, EKeys::W);
	Mapping->MapKey(ForwardAction, EKeys::S).Modifiers.Add(NewObject<UInputModifierNegate>(Mapping));
	Mapping->MapKey(RightAction, EKeys::D);
	Mapping->MapKey(RightAction, EKeys::A).Modifiers.Add(NewObject<UInputModifierNegate>(Mapping));
	Mapping->MapKey(LookAction, EKeys::Mouse2D);
	Mapping->MapKey(InteractAction, EKeys::E);
	Mapping->MapKey(CrewTrimAction, EKeys::T);
	Mapping->MapKey(SailsAction, EKeys::F);

	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = Local->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
	{
		Subsystem->AddMappingContext(Mapping, 0);
	}
	Input->BindActionValue(ForwardAction);
	Input->BindActionValue(RightAction);
	Input->BindActionValue(LookAction);
	Input->BindAction(InteractAction, ETriggerEvent::Started, this, &ASailor::OnInteract);
	Input->BindAction(CrewTrimAction, ETriggerEvent::Started, this, &ASailor::OnCrewTrim);
	Input->BindAction(SailsAction, ETriggerEvent::Started, this, &ASailor::OnSails);
}

float ASailor::Read(const UInputAction* Action) const
{
	const UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(InputComponent);
	return Input && Action ? Input->GetBoundActionValue(Action).Get<float>() : 0.f;
}

void ASailor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (HasAuthority())
	{
		RecoverIfOverboard();
	}
	if (!IsLocallyControlled() || !Controller)
	{
		return;
	}

	if (const UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(InputComponent); Input && LookAction)
	{
		const FVector2D Look = Input->GetBoundActionValue(LookAction).Get<FVector2D>();
		AddControllerYawInput(Look.X);
		AddControllerPitchInput(-Look.Y);
	}

	const float Forward = Read(ForwardAction);
	const float Right = Read(RightAction);
	const AShip* Ship = FindShip();
	if (bAtHelm && Ship)
	{
		// Turn the view with the ship. Walking gets this from the movement component.
		const float ShipYaw = Ship->GetActorRotation().Yaw;
		FRotator View = Controller->GetControlRotation();
		View.Yaw += FMath::FindDeltaAngleDegrees(LastShipYaw, ShipYaw);
		Controller->SetControlRotation(View);
		LastShipYaw = ShipYaw;
		// W hauls the sheet in, S lets it out.
		ServerSteer(Right, -Forward, DeltaSeconds);
	}
	else
	{
		const FRotationMatrix Facing(FRotator(0.0, Controller->GetControlRotation().Yaw, 0.0));
		AddMovementInput(Facing.GetUnitAxis(EAxis::X), Forward);
		AddMovementInput(Facing.GetUnitAxis(EAxis::Y), Right);
	}
}

bool ASailor::CanTakeHelm() const
{
	const AShip* Ship = FindShip();
	return Ship && !Ship->Helmsman && FVector::Dist(GetActorLocation(), Ship->HelmPoint->GetComponentLocation()) < 200.0;
}

void ASailor::OnInteract() { ServerInteract(); }
void ASailor::OnCrewTrim() { ServerCrewTrim(); }
void ASailor::OnSails() { ServerSails(); }

void ASailor::ServerInteract_Implementation()
{
	AShip* Ship = FindShip();
	if (!Ship)
	{
		return;
	}
	if (bAtHelm)
	{
		Ship->LeaveHelm(this);
		bAtHelm = false;
	}
	else if (CanTakeHelm() && Ship->TakeHelm(this))
	{
		bAtHelm = true;
	}
	else
	{
		return;
	}
	ApplyHelm();
}

void ASailor::ServerCrewTrim_Implementation()
{
	if (AShip* Ship = FindShip())
	{
		Ship->ToggleCrewTrim();
	}
}

void ASailor::ServerSails_Implementation()
{
	if (AShip* Ship = FindShip())
	{
		Ship->CycleSails();
	}
}

void ASailor::ServerSteer_Implementation(float Helm, float SheetChange, float DeltaSeconds)
{
	AShip* Ship = FindShip();
	if (Ship && Ship->Helmsman == this)
	{
		Ship->Steer(Helm, SheetChange, DeltaSeconds);
	}
}

void ASailor::OnRep_AtHelm() { ApplyHelm(); }

void ASailor::ApplyHelm()
{
	AShip* Ship = FindShip();
	if (bAtHelm && Ship)
	{
		GetCharacterMovement()->StopMovementImmediately();
		GetCharacterMovement()->SetMovementMode(MOVE_None);
		AttachToComponent(Ship->HelmPoint, FAttachmentTransformRules(EAttachmentRule::SnapToTarget, EAttachmentRule::KeepWorld, EAttachmentRule::KeepWorld, false));
		LastShipYaw = Ship->GetActorRotation().Yaw;
	}
	else
	{
		DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
		SetActorRotation(FRotator(0.0, GetActorRotation().Yaw, 0.0));
		GetCharacterMovement()->SetMovementMode(MOVE_Falling);
	}
}

void ASailor::RecoverIfOverboard()
{
	APirateGameState* State = GetWorld()->GetGameState<APirateGameState>();
	if (!State || !State->Ship || bAtHelm)
	{
		return;
	}
	// Swimming comes later. For now the crew hauls you back aboard.
	if (GetActorLocation().Z < State->WaterHeightCm(GetActorLocation()) - 60.0)
	{
		const FTransform Deck = State->Ship->DeckSpawn(0);
		GetCharacterMovement()->StopMovementImmediately();
		TeleportTo(Deck.GetLocation(), Deck.Rotator(), false, true);
		GetCharacterMovement()->SetMovementMode(MOVE_Falling);
	}
}
