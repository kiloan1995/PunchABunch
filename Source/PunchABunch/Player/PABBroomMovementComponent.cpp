// Copyright Punch A Bunch.
#include "Player/PABBroomMovementComponent.h"

#include "Core/PABTuning.h"
#include "GameFramework/Character.h"
#include "Player/PABRider.h"

UPABBroomMovementComponent::UPABBroomMovementComponent()
{
	bWantsAccel = false;
	bWantsDecel = false;
	bWantsBoost = false;
	bWantsModifier = false;

	GravityScale = 0.f;
	bOrientRotationToMovement = false;
	bUseControllerDesiredRotation = false;
	NavAgentProps.bCanFly = true;
	NavAgentProps.bCanJump = false;
	MaxFlySpeed = 4000.f;
	MaxCustomMovementSpeed = 4000.f;
	bRunPhysicsWithNoController = true;
}

float UPABBroomMovementComponent::GetBoostReadyAlpha() const
{
	const float Cooldown = UPABTuning::Get()->BoostCooldown;
	return Cooldown > 0.f ? 1.f - FMath::Clamp(BoostCooldownLeft / Cooldown, 0.f, 1.f) : 1.f;
}

void UPABBroomMovementComponent::ResetBroomState()
{
	bWantsAccel = bWantsDecel = bWantsBoost = bWantsModifier = false;
	BoostCooldownLeft = 0.f;
	BoostTimeLeft = 0.f;
	Velocity = FVector::ZeroVector;
}

void UPABBroomMovementComponent::SetDefaultMovementMode()
{
	SetMovementMode(MOVE_Custom, CMOVE_Broom);
}

float UPABBroomMovementComponent::GetMaxSpeed() const
{
	// Generous cap: knockbacks and boosts exceed the cruise max on purpose.
	return 5000.f;
}

void UPABBroomMovementComponent::UpdateFromCompressedFlags(uint8 Flags)
{
	Super::UpdateFromCompressedFlags(Flags);
	bWantsAccel = (Flags & FSavedMove_Character::FLAG_Custom_0) != 0;
	bWantsDecel = (Flags & FSavedMove_Character::FLAG_Custom_1) != 0;
	bWantsBoost = (Flags & FSavedMove_Character::FLAG_Custom_2) != 0;
	bWantsModifier = (Flags & FSavedMove_Character::FLAG_Custom_3) != 0;
}

FNetworkPredictionData_Client* UPABBroomMovementComponent::GetPredictionData_Client() const
{
	if (!ClientPredictionData)
	{
		UPABBroomMovementComponent* MutableThis = const_cast<UPABBroomMovementComponent*>(this);
		MutableThis->ClientPredictionData = new FNetworkPredictionData_Client_PABBroom(*this);
	}
	return ClientPredictionData;
}

void UPABBroomMovementComponent::PhysCustom(float DeltaTime, int32 Iterations)
{
	if (DeltaTime < MIN_TICK_TIME || !UpdatedComponent || !CharacterOwner)
	{
		return;
	}

	const UPABTuning* T = UPABTuning::Get();
	APABRider* Rider = Cast<APABRider>(CharacterOwner);
	const bool bFrozen = Rider && Rider->IsMovementFrozen();

	float SpeedMul = 1.f;
	float TurnMul = 1.f;
	if (bWantsModifier && Rider)
	{
		Rider->GetModifierMultipliers(SpeedMul, TurnMul);
	}

	// --- Boost ---
	BoostCooldownLeft = FMath::Max(0.f, BoostCooldownLeft - DeltaTime);
	BoostTimeLeft = FMath::Max(0.f, BoostTimeLeft - DeltaTime);

	FRotator Rot = UpdatedComponent->GetComponentRotation();
	Rot.Pitch = 0.f;
	Rot.Roll = 0.f;

	if (bWantsBoost && BoostCooldownLeft <= 0.f && !bFrozen)
	{
		BoostCooldownLeft = T->BoostCooldown;
		BoostTimeLeft = T->BoostDuration;
		Velocity += Rot.Vector() * T->BoostImpulse;
	}
	if (BoostTimeLeft > 0.f)
	{
		TurnMul *= T->BoostTurnMultiplier;
	}

	// --- Steering toward the controller yaw (cursor) ---
	const float Speed2D = Velocity.Size2D();
	const float SpeedAlpha = FMath::Clamp((Speed2D - T->MinSpeed) / FMath::Max(1.f, T->MaxSpeed - T->MinSpeed), 0.f, 1.f);
	const float TurnRate = FMath::Lerp(T->TurnRateSlow, T->TurnRateFast, SpeedAlpha) * TurnMul;
	float TargetYaw = Rot.Yaw;
	if (CharacterOwner->GetLocalRole() != ROLE_SimulatedProxy && CharacterOwner->Controller)
	{
		TargetYaw = CharacterOwner->GetControlRotation().Yaw;
	}
	const float DeltaYaw = FMath::FindDeltaAngleDegrees(Rot.Yaw, TargetYaw);
	const float MaxStep = TurnRate * DeltaTime;
	Rot.Yaw = FRotator::NormalizeAxis(Rot.Yaw + FMath::Clamp(DeltaYaw, -MaxStep, MaxStep));
	const FVector Fwd = Rot.Vector();
	const FVector Right = FVector::CrossProduct(FVector::UpVector, Fwd);

	// --- Longitudinal speed (throttle) & lateral drift ---
	FVector Vel2D(Velocity.X, Velocity.Y, 0.f);
	float Forward = FVector::DotProduct(Vel2D, Fwd);
	float Lateral = FVector::DotProduct(Vel2D, Right);

	const float MaxS = T->MaxSpeed * SpeedMul;
	const float MinS = T->MinSpeed;
	if (bFrozen)
	{
		Forward = 0.f;
		Lateral = 0.f;
	}
	else
	{
		if (Forward < MinS)
		{
			// Recovering from knockback (or spawn): ease back up to hover speed.
			Forward = FMath::FInterpTo(Forward, MinS, DeltaTime, T->SpeedRecovery);
			if (bWantsAccel)
			{
				Forward += T->Acceleration * DeltaTime;
			}
		}
		else if (Forward > MaxS)
		{
			// Above max (boost / speed modifier released): bleed off.
			Forward = FMath::FInterpTo(Forward, MaxS, DeltaTime, BoostTimeLeft > 0.f ? 0.6f : 2.5f);
			if (bWantsDecel)
			{
				Forward -= T->Deceleration * DeltaTime;
			}
		}
		else
		{
			if (bWantsAccel)
			{
				Forward = FMath::Min(MaxS, Forward + T->Acceleration * DeltaTime);
			}
			if (bWantsDecel)
			{
				Forward = FMath::Max(MinS, Forward - T->Deceleration * DeltaTime);
			}
		}
		const float Grip = BoostTimeLeft > 0.f ? T->Grip * 0.5f : T->Grip;
		Lateral = FMath::FInterpTo(Lateral, 0.f, DeltaTime, Grip);
	}

	Velocity = Fwd * Forward + Right * Lateral;
	Velocity.Z = 0.f;

	// --- Move, keeping a constant hover height ---
	const FVector OldLocation = UpdatedComponent->GetComponentLocation();
	FVector Delta = Velocity * DeltaTime;
	Delta.Z = T->HoverHeight - OldLocation.Z;

	FHitResult Hit(1.f);
	SafeMoveUpdatedComponent(Delta, Rot.Quaternion(), true, Hit);

	if (Hit.IsValidBlockingHit())
	{
		const FVector PreVelocity = Velocity;
		FVector N = Hit.Normal.GetSafeNormal2D();
		if (N.IsNearlyZero())
		{
			N = -Velocity.GetSafeNormal2D();
		}
		const float Into = FVector::DotProduct(Velocity, N);
		if (Into < 0.f)
		{
			Velocity -= (1.f + T->BounceRestitution) * Into * N;
		}
		if (Rider)
		{
			Rider->OnBroomBump(Hit, PreVelocity);
		}
		SlideAlongSurface(Delta, 1.f - Hit.Time, N, Hit, true);
	}
}

