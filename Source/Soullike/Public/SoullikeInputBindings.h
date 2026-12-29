#pragma once
#include "CoreMinimal.h"
#include "InputCoreTypes.h"

// Fixed to Elden Ring's default PC keyboard/mouse layout by explicit user request.
// Runtime bindings and HUD share this contract. Do not change it for a prototype shortcut.
struct FSoullikeInputBindings
{
    static const FKey& Attack() { return EKeys::LeftMouseButton; }
    static const FKey& Guard() { return EKeys::RightMouseButton; }
    static const FKey& Jump() { return EKeys::F; }
    static const FKey& DodgeSprint() { return EKeys::SpaceBar; }
    static const FKey& LockOn() { return EKeys::Q; }
    static const FKey& LockOnMouse() { return EKeys::MiddleMouseButton; }
    static const FKey& Item() { return EKeys::R; }
    static const FKey& Interact() { return EKeys::E; }
    static const FKey& PrimaryWeapon() { return EKeys::Right; }
    static const FKey& SecondaryWeapon() { return EKeys::Left; }
    static constexpr float SprintHoldSeconds = .25f;
    static const TCHAR* MovementHelp() { return TEXT("WASD Move | F Jump | Space Roll/Backstep (hold: Sprint) | Alt Walk"); }
    static const TCHAR* CombatHelp() { return TEXT("LMB Attack | Shift+LMB Heavy | RMB Guard | R Heal | E Interact/Retry"); }
    static const TCHAR* WeaponHelp() { return TEXT("Q / MMB Lock-on | Right: Sword / Left: Bow | Shift+Wheel: Weapon"); }
};
