#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "HomeworkCharacter.generated.h"

class UInputAction;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class UStaticMeshComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FInteractionTriggered);

UCLASS()
class UEHOMEWORK1_API AHomeworkCharacter : public ACharacter
{
    GENERATED_BODY()

public:
    AHomeworkCharacter();

    virtual void Tick(float DeltaTime) override;
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
    bool LightsUp(const AActor* Target) const;
    static constexpr float MaxFuel = 60.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
    UInputAction* SprintAction = nullptr;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
    UInputAction* InteractAction = nullptr;

    UPROPERTY(VisibleDefaultsOnly, Category = "Input")
    UInputAction* TorchAction;

    UPROPERTY(BlueprintAssignable, Category = "Interaction")
    FInteractionTriggered OnInteraction;

    UPROPERTY(VisibleAnywhere, Category = "Torch")
    UPointLightComponent* TorchLight;

    UPROPERTY(VisibleAnywhere, Category = "Torch")
    UStaticMeshComponent* Flame;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Torch")
    float Fuel = MaxFuel;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Torch")
    bool bTorchOn = false;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Torch")
    bool bInSafeZone = false;

    UPROPERTY(BlueprintReadOnly, Category = "Sprint")
    bool bIsSprinting = false;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Sprint", meta = (ClampMin = "0.0"))
    float SprintSpeed = 900.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Stamina", meta = (ClampMin = "1.0"))
    float MaxStamina = 100.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Stamina")
    float Stamina = 100.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Stamina", meta = (ClampMin = "0.0"))
    float StaminaDrainRate = 20.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Stamina", meta = (ClampMin = "0.0"))
    float StaminaRecoveryRate = 15.0f;

protected:
    virtual void BeginPlay() override;

private:
    UPROPERTY()
    UMaterialInstanceDynamic* FireMaterial;

    float WalkSpeed = 600.0f;
    float NextNoiseTime = 0.0f;

    void StartSprint();
    void StopSprint();
    void Interact();
    void ToggleTorch();
    void UpdateTorch();

    UFUNCTION()
    void RefillTorch();
};
