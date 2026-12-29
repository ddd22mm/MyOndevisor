#include "SoullikeArenaDressing.h"
#include "SoullikeDemoSettings.h"
#include "SoullikeTreeCatalog.h"
#include "Components/SceneComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"

ASoullikeArenaDressing::ASoullikeArenaDressing()
{
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
    Trees = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("TreeGenTrees"));
    Trees->SetupAttachment(RootComponent);
    Trees->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    Trees->SetCollisionResponseToAllChannels(ECR_Block);
}

void ASoullikeArenaDressing::BeginPlay()
{
    Super::BeginPlay();
    const auto* Settings = GetDefault<USoullikeDemoSettings>();
    const auto* Catalog = Settings->TreeCatalog.LoadSynchronous();
    const auto* MeshRef = Catalog ? Catalog->Meshes.Find(Settings->ArenaTreeSpecies) : nullptr;
    UStaticMesh* Mesh = MeshRef ? MeshRef->LoadSynchronous() : nullptr;
    const float* NativeHeight = Catalog ? Catalog->NativeHeightsCm.Find(Settings->ArenaTreeSpecies) : nullptr;
    if (!Mesh || !NativeHeight || !FMath::IsFinite(*NativeHeight) || *NativeHeight <= 0.f)
    {
        UE_LOG(LogTemp,Error,TEXT("Soullike: TreeGen species %s is not imported. Run Tools/Herdr.ps1 -Task Trees."),*Settings->ArenaTreeSpecies.ToString());
        return;
    }
    Trees->SetStaticMesh(Mesh);
    // Keep the central duel and the west checkpoint approach open.
    const FVector Positions[] = {
        {-1250,-940,0},{-280,-990,0},{650,-960,0},{1320,-890,0},
        {-1220,940,0},{-200,1000,0},{720,970,0},{1320,850,0}
    };
    FRandomStream Random(116748);
    for (const FVector& Position : Positions)
    {
        const float Scale = Random.FRandRange(420.f,610.f) / *NativeHeight;
        Trees->AddInstance(FTransform(FRotator(0,Random.FRandRange(0.f,360.f),0),Position,FVector(Scale)));
    }
    UE_LOG(LogTemp,Display,TEXT("Soullike: TreeGen %s, %d instances, source %s"),*Settings->ArenaTreeSpecies.ToString(),Trees->GetInstanceCount(),*Catalog->SourceCommit);
}
