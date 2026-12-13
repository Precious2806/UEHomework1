#include "Bonfire.h"

#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "NavAreas/NavArea_Null.h"
#include "NavModifierComponent.h"
#include "UObject/ConstructorHelpers.h"

ABonfire::ABonfire()
{
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
    UNavModifierComponent* Zone = CreateDefaultSubobject<UNavModifierComponent>(TEXT("FireNavigation"));
    Zone->SetAreaClass(UNavArea_Null::StaticClass());
    Zone->FailsafeExtent = FVector(SafeRadius + 50, SafeRadius + 50, 250);

    static ConstructorHelpers::FObjectFinder<UStaticMesh> Pit(TEXT("/Game/Props/SM_FirePit"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Fire(TEXT("/Game/Props/SM_Flame"));

    UStaticMeshComponent* Base = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Base"));
    Base->SetupAttachment(GetRootComponent());
    Base->SetStaticMesh(Pit.Object);
    Base->SetCanEverAffectNavigation(false);
    Base->SetRelativeLocation(FVector(0, 0, 20));

    UStaticMeshComponent* Flame = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Flame"));
    Flame->SetupAttachment(GetRootComponent());
    Flame->SetStaticMesh(Fire.Object);
    Flame->SetRelativeScale3D(FVector(1, 1, 1.32));
    Flame->SetRelativeLocation(FVector(0, 0, 83));
    Flame->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Flame->SetCanEverAffectNavigation(false);
    Flame->SetCastShadow(false);

    UPointLightComponent* Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("FireLight"));
    Light->SetupAttachment(GetRootComponent());
    Light->SetRelativeLocation(FVector(0, 0, 122));
    Light->SetLightColor(FLinearColor(1.0f, 0.32f, 0.075f));
    Light->SetIntensityUnits(ELightUnits::Candelas);
    Light->SetIntensity(32.0f);
    Light->SetAttenuationRadius(730.0f);
}

bool ABonfire::IsSafe(const AActor* Actor)
{
    for (TActorIterator<ABonfire> Fire(Actor->GetWorld()); Fire; ++Fire)
    {
        if (Fire->GetHorizontalDistanceTo(Actor) <= SafeRadius)
        {
            return true;
        }
    }
    return false;
}
