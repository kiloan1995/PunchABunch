// Copyright Punch A Bunch.
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PABHUDWidget.generated.h"

class UBorder;
class UCanvasPanel;
class UHorizontalBox;
class UTextBlock;
class UVerticalBox;
class APABPlayerState;
class UPABOptionsWidget;
class UPABButton;
class UProgressBar;

/** In-game HUD: player cards with hat-lives, banner, scoreboard, pause menu. */
UCLASS()
class PUNCHABUNCH_API UPABHUDWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual bool Initialize() override;
	void UpdateHUD(float DeltaTime);

private:
	static constexpr int32 MaxCards = 8;
	static constexpr int32 MaxHats = 5;

	struct FCard
	{
		UBorder* Root = nullptr;
		UTextBlock* Name = nullptr;
		UTextBlock* Wins = nullptr;
		UBorder* Hats[MaxHats] = {};
	};

	static constexpr int32 NumScoreCols = 6;

	struct FScoreRow
	{
		UBorder* Root = nullptr;
		UTextBlock* Cols[NumScoreCols] = {};
		class UImage* Badge = nullptr;
	};

	void Build();
	void UpdateCards(const TArray<APABPlayerState*>& Players);
	void UpdateScoreboard(bool bVisible);
	void UpdateLeaveHold(float DeltaTime);
	void SetBanner(const FString& Big, const FString& Small, const FLinearColor& Color);

	UPROPERTY(Transient) TObjectPtr<UCanvasPanel> Root;
	UBorder* OOBEdges[4] = {};
	float OOBShown = 0.f;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> BannerBig;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> BannerSmall;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> ThornText;
	UPROPERTY(Transient) TObjectPtr<UBorder> ScorePanel;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> ScoreTitle;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> AwardsText;
	UPROPERTY(Transient) TObjectPtr<UPABButton> LobbyButton;
	/** Guests on the final scoreboard: hold to leave the game and go to the main menu. */
	UPROPERTY(Transient) TObjectPtr<UPABButton> LeaveHoldButton;
	UPROPERTY(Transient) TObjectPtr<UProgressBar> LeaveHoldProgress;
	static constexpr float LeaveHoldTime = 2.f;
	float LeaveHeld = 0.f;
	bool bLobbyRequested = false;
	bool bLeaving = false;
	UPROPERTY(Transient) TObjectPtr<UBorder> PausePanel;
	UPROPERTY(Transient) TObjectPtr<UPABOptionsWidget> OptionsWidget;
	bool bOptionsOpen = false;
	int32 LastCountdownBeat = -1;

	FCard Cards[MaxCards];
	FScoreRow ScoreRows[MaxCards + 1];
	float FlyTextTime = 0.f;
	int32 LastPhase = -1;
};
