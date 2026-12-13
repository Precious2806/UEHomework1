#include "HomeworkCharacter.h"

#include "Bonfire.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputAction.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Perception/AISense_Hearing.h"
#include "UObject/ConstructorHelpers.h"

AHomeworkCharacter::AHomeworkCharacter()
{
    PrimaryActorTick.bCanEverTick = true;

    static ConstructorHelpers::FObjectFinder<UInputAction> Toggle(TEXT("/Game/Input/Actions/IA_Torch"));
    TorchAction = Toggle.Object;

    USceneComponent* Grip = CreateDefaultSubobject<USceneComponent>(TEXT("TorchGrip"));
    Grip->SetupAttachment(GetMesh(), TEXT("hand_r"));
    Grip->SetUsingAbsoluteRotation(true);

    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder"));
    UStaticMeshComponent* Handle = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TorchHandle"));
    Handle->SetupAttachment(Grip);
    Handle->SetStaticMesh(Cylinder.Object);
    Handle->SetRelativeScale3D(FVector(0.055, 0.055, 0.62));
    Handle->SetRelativeLocation(FVector(0, 0, 16));
    Handle->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    static ConstructorHelpers::FObjectFinder<UStaticMesh> Fire(TEXT("/Game/Props/SM_Flame"));
    Flame = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TorchFlame"));
    Flame->SetupAttachment(Grip);
    Flame->SetStaticMesh(Fire.Object);
    Flame->SetRelativeScale3D(FVector(0.14, 0.14, 0.3));
    Flame->SetRelativeLocation(FVector(0, 0, 61));
    Flame->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Flame->SetCastShadow(false);
    Flame->SetVisibility(false);

    TorchLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("TorchLight"));
    TorchLight->SetupAttachment(Grip);
    TorchLight->SetRelativeLocation(FVector(0, 0, 65));
    TorchLight->SetIntensityUnits(ELightUnits::Candelas);
    TorchLight->SetLightColor(FLinearColor(1.0f, 0.45f, 0.13f));
    TorchLight->SetVisibility(false);
}

void AHomeworkCharacter::BeginPlay()
{
    Super::BeginPlay();

    WalkSpeed = GetCharacterMovement()->MaxWalkSpeed;
    Stamina = MaxStamina;
    FireMaterial = Flame->CreateDynamicMaterialInstance(0);
    OnInteraction.AddDynamic(this, &AHomeworkCharacter::RefillTorch);
    UpdateTorch();
}

void AHomeworkCharacter::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    bInSafeZone = ABonfire::IsSafe(this);
    if (bTorchOn)
    {
        Fuel = FMath::Max(0.0f, Fuel - DeltaTime);
        if (Fuel <= 0.0f)
        {
            bTorchOn = false;
        }
        UpdateTorch();
    }

    if (bIsSprinting)
    {
        if (GetVelocity().SizeSquared2D() > 100.0f && GetWorld()->GetTimeSeconds() >= NextNoiseTime)
        {
            UAISense_Hearing::ReportNoiseEvent(this, GetActorLocation(), 1.0f, this, 2200.0f, TEXT("Sprint"));
            NextNoiseTime = GetWorld()->GetTimeSeconds() + 0.6f;
        }
        Stamina = FMath::Max(0.0f, Stamina - StaminaDrainRate * DeltaTime);

        if (Stamina <= 0.0f)
        {
            StopSprint();
        }
    }
    else
    {
        Stamina = FMath::Min(MaxStamina, Stamina + StaminaRecoveryRate * DeltaTime);
    }

    if (GEngine && IsLocallyControlled())
    {
        GEngine->AddOnScreenDebugMessage(
            static_cast<uint64>(GetUniqueID()),
            1.0f,
            FColor::Green,
            FString::Printf(TEXT("Stamina: %.0f / %.0f    [F] Torch: %s  %d s    %s"),
                Stamina, MaxStamina, bTorchOn ? TEXT("ON") : TEXT("OFF"), FMath::CeilToInt(Fuel),
                bInSafeZone ? TEXT("SAFE   [E] Refill") : TEXT(""))
        );
    }
}

void AHomeworkCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);

    UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(PlayerInputComponent);

    if (!Input)
    {
        return;
    }

    if (SprintAction)
    {
        Input->BindAction(SprintAction, ETriggerEvent::Started, this, &AHomeworkCharacter::StartSprint);
        Input->BindAction(SprintAction, ETriggerEvent::Completed, this, &AHomeworkCharacter::StopSprint);
        Input->BindAction(SprintAction, ETriggerEvent::Canceled, this, &AHomeworkCharacter::StopSprint);
    }

    if (InteractAction)
    {
        Input->BindAction(InteractAction, ETriggerEvent::Started, this, &AHomeworkCharacter::Interact);
    }

    if (TorchAction)
    {
        Input->BindAction(TorchAction, ETriggerEvent::Started, this, &AHomeworkCharacter::ToggleTorch);
    }
}

void AHomeworkCharacter::StartSprint()
{
    if (Stamina <= 0.0f)
    {
        return;
    }

    bIsSprinting = true;
    GetCharacterMovement()->MaxWalkSpeed = SprintSpeed;
}

void AHomeworkCharacter::StopSprint()
{
    bIsSprinting = false;
    GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
}

void AHomeworkCharacter::Interact()
{
    OnInteraction.Broadcast();
}

void AHomeworkCharacter::ToggleTorch()
{
    bTorchOn = !bTorchOn && Fuel > 0.0f;
    UpdateTorch();
}

void AHomeworkCharacter::RefillTorch()
{
    if (ABonfire::IsSafe(this))
    {
        Fuel = MaxFuel;
        UpdateTorch();
    }
}

void AHomeworkCharacter::UpdateTorch()
{
    const float Power = Fuel / MaxFuel;
    TorchLight->SetVisibility(bTorchOn);
    Flame->SetVisibility(bTorchOn);
    TorchLight->SetAttenuationRadius(320.0f + 330.0f * Power);
    TorchLight->SetIntensity(bTorchOn ? 6.0f + 30.0f * Power : 0.0f);
    if (FireMaterial)
    {
        FireMaterial->SetScalarParameterValue(TEXT("Glow"), bTorchOn ? 2.0f + 5.0f * Power : 0.0f);
    }
}

bool AHomeworkCharacter::LightsUp(const AActor* Target) const
{
    const FVector Light = TorchLight->GetComponentLocation();
    const FVector End = Target->GetActorLocation();
    if (!bTorchOn || FVector::Dist(Light, End) > TorchLight->AttenuationRadius)
    {
        return false;
    }

    FCollisionQueryParams Params;
    Params.AddIgnoredActor(this);
    Params.AddIgnoredActor(Target);
    return !GetWorld()->LineTraceTestByChannel(Light, End, ECC_Visibility, Params);
}
