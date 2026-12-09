// Copyright Punch A Bunch.
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PABHUDWidget.generated.h"

class UBorder;
class UCanvasPanel;
class UHorizontalBox;
class UProgressBar;
class UTextBlock;
class UVerticalBox;
class APABPlayerState;
class UPABOptionsWidget;

/** In-game HUD: player cards with hat-lives, banner, gadget badge, boost, scoreboard, pause menu. */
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

	struct FScoreRow
	{
		UHorizontalBox* Root = nullptr;
		UTextBlock* Cols[5] = {};
	};

	void Build();
	void UpdateCards(const TArray<APABPlayerState*>& Players);
	void UpdateScoreboard(const TArray<APABPlayerState*>& Players, bool bVisible, bool bMatchEnd);
	void SetBanner(const FString& Big, const FString& Small, const FLinearColor& Color);

	UPROPERTY(Transient) TObjectPtr<UCanvasPanel> Root;
	UBorder* OOBEdges[4] = {};
	float OOBShown = 0.f;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> BannerBig;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> BannerSmall;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> GadgetName;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> GadgetHint;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> MeterLabel;
	UPROPERTY(Transient) TObjectPtr<UProgressBar> MeterBar;
	UPROPERTY(Transient) TObjectPtr<UProgressBar> BoostBar;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> ThornText;
	UPROPERTY(Transient) TObjectPtr<UBorder> ScorePanel;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> ScoreTitle;
	UPROPERTY(Transient) TObjectPtr<UTextBlock> AwardsText;
	UPROPERTY(Transient) TObjectPtr<UBorder> PausePanel;
	UPROPERTY(Transient) TObjectPtr<UPABOptionsWidget> OptionsWidget;
	bool bOptionsOpen = false;
	int32 LastCountdownBeat = -1;

	FCard Cards[MaxCards];
	FScoreRow ScoreRows[MaxCards + 1];
	float FlyTextTime = 0.f;
	int32 LastPhase = -1;
};
