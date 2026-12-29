#include "SoullikeArrow.h"
#include "SoullikeDemoSettings.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

ASoullikeArrow::ASoullikeArrow()
{
    PrimaryActorTick.bCanEverTick = true;
    InitialLifeSpan = .8f;
    Shaft = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ArrowShaft"));
    SetRootComponent(Shaft);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Mesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
    Shaft->SetStaticMesh(Mesh.Object);
    Shaft->SetWorldScale3D(FVector(.7f,.018f,.018f));
    Shaft->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ASoullikeArrow::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    const FVector Start = GetActorLocation();
    const FVector End = Start + Velocity * DeltaTime;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(SoullikeArrow), false, GetOwner());
    Query.AddIgnoredActor(this);
    FHitResult Hit;
    if (GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Query))
    {
        UGameplayStatics::ApplyDamage(Hit.GetActor(), GetDefault<USoullikeDemoSettings>()->ArrowDamage,
            GetInstigatorController(), this, nullptr);
        Destroy();
        return;
    }
    SetActorLocation(End);
}
