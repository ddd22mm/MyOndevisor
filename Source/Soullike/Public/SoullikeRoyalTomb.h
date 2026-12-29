#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SoullikeRoyalTomb.generated.h"

class UProceduralMeshComponent;
class UInstancedStaticMeshComponent;
class UStaticMeshComponent;
class ASoullikeDemoCharacter;
class ASoullikeDogBoss;

/** Authored, deterministic first-chapter environment. Gameplay remains native. */
UCLASS()
class SOULLIKE_API ASoullikeRoyalTomb : public AActor
{
    GENERATED_BODY()
public:
    ASoullikeRoyalTomb();
    virtual void OnConstruction(const FTransform& Transform) override;
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaTime) override;
    UFUNCTION() void RebuildEnvironment();
    UFUNCTION() bool UseCheckpoint(ASoullikeDemoCharacter* Player);
    UFUNCTION() bool UseShortcut(ASoullikeDemoCharacter* Player);
    UFUNCTION() static float GroundHeight(float X, float Y);
    UFUNCTION() FVector CheckpointLocation(int32 Index) const;
    UFUNCTION() FString GetAreaLabel() const;
    UFUNCTION() FString GetObjective() const;
    static bool IsRoyalTomb(const UWorld* World);
    static ASoullikeRoyalTomb* Find(const UWorld* World);
    UPROPERTY(VisibleAnywhere, Category="Map") int32 TreeCount = 0;
    UPROPERTY(VisibleAnywhere, Category="Map") int32 StoneInstanceCount = 0;
    UPROPERTY(VisibleAnywhere, Category="Map") bool bDogGateOpen = false;
    UPROPERTY(VisibleAnywhere, Category="Map") bool bShortcutOpen = false;
    UPROPERTY(VisibleAnywhere, Category="Map") bool bUpperCourtReached = false;
    UPROPERTY(VisibleAnywhere, Category="Map") int32 ActiveCheckpoint = 0;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UProceduralMeshComponent> Terrain;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UProceduralMeshComponent> Roofs;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UProceduralMeshComponent> Understory;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> DogGate;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> ShortcutGate;
private:
    UInstancedStaticMeshComponent* MakeInstances(const TCHAR* Name, const TCHAR* Shape, bool bCollision = true);
    void Box(const TCHAR* Group, FVector Center, FVector Size, float Yaw = 0.f);
    void Ellipsoid(const TCHAR* Group, FVector Center, FVector Size, FRotator Rotation = FRotator::ZeroRotator);
    void Beam(const TCHAR* Group, FVector Start, FVector End, float Radius);
    void BuildGround();
    void BuildUnderstory();
    void BuildRoof(FVector Base, float HalfLength, float HalfWidth, float Rise, bool bAlongY);
    void BuildHall(FVector Base, bool bMainHall);
    void BuildGate(float X, float Y, float Width);
    void BuildLantern(float X, float Y);
    void BuildAltar(int32 Index);
    void BuildStoneGuard(float X, float Y, float Yaw, bool bSheep);
    void BuildTrees();
    UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> InstanceGroups;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Pines;
    UPROPERTY(Transient) TObjectPtr<ASoullikeDogBoss> Dog;
    TMap<FName,UInstancedStaticMeshComponent*> Groups;
    TArray<FVector> RoofVertices;
    TArray<int32> RoofTriangles;
    TArray<FVector2D> RoofUVs;
    TArray<FVector> RoofNormals;
    float GateLift = 0.f;
    float ShortcutLift = 0.f;
};
