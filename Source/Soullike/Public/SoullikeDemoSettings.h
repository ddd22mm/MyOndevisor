#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "SoullikeDemoSettings.generated.h"

class USoullikeCharacterPresentation;
class USoullikeTreeCatalog;

/** Project Settings > Game > Chapter One Demo. All values remain provisional. */
UCLASS(Config=Game, DefaultConfig, meta=(DisplayName="Chapter One Demo"))
class SOULLIKE_API USoullikeDemoSettings : public UDeveloperSettings
{
    GENERATED_BODY()
public:
    virtual FName GetCategoryName() const override { return TEXT("Game"); }

    UPROPERTY(Config, EditAnywhere, Category="Vegetation")
    TSoftObjectPtr<USoullikeTreeCatalog> TreeCatalog = TSoftObjectPtr<USoullikeTreeCatalog>(FSoftObjectPath(TEXT("/Game/Vegetation/TreeGen/DA_TreeGenCatalog.DA_TreeGenCatalog")));

    UPROPERTY(Config, EditAnywhere, Category="Vegetation")
    FName ArenaTreeSpecies = TEXT("01_red_pine");

    UPROPERTY(Config, EditAnywhere, Category="Boss Encounter")
    bool bDogBossEncounter = true;

    UPROPERTY(Config, EditAnywhere, Category="Presentation")
    TSoftObjectPtr<USoullikeCharacterPresentation> PlayerPresentation;

    UPROPERTY(Config, EditAnywhere, Category="Presentation")
    TSoftObjectPtr<USoullikeCharacterPresentation> DogPresentation;

    UPROPERTY(Config, EditAnywhere, Category="Project")
    FString ProjectDisplayName = TEXT("미정");

    UPROPERTY(Config, EditAnywhere, Category="Project")
    FString FirstMilestone = TEXT("1장 완성: 왕릉군, 개 보스, 양 보스, 장 종료와 허브 개방");

    UPROPERTY(Config, EditAnywhere, Category="Combat", meta=(ClampMin="1"))
    float MaxHealth = 100.f;

    UPROPERTY(Config, EditAnywhere, Category="Combat", meta=(ClampMin="1"))
    float MaxStamina = 100.f;

    UPROPERTY(Config, EditAnywhere, Category="Combat", meta=(ClampMin="0"))
    float SprintSpeed = 650.f;

    UPROPERTY(Config, EditAnywhere, Category="Combat", meta=(ClampMin="0"))
    float SprintStaminaPerSecond = 12.f;

    UPROPERTY(Config, EditAnywhere, Category="Combat", meta=(ClampMin="0"))
    int32 HealCharges = 3;

    UPROPERTY(Config, EditAnywhere, Category="Combat", meta=(ClampMin="0"))
    int32 TestArrows = 12;

    UPROPERTY(Config, EditAnywhere, Category="Combat", meta=(ClampMin="0"))
    float LightDamage = 25.f;

    UPROPERTY(Config, EditAnywhere, Category="Combat", meta=(ClampMin="0"))
    float HeavyDamage = 45.f;

    UPROPERTY(Config, EditAnywhere, Category="Combat", meta=(ClampMin="0"))
    float ArrowDamage = 20.f;
};
