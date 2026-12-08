// Copyright Punch A Bunch.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "PABBroomMovementComponent.generated.h"

/**
 * Hover-broom movement: throttle only (accelerate / decelerate), the broom turns toward the
 * controller's yaw (set from the mouse cursor) with limited turn rate, plus a predicted boost.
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
	uint8 bWantsDecel : 1;
	uint8 bWantsBoost : 1;
	/** Gadget-specific modifier (lance lowered, glove charging, magnet pulling). */
	uint8 bWantsModifier : 1;

	float BoostCooldownLeft = 0.f;
	float BoostTimeLeft = 0.f;

	bool IsBoosting() const { return BoostTimeLeft > 0.f; }
	/** 1 = ready, 0 = just used. */
	float GetBoostReadyAlpha() const;
	void ResetBroomState();

	virtual void SetDefaultMovementMode() override;
	virtual void UpdateFromCompressedFlags(uint8 Flags) override;
	virtual FNetworkPredictionData_Client* GetPredictionData_Client() const override;
	virtual float GetMaxSpeed() const override;
	virtual bool IsMovingOnGround() const override { return false; }
	virtual bool CanAttemptJump() const override { return false; }

protected:
	virtual void PhysCustom(float DeltaTime, int32 Iterations) override;
};

class FSavedMove_PABBroom : public FSavedMove_Character
{
public:
	typedef FSavedMove_Character Super;

	uint8 bSavedAccel : 1;
	uint8 bSavedDecel : 1;
	uint8 bSavedBoost : 1;
	uint8 bSavedModifier : 1;
	float SavedBoostCooldownLeft = 0.f;
	float SavedBoostTimeLeft = 0.f;

	virtual void Clear() override;
	virtual uint8 GetCompressedFlags() const override;
	virtual bool CanCombineWith(const FSavedMovePtr& NewMove, ACharacter* InCharacter, float MaxDelta) const override;
	virtual void SetMoveFor(ACharacter* C, float InDeltaTime, FVector const& NewAccel, FNetworkPredictionData_Client_Character& ClientData) override;
	virtual void PrepMoveFor(ACharacter* C) override;
};

class FNetworkPredictionData_Client_PABBroom : public FNetworkPredictionData_Client_Character
{
public:
	typedef FNetworkPredictionData_Client_Character Super;
	explicit FNetworkPredictionData_Client_PABBroom(const UCharacterMovementComponent& ClientMovement) : Super(ClientMovement) {}
	virtual FSavedMovePtr AllocateNewMove() override;
};