// ---------------------------------------------------------------------------------------------

void FSavedMove_PABBroom::Clear()
{
	Super::Clear();
	bSavedAccel = bSavedDecel = bSavedBoost = bSavedModifier = false;
	SavedBoostCooldownLeft = 0.f;
	SavedBoostTimeLeft = 0.f;
}

uint8 FSavedMove_PABBroom::GetCompressedFlags() const
{
	uint8 Result = Super::GetCompressedFlags();
	if (bSavedAccel) { Result |= FLAG_Custom_0; }
	if (bSavedDecel) { Result |= FLAG_Custom_1; }
	if (bSavedBoost) { Result |= FLAG_Custom_2; }
	if (bSavedModifier) { Result |= FLAG_Custom_3; }
	return Result;
}

bool FSavedMove_PABBroom::CanCombineWith(const FSavedMovePtr& NewMove, ACharacter* InCharacter, float MaxDelta) const
{
	const FSavedMove_PABBroom* Other = static_cast<const FSavedMove_PABBroom*>(NewMove.Get());
	if (bSavedAccel != Other->bSavedAccel || bSavedDecel != Other->bSavedDecel ||
		bSavedBoost != Other->bSavedBoost || bSavedModifier != Other->bSavedModifier)
	{
		return false;
	}
	// Steering depends on control rotation; never combine moves that turned.
	if (!FMath::IsNearlyEqual(SavedControlRotation.Yaw, Other->SavedControlRotation.Yaw, 0.5f))
	{
		return false;
	}
	return Super::CanCombineWith(NewMove, InCharacter, MaxDelta);
}

void FSavedMove_PABBroom::SetMoveFor(ACharacter* C, float InDeltaTime, FVector const& NewAccel, FNetworkPredictionData_Client_Character& ClientData)
{
	Super::SetMoveFor(C, InDeltaTime, NewAccel, ClientData);
	if (const UPABBroomMovementComponent* Move = Cast<UPABBroomMovementComponent>(C->GetCharacterMovement()))
	{
		bSavedAccel = Move->bWantsAccel;
		bSavedDecel = Move->bWantsDecel;
		bSavedBoost = Move->bWantsBoost;
		bSavedModifier = Move->bWantsModifier;
		SavedBoostCooldownLeft = Move->BoostCooldownLeft;
		SavedBoostTimeLeft = Move->BoostTimeLeft;
	}
}

void FSavedMove_PABBroom::PrepMoveFor(ACharacter* C)
{
	Super::PrepMoveFor(C);
	if (UPABBroomMovementComponent* Move = Cast<UPABBroomMovementComponent>(C->GetCharacterMovement()))
	{
		Move->BoostCooldownLeft = SavedBoostCooldownLeft;
		Move->BoostTimeLeft = SavedBoostTimeLeft;
	}
}

FSavedMovePtr FNetworkPredictionData_Client_PABBroom::AllocateNewMove()
{
	return FSavedMovePtr(new FSavedMove_PABBroom());
}
