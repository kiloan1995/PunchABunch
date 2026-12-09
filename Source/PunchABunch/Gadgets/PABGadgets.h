// Copyright Punch A Bunch.
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Core/PABTypes.h"
#include "PABGadgets.generated.h"

class APABRider;

/**
 * Base for the per-round gadget. All gameplay runs on the server; cosmetics are played on all
 * machines through APABRider::MulticastGadgetFX -> PlayFX.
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

/** Lodestone Charm: LMB hold pulls enemies in a cone, RMB fires a push wave. Shares a mana pool. */
UCLASS()
class PUNCHABUNCH_API UPABGadget_Magnet : public UPABGadgetComponent
{
	GENERATED_BODY()
public:
	virtual EPABGadget GetGadgetType() const override { return EPABGadget::Magnet; }
	virtual bool IsModifierInput(bool bPrimary) const override { return bPrimary; }
	virtual void ServerHandleInput(bool bPrimary, bool bPressed) override;
	virtual void ServerTickGadget(float DeltaTime) override;
	virtual void VisualTick(float DeltaTime) override;
	virtual void PlayFX(uint8 Code, float Value) override;
	virtual void ResetGadget() override;
private:
	float Mana = 100.f;
	float PulseTimer = 0.f;
	float OrbPulse = 0.f;
};

/** Bonk Glove: LMB quick jab, RMB hold to charge a long-reaching haymaker. */
UCLASS()
class PUNCHABUNCH_API UPABGadget_Glove : public UPABGadgetComponent
{
	GENERATED_BODY()
public:
	virtual EPABGadget GetGadgetType() const override { return EPABGadget::Glove; }
	virtual bool IsModifierInput(bool bPrimary) const override { return !bPrimary; }
	virtual void ServerHandleInput(bool bPrimary, bool bPressed) override;
	virtual void ServerTickGadget(float DeltaTime) override;
	virtual void VisualTick(float DeltaTime) override;
	virtual void PlayFX(uint8 Code, float Value) override;
	virtual void ResetGadget() override;
private:
	void Punch(float Range, float Impulse, float Charge);
	float CooldownUntil = 0.f;
	float CooldownLength = 1.f;
	float ChargeStart = -1.f;
	// visuals
	float PunchAnimTime = 10.f;
	float PunchReach = 0.f;
};

/** Unicorn Lance: the tip is lethal. RMB hold lowers it (faster, stiffer steering), LMB thrusts forward. */
UCLASS()
class PUNCHABUNCH_API UPABGadget_Lance : public UPABGadgetComponent
{
	GENERATED_BODY()
public:
	virtual EPABGadget GetGadgetType() const override { return EPABGadget::Lance; }
	virtual bool IsModifierInput(bool bPrimary) const override { return !bPrimary; }
	virtual void ServerHandleInput(bool bPrimary, bool bPressed) override;
	virtual void ServerTickGadget(float DeltaTime) override;
	virtual void VisualTick(float DeltaTime) override;
	virtual void PlayFX(uint8 Code, float Value) override;
	virtual void ResetGadget() override;

	FVector GetTipLocation() const;
private:
	float CooldownUntil = 0.f;
	float LowerAlpha = 0.f;
	float ClashCooldownUntil = 0.f;
};
