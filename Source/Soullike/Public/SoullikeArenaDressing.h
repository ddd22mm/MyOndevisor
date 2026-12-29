#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SoullikeArenaDressing.generated.h"

class UInstancedStaticMeshComponent;

/** Instances source-recipe TreeGen meshes; only trunk capsules block gameplay. */
UCLASS()
class SOULLIKE_API ASoullikeArenaDressing : public AActor
{
    GENERATED_BODY()
public:
    ASoullikeArenaDressing();
    virtual void BeginPlay() override;
private:
    UPROPERTY(VisibleAnywhere) TObjectPtr<UInstancedStaticMeshComponent> Trees;
};
