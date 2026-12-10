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
	UPROPERTY(Config, EditAnywhere, Category = "Movement") float MaxSpeed = 1050.f;
	UPROPERTY(Config, EditAnywhere, Category = "Movement") float Acceleration = 900.f;
	/** Automatic braking when W is released. */
	UPROPERTY(Config, EditAnywhere, Category = "Movement") float Deceleration = 900.f;
	/** Turn rate (deg/s) when standing still. */
	UPROPERTY(Config, EditAnywhere, Category = "Movement") float TurnRateSlow = 260.f;
	/** Turn rate (deg/s) at maximum speed. */
	UPROPERTY(Config, EditAnywhere, Category = "Movement") float TurnRateFast = 130.f;
	/** How fast sideways drift (and knockback) bleeds off. */
	UPROPERTY(Config, EditAnywhere, Category = "Movement") float Grip = 3.f;
	/** How fast backward drift (e.g. after being knocked backwards) fades out. */
	UPROPERTY(Config, EditAnywhere, Category = "Movement") float SpeedRecovery = 2.f;
	/** Restitution when bouncing off solid props or other riders. */
	UPROPERTY(Config, EditAnywhere, Category = "Movement") float BounceRestitution = 0.6f;
	UPROPERTY(Config, EditAnywhere, Category = "Movement") float BumpImpulse = 650.f;

	/** Max-speed multiplier while the boost key is held. */
	UPROPERTY(Config, EditAnywhere, Category = "Boost") float BoostSpeedMultiplier = 1.25f;

	// ---------- Rules ----------
	UPROPERTY(Config, EditAnywhere, Category = "Rules") int32 LivesPerRound = 3;
	/** Rounds in one tournament. */
	UPROPERTY(Config, EditAnywhere, Category = "Rules") int32 TournamentRounds = 3;
	/** Points per finish place (1st, 2nd, ...). Places past the end of the list score 0. */
	UPROPERTY(Config, EditAnywhere, Category = "Rules") TArray<int32> PlacementPoints = { 8, 6, 5, 4, 3, 2, 1, 0 };
	UPROPERTY(Config, EditAnywhere, Category = "Rules") float RespawnDelay = 2.f;
	UPROPERTY(Config, EditAnywhere, Category = "Rules") float SpawnInvulnerability = 1.5f;
	/** Hidden time you may spend outside the arena before you are lost. */
	UPROPERTY(Config, EditAnywhere, Category = "Rules") float OutOfBoundsGrace = 3.f;
	UPROPERTY(Config, EditAnywhere, Category = "Rules") float CountdownTime = 3.f;
	UPROPERTY(Config, EditAnywhere, Category = "Rules") float RoundEndTime = 8.f;
	/** Seconds the final scoreboard stays up before everyone returns to the lobby. 0 = until the host presses "Back to the lobby". */
	UPROPERTY(Config, EditAnywhere, Category = "Rules") float MatchEndTime = 0.f;
	UPROPERTY(Config, EditAnywhere, Category = "Rules") float KillCreditTime = 4.f;

	// ---------- Loading screen ----------
	/** Seconds for the loading image to fade in from black, and back out to black. */
	UPROPERTY(Config, EditAnywhere, Category = "Loading Screen") float LoadingFadeTime = 0.5f;
	/** The loading image stays fully shown at least this long, even if the map is ready sooner. */
	UPROPERTY(Config, EditAnywhere, Category = "Loading Screen") float LoadingMinImageTime = 0.5f;
	/** Arena: the countdown waits for every player's loading screen to close, but at most this many seconds. */
	UPROPERTY(Config, EditAnywhere, Category = "Loading Screen") float LoadingWaitTimeout = 20.f;

	int32 GetPlacementPoints(int32 Place) const
	{
		return Place >= 1 && PlacementPoints.IsValidIndex(Place - 1) ? PlacementPoints[Place - 1] : 0;
	}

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

	// ---------- Burning barrel ----------
	/** Burn time before the blast is random between min and max. */
	UPROPERTY(Config, EditAnywhere, Category = "Burning Barrel") float BarrelFuseMin = 10.f;
	UPROPERTY(Config, EditAnywhere, Category = "Burning Barrel") float BarrelFuseMax = 15.f;
	/** Fuse when set off by another barrel's explosion (chain reaction). */
	UPROPERTY(Config, EditAnywhere, Category = "Burning Barrel") float BarrelChainFuse = 0.6f;
	/** Everyone inside this radius is killed. */
	UPROPERTY(Config, EditAnywhere, Category = "Burning Barrel") float BarrelBlastRadius = 350.f;
	/** Riders between the blast radius and this radius are knocked away. */
	UPROPERTY(Config, EditAnywhere, Category = "Burning Barrel") float BarrelShoveRadius = 750.f;
	UPROPERTY(Config, EditAnywhere, Category = "Burning Barrel") float BarrelShoveImpulse = 1900.f;
	/** Physics mass; resists the push riders apply when they slide along it. */
	UPROPERTY(Config, EditAnywhere, Category = "Burning Barrel") float BarrelMass = 160.f;
	/** Scales every shove (bumps, gadgets, blasts): lower = heavier-feeling barrel. */
	UPROPERTY(Config, EditAnywhere, Category = "Burning Barrel") float BarrelPushScale = 0.4f;

	// ---------- Network ----------
	/**
	 * A host lets players in only if their game version (Project Settings > Description > Project Version)
	 * equals its own. Lobbies with another version still show up in the game list; joining one explains the
	 * mismatch. Off: any version may join (only the engine build must match).
	 */
	UPROPERTY(Config, EditAnywhere, Category = "Network") bool bRequireSameVersion = true;
};
