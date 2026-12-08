// Copyright Punch A Bunch.
#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "PABTuning.generated.h"

/** All gameplay numbers in one place. Edit in Project Settings > Game > Punch A Bunch Tuning. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Punch A Bunch Tuning"))
class PUNCHABUNCH_API UPABTuning : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	static const UPABTuning* Get() { return GetDefault<UPABTuning>(); }

	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	// ---------- Movement ----------
	/** Absolute Z the riders hover at (arena floor top is Z = 0). */
	UPROPERTY(Config, EditAnywhere, Category = "Movement") float HoverHeight = 130.f;
	UPROPERTY(Config, EditAnywhere, Category = "Movement") float MinSpeed = 250.f;
	UPROPERTY(Config, EditAnywhere, Category = "Movement") float MaxSpeed = 1050.f;
	UPROPERTY(Config, EditAnywhere, Category = "Movement") float Acceleration = 900.f;
	UPROPERTY(Config, EditAnywhere, Category = "Movement") float Deceleration = 1300.f;
	/** Turn rate (deg/s) at minimum speed. */
	UPROPERTY(Config, EditAnywhere, Category = "Movement") float TurnRateSlow = 260.f;
	/** Turn rate (deg/s) at maximum speed. */
	UPROPERTY(Config, EditAnywhere, Category = "Movement") float TurnRateFast = 130.f;
	/** How fast sideways drift (and knockback) bleeds off. */
	UPROPERTY(Config, EditAnywhere, Category = "Movement") float Grip = 3.f;
	/** How fast speed recovers when below MinSpeed (e.g. after being knocked backwards). */
	UPROPERTY(Config, EditAnywhere, Category = "Movement") float SpeedRecovery = 2.f;
	/** Restitution when bouncing off solid props or other riders. */
	UPROPERTY(Config, EditAnywhere, Category = "Movement") float BounceRestitution = 0.6f;
	UPROPERTY(Config, EditAnywhere, Category = "Movement") float BumpImpulse = 650.f;

	UPROPERTY(Config, EditAnywhere, Category = "Boost") float BoostImpulse = 1100.f;
	UPROPERTY(Config, EditAnywhere, Category = "Boost") float BoostDuration = 0.5f;
	UPROPERTY(Config, EditAnywhere, Category = "Boost") float BoostCooldown = 3.f;
	UPROPERTY(Config, EditAnywhere, Category = "Boost") float BoostTurnMultiplier = 0.4f;

	// ---------- Rules ----------
	UPROPERTY(Config, EditAnywhere, Category = "Rules") int32 LivesPerRound = 3;
	UPROPERTY(Config, EditAnywhere, Category = "Rules") int32 RoundsToWin = 3;
	UPROPERTY(Config, EditAnywhere, Category = "Rules") float RespawnDelay = 2.f;
	UPROPERTY(Config, EditAnywhere, Category = "Rules") float SpawnInvulnerability = 1.5f;
	/** Hidden time you may spend outside the arena before you are lost. */
	UPROPERTY(Config, EditAnywhere, Category = "Rules") float OutOfBoundsGrace = 3.f;
	UPROPERTY(Config, EditAnywhere, Category = "Rules") float CountdownTime = 3.f;
	UPROPERTY(Config, EditAnywhere, Category = "Rules") float RoundEndTime = 4.f;
	UPROPERTY(Config, EditAnywhere, Category = "Rules") float MatchEndTime = 8.f;
	/** After this many seconds of a round the arena rim starts crumbling. */
	UPROPERTY(Config, EditAnywhere, Category = "Rules") float SuddenDeathTime = 90.f;
	UPROPERTY(Config, EditAnywhere, Category = "Rules") float CrumbleDuration = 60.f;
	UPROPERTY(Config, EditAnywhere, Category = "Rules") float KillCreditTime = 4.f;

	// ---------- Magnet ----------
	UPROPERTY(Config, EditAnywhere, Category = "Magnet") float MagnetRange = 1500.f;
	UPROPERTY(Config, EditAnywhere, Category = "Magnet") float MagnetConeHalfAngle = 40.f;
	/** Impulse applied every 0.1s while pulling. */
	UPROPERTY(Config, EditAnywhere, Category = "Magnet") float MagnetPullPulse = 140.f;
	UPROPERTY(Config, EditAnywhere, Category = "Magnet") float MagnetPushImpulse = 1700.f;
	UPROPERTY(Config, EditAnywhere, Category = "Magnet") float MagnetManaMax = 100.f;
	UPROPERTY(Config, EditAnywhere, Category = "Magnet") float MagnetPullCostPerSec = 35.f;
	UPROPERTY(Config, EditAnywhere, Category = "Magnet") float MagnetPushCost = 40.f;
	UPROPERTY(Config, EditAnywhere, Category = "Magnet") float MagnetManaRegen = 20.f;
	UPROPERTY(Config, EditAnywhere, Category = "Magnet") float MagnetPullSpeedMultiplier = 0.8f;

	// ---------- Glove ----------
	UPROPERTY(Config, EditAnywhere, Category = "Glove") float GloveJabRange = 420.f;
	UPROPERTY(Config, EditAnywhere, Category = "Glove") float GloveJabImpulse = 1300.f;
	UPROPERTY(Config, EditAnywhere, Category = "Glove") float GloveJabCooldown = 0.6f;
	UPROPERTY(Config, EditAnywhere, Category = "Glove") float GloveHaymakerRange = 700.f;
	UPROPERTY(Config, EditAnywhere, Category = "Glove") float GloveHaymakerImpulse = 3300.f;
	UPROPERTY(Config, EditAnywhere, Category = "Glove") float GloveMaxChargeTime = 1.2f;
	UPROPERTY(Config, EditAnywhere, Category = "Glove") float GloveHaymakerCooldown = 1.f;
	UPROPERTY(Config, EditAnywhere, Category = "Glove") float GloveConeHalfAngle = 35.f;
	UPROPERTY(Config, EditAnywhere, Category = "Glove") float GloveChargeSpeedMultiplier = 0.65f;

	// ---------- Lance ----------
	UPROPERTY(Config, EditAnywhere, Category = "Lance") float LanceTipDistance = 280.f;
	UPROPERTY(Config, EditAnywhere, Category = "Lance") float LanceTipDistanceLowered = 330.f;
	UPROPERTY(Config, EditAnywhere, Category = "Lance") float LanceTipRadius = 45.f;
	UPROPERTY(Config, EditAnywhere, Category = "Lance") float LanceLoweredSpeedMultiplier = 1.35f;
	UPROPERTY(Config, EditAnywhere, Category = "Lance") float LanceLoweredTurnMultiplier = 0.5f;
	UPROPERTY(Config, EditAnywhere, Category = "Lance") float LanceThrustImpulse = 900.f;
	UPROPERTY(Config, EditAnywhere, Category = "Lance") float LanceThrustCooldown = 1.5f;
	UPROPERTY(Config, EditAnywhere, Category = "Lance") float LanceClashImpulse = 1600.f;

	// ---------- Hazards ----------
	UPROPERTY(Config, EditAnywhere, Category = "Hazards") int32 BrambleHitsToKill = 3;
	UPROPERTY(Config, EditAnywhere, Category = "Hazards") float BrambleImpulse = 1400.f;
	UPROPERTY(Config, EditAnywhere, Category = "Hazards") float ToadstoolImpulse = 2300.f;
	UPROPERTY(Config, EditAnywhere, Category = "Hazards") float PortalCooldown = 1.f;
};
