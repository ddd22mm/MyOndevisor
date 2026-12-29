#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "SoullikeDemoGameMode.generated.h"

class UTexture2D;
UCLASS()
class SOULLIKE_API ASoullikeDemoGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ASoullikeDemoGameMode();
    virtual void BeginPlay() override;
};

UCLASS()
class SOULLIKE_API ASoullikeDemoHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
    virtual void DrawHUD() override;
private:
    void DrawMeter(UTexture2D* Frame, float X, float Y, float Width, const FVector4& Track, float Value, const FLinearColor& Color);
    UPROPERTY(Transient) TObjectPtr<UTexture2D> PlayerFrame;
    UPROPERTY(Transient) TObjectPtr<UTexture2D> BossFrame;
    UPROPERTY(Transient) TObjectPtr<UTexture2D> EnemyFrame;
};
