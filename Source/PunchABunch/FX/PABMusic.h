// Copyright Punch A Bunch.
#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Tickable.h"
#include "PABMusic.generated.h"

class UAudioComponent;
class USoundBase;

/** Music intensity. One looping track per mood. */
UENUM(BlueprintType)
enum class EPABMusicMood : uint8
{
	/** Menus, lobby and every scoreboard screen. */
	Calm,
	/** Regular play. */
	Medium,
	/** Action moments. */
	Quick,
	MAX UMETA(Hidden)
};

UENUM()
enum class EPABMusicSync : uint8
{
	/**
	 * A loop starts from its beginning when it fades in and stops once it is fully faded out.
	 * Works with loops of any tempo and length. During the crossfade two different grooves overlap.
	 */
	Restart,
	/**
	 * All loops start together and run all the time; only their volumes change. Use this when the three
	 * loops are versions of one piece with the same BPM and the same length: they then stay beat-aligned
	 * forever and every crossfade is in time, without any BPM math.
	 */
	Layered
};

USTRUCT()
struct FPABMusicLoop
{
	GENERATED_BODY()

	/** Looping music. A Sound Wave is forced to loop at runtime if its Looping flag is off. */
	UPROPERTY(EditAnywhere, Category = "Music")
	TSoftObjectPtr<USoundBase> Sound;

	UPROPERTY(EditAnywhere, Category = "Music", meta = (ClampMin = "0", ClampMax = "2"))
	float Volume = 1.f;

	/** Seconds this loop takes to fade in. The loop it replaces fades out over the same time. */
	UPROPERTY(EditAnywhere, Category = "Music", meta = (ClampMin = "0", Units = "s"))
	float FadeInTime = 5.f;
};

/** Project Settings > Game > Punch A Bunch Music. */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Punch A Bunch Music"))
class PUNCHABUNCH_API UPABMusicSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPABMusicSettings();
	static const UPABMusicSettings* Get() { return GetDefault<UPABMusicSettings>(); }
	virtual FName GetCategoryName() const override { return TEXT("Game"); }

	/** Main menu, lobby and scoreboards. */
	UPROPERTY(Config, EditAnywhere, Category = "Loops")
	FPABMusicLoop Calm;

	/** Regular play. */
	UPROPERTY(Config, EditAnywhere, Category = "Loops")
	FPABMusicLoop Medium;

	/** Action moments. */
	UPROPERTY(Config, EditAnywhere, Category = "Loops")
	FPABMusicLoop Quick;

	UPROPERTY(Config, EditAnywhere, Category = "Playback")
	EPABMusicSync SyncMode = EPABMusicSync::Restart;

	/** After the last action moment ends, the quick loop keeps going this long, so short pauses in the action don't flip the music back and forth. */
	UPROPERTY(Config, EditAnywhere, Category = "Playback", meta = (ClampMin = "0", Units = "s"))
	float ActionHoldTime = 3.f;

	const FPABMusicLoop& GetLoop(EPABMusicMood Mood) const;
};

/**
 * Event-driven dynamic music. Lives as long as the game instance, so it plays seamlessly through every
 * level change (menu -> lobby -> arenas -> lobby). Game code only reports events:
 *  - SetBaseMood: Calm (menus, scoreboards) or Medium (playing). Driven by the game phase.
 *  - Action moments: StartAction/StopAction for moments with a clear end, TriggerAction for timed ones.
 *    While any action is running (and the base mood is Medium) the quick loop plays.
 * Every change crossfades with an equal-power curve over the target loop's FadeInTime.
 *
 * Console: pab.Music.Action [Seconds], pab.Music.Mood calm|medium, pab.Music.Debug
 */
UCLASS()
class PUNCHABUNCH_API UPABMusicSubsystem : public UGameInstanceSubsystem, public FTickableGameObject
{
	GENERATED_BODY()

public:
	static UPABMusicSubsystem* Get(const UObject* WorldContext);

	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	// FTickableGameObject
	virtual void Tick(float DeltaTime) override;
	virtual ETickableTickType GetTickableTickType() const override { return ETickableTickType::Conditional; }
	virtual bool IsTickable() const override { return bInitialized; }
	virtual bool IsTickableWhenPaused() const override { return true; }
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UPABMusicSubsystem, STATGROUP_Tickables); }

	/** Calm or Medium. Switching to Calm also ends every action moment. */
	void SetBaseMood(EPABMusicMood Mood);
	EPABMusicMood GetBaseMood() const { return BaseMood; }

	/** An action moment that lasts until StopAction with the same source. */
	void StartAction(FName Source);
	void StopAction(FName Source);
	/** An action moment that lasts Seconds (extends a running one). */
	void TriggerAction(float Seconds);
	void ClearActions();
	bool IsActionActive() const { return ActionSources.Num() > 0 || ActionTimeLeft > 0.f; }

	/** The mood the music is heading to right now. */
	EPABMusicMood GetTargetMood() const;

	bool bDebug = false;

private:
	struct FLayer
	{
		/** 0 = silent, 1 = full volume (before the equal-power curve). */
		float Weight = 0.f;
	};

	void LoadSounds();
	UAudioComponent* StartLayer(int32 Index);
	void StopLayer(int32 Index);

	static constexpr int32 NumMoods = static_cast<int32>(EPABMusicMood::MAX);

	/** Indexed by EPABMusicMood. */
	UPROPERTY(Transient) TArray<TObjectPtr<USoundBase>> Sounds;
	UPROPERTY(Transient) TArray<TObjectPtr<UAudioComponent>> Components;
	FLayer Layers[NumMoods];

	EPABMusicMood BaseMood = EPABMusicMood::Calm;
	TSet<FName> ActionSources;
	float ActionTimeLeft = 0.f;
	bool bInitialized = false;
	bool bLayeredStarted = false;
};
