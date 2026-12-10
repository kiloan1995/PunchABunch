// Copyright Punch A Bunch.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "PABBroomMovementComponent.generated.h"

/**
 * Hover-broom movement: hold W to accelerate, release to glide to a stop; the broom turns toward the
 * controller's yaw (set from the mouse cursor) with limited turn rate; the weapon's modifier (aiming, e.g. the
 * lowered lance) can change speed and turning and grant the boost, which raises the max speed.
 * Inputs travel in the saved-move compressed flags so everything is client predicted.
 */
UCLASS()
class PUNCHABUNCH_API UPABBroomMovementComponent : public UCharacterMovementComponent
{
	GENERATED_BODY()

	friend class FSavedMove_PABBroom;

public:
	enum ECustomMode : uint8 { CMOVE_Broom = 0 };

	UPABBroomMovementComponent();

	// Input state (set locally on the owning client, replicated via compressed flags).
	uint8 bWantsAccel : 1;
	/** Weapon modifier held (lance lowered); its effect comes from APABRider::GetModifierEffect. */
	uint8 bWantsModifier : 1;

	/** True while the held modifier grants the boost and the broom is free to move (derived from input each tick). */
	bool IsBoosting() const { return bBoostActive; }
	void ResetBroomState();

	virtual void SetDefaultMovementMode() override;
	virtual void UpdateFromCompressedFlags(uint8 Flags) override;
	virtual FNetworkPredictionData_Client* GetPredictionData_Client() const override;
	virtual float GetMaxSpeed() const override;
	virtual bool IsMovingOnGround() const override { return false; }
	virtual bool CanAttemptJump() const override { return false; }

protected:
	virtual void PhysCustom(float DeltaTime, int32 Iterations) override;

private:
	bool bBoostActive = false;
	/** 0..1: how far the modifier effect has blended in (follows bWantsModifier at the weapon's blend speed). */
	float ModifierAlpha = 0.f;
};

class FSavedMove_PABBroom : public FSavedMove_Character
{
public:
	typedef FSavedMove_Character Super;

	uint8 bSavedAccel : 1;
	uint8 bSavedModifier : 1;

	virtual void Clear() override;
	virtual uint8 GetCompressedFlags() const override;
	virtual bool CanCombineWith(const FSavedMovePtr& NewMove, ACharacter* InCharacter, float MaxDelta) const override;
	virtual void SetMoveFor(ACharacter* C, float InDeltaTime, FVector const& NewAccel, FNetworkPredictionData_Client_Character& ClientData) override;
};

class FNetworkPredictionData_Client_PABBroom : public FNetworkPredictionData_Client_Character
{
public:
	typedef FNetworkPredictionData_Client_Character Super;
	explicit FNetworkPredictionData_Client_PABBroom(const UCharacterMovementComponent& ClientMovement) : Super(ClientMovement) {}
	virtual FSavedMovePtr AllocateNewMove() override;
};
