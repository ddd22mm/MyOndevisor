#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SoullikeArrow.generated.h"
class UStaticMeshComponent;

UCLASS()
class SOULLIKE_API ASoullikeArrow : public AActor
{
    GENERATED_BODY()
public:
    ASoullikeArrow();
    virtual void Tick(float DeltaTime) override;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Shaft;
    FVector Velocity;
};
