// Copyright Punch A Bunch.
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Core/PABTypes.h"
#include "PABGadgets.generated.h"

class APABRider;

/**
 * Base for the per-round weapon. All gameplay runs on the server; cosmetics are played on all
 * machines through APABRider::MulticastGadgetFX -> PlayFX.
 *
 * To add a weapon: add an EPABGadget value, subclass this, create the component in APABRider and return it
 * from APABRider::GetGadget, and give it a name/hint in PABTypes.cpp.
 */
UCLASS(Abstract)
class PUNCHABUNCH_API UPABGadgetComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPABGadgetComponent();

	virtual EPABGadget GetGadgetType() const { return EPABGadget::MAX; }
	/** True if this button acts as the predicted movement modifier while held. */
	virtual bool IsModifierInput(bool bPrimary) const { return false; }
	/**
	 * How holding the modifier input (aiming) changes the broom: max-speed and turn-rate multipliers, and whether
	 * it grants the boost. Read by the predicted movement on the owning client and the server.
	 */
	virtual void GetModifierEffect(float& OutSpeedMul, float& OutTurnMul, bool& bOutBoost) const {}
	/** FInterpTo speed at which that effect (and the matching visual, e.g. lowering the lance) blends in and out. */
	virtual float GetModifierBlendSpeed() const { return 1000.f; }
	virtual void ServerHandleInput(bool bPrimary, bool bPressed) {}
	virtual void ServerTickGadget(float DeltaTime) {}
	virtual void VisualTick(float DeltaTime) {}
	virtual void PlayFX(uint8 Code, float Value) {}
	virtual void ResetGadget() { Meter = 1.f; bActiveState = false; }

	/** 0..1 for the HUD (mana, charge or cooldown). */
	UPROPERTY(Replicated) float Meter = 1.f;
	/** Pulling / charging, for visuals on all machines. */
	UPROPERTY(Replicated) bool bActiveState = false;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	APABRider* GetRider() const;
	float Now() const;
	void GatherTargetsInCone(float Range, float HalfAngleDeg, TArray<APABRider*>& OutTargets) const;
	/** Shoves every barrel inside the cone (Speed > 0 away from us, < 0 toward us) and optionally lights it. */
	void HitBarrelsInCone(float Range, float HalfAngleDeg, float Speed, bool bIgnite) const;
	void BroadcastFX(uint8 Code, float Value = 0.f);
};

/**
 * Unicorn Lance: carried upright (harmless). RMB hold lowers it: the tip becomes lethal, the broom boosts and
 * steers slower, all blending in as the lance drops. LMB thrusts forward, only while lowered.
 */
UCLASS()
class PUNCHABUNCH_API UPABGadget_Lance : public UPABGadgetComponent
{
	GENERATED_BODY()
public:
	virtual EPABGadget GetGadgetType() const override { return EPABGadget::Lance; }
	virtual bool IsModifierInput(bool bPrimary) const override { return !bPrimary; }
	virtual void GetModifierEffect(float& OutSpeedMul, float& OutTurnMul, bool& bOutBoost) const override;
	virtual float GetModifierBlendSpeed() const override;
	virtual void ServerHandleInput(bool bPrimary, bool bPressed) override;
	virtual void ServerTickGadget(float DeltaTime) override;
	virtual void VisualTick(float DeltaTime) override;
	virtual void PlayFX(uint8 Code, float Value) override;
	virtual void ResetGadget() override;

	/** Only a lowered lance can kill or clash. */
	bool IsLowered() const;
	FVector GetTipLocation() const;
private:
	float CooldownUntil = 0.f;
	float LowerAlpha = 0.f;
	float ClashCooldownUntil = 0.f;
};
