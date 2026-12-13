#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Bonfire.generated.h"

UCLASS()
class UEHOMEWORK1_API ABonfire : public AActor
{
    GENERATED_BODY()

public:
    ABonfire();

    static bool IsSafe(const AActor* Actor);

private:
    static constexpr float SafeRadius = 420.0f;
};
