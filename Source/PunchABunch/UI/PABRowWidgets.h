// Copyright Punch A Bunch.
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Styling/SlateBrush.h"
#include "PABRowWidgets.generated.h"

class APABPlayerState;
class UBorder;
class UImage;
class UPanelWidget;
class UTextBlock;

/**
 * One wizard in the lobby's player list (WBP_PAB_LobbyRowHost / WBP_PAB_LobbyRowGuest).
 * Every part is optional, so the host and guest rows can show different things:
 * Portrait (house disc + tinted hat) or Empty for an open seat, Name, ReadyDot + HostTag (host layout),
 * Crown + ReadyBadge / Waiting (guest layout).
 */
UCLASS(Abstract)
class PUNCHABUNCH_API UPABLobbyPlayerRow : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Fills the row; null shows an empty seat. bMe highlights the local player's name. */
	void SetPlayer(const APABPlayerState* Player, bool bMe);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PAB Row")
	FText EmptyText = NSLOCTEXT("PAB", "EmptySlot", "Empty Slot");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PAB Row")
	FSlateColor NameColor = FSlateColor(FLinearColor::White);
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PAB Row")
	FSlateColor MyNameColor = FSlateColor(FLinearColor::Yellow);
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PAB Row")
	FSlateColor EmptyNameColor = FSlateColor(FLinearColor::Gray);
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PAB Row")
	FLinearColor ReadyColor = FLinearColor::Green;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PAB Row")
	FLinearColor WaitingColor = FLinearColor::Yellow;
	/** Portrait disc = house color * DiscTint + DiscBase. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PAB Row")
	float DiscTint = 0.35f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PAB Row")
	FLinearColor DiscBase = FLinearColor(0.02f, 0.f, 0.05f, 0.65f);

	/** Guest rows only show occupied seats. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PAB Row")
	bool bHideWhenEmpty = false;

protected:
	UPROPERTY(BlueprintReadOnly, Category = "PAB Row", meta = (BindWidgetOptional))
	TObjectPtr<UWidget> Portrait;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Row", meta = (BindWidgetOptional))
	TObjectPtr<UBorder> Disc;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Row", meta = (BindWidgetOptional))
	TObjectPtr<UImage> Hat;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Row", meta = (BindWidgetOptional))
	TObjectPtr<UWidget> Empty;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Row", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Name;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Row", meta = (BindWidgetOptional))
	TObjectPtr<UBorder> ReadyDot;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Row", meta = (BindWidgetOptional))
	TObjectPtr<UWidget> HostTag;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Row", meta = (BindWidgetOptional))
	TObjectPtr<UWidget> Crown;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Row", meta = (BindWidgetOptional))
	TObjectPtr<UWidget> ReadyBadge;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Row", meta = (BindWidgetOptional))
	TObjectPtr<UWidget> Waiting;
};

/** A player's card on the HUD (WBP_PAB_PlayerCard): name, hat-lives (the Image children of Hats), points. */
UCLASS(Abstract)
class PUNCHABUNCH_API UPABPlayerCard : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetPlayer(const APABPlayerState* Player, int32 MaxLives, bool bShowPoints);

	/** Card fill = house color * CardTint, alpha CardAlpha (CardAlphaOut once out of hats). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PAB Card")
	float CardTint = 0.8f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PAB Card")
	float CardAlpha = 0.92f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PAB Card")
	float CardAlphaOut = 0.45f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PAB Card")
	FLinearColor HatColor = FLinearColor::Yellow;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PAB Card")
	FLinearColor LostHatColor = FLinearColor(0.15f, 0.12f, 0.2f, 0.6f);

protected:
	UPROPERTY(BlueprintReadOnly, Category = "PAB Card", meta = (BindWidget))
	TObjectPtr<UBorder> Card;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Card", meta = (BindWidget))
	TObjectPtr<UTextBlock> Name;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Card", meta = (BindWidget))
	TObjectPtr<UPanelWidget> Hats;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Card", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Points;
};

/**
 * Scoreboard row (WBP_PAB_ScoreRow) or header (WBP_PAB_ScoreHeader): six columns Col0..Col5
 * (rank, wizard, then four stats). Rows also have a Background and a rank Badge.
 */
UCLASS(Abstract)
class PUNCHABUNCH_API UPABScoreRow : public UUserWidget
{
	GENERATED_BODY()

public:
	static constexpr int32 NumCols = 6;

	void SetColumns(const FString (&Texts)[NumCols]);
	/** Rank badge, row frame and name color for a player row. */
	void SetRowLook(int32 Rank, bool bMe, const FLinearColor& NameColor);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PAB Score")
	FSlateBrush RowBrush;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PAB Score")
	FSlateBrush MyRowBrush;
	/** Badges for ranks 1, 2, 3 and everyone else. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PAB Score")
	TArray<FSlateBrush> RankBrushes;
	/** Rank number color on the gold/silver/bronze badges and on the plain one. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PAB Score")
	FSlateColor PodiumRankColor = FSlateColor(FLinearColor(0.16f, 0.06f, 0.02f, 1.f));
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "PAB Score")
	FSlateColor RankColor = FSlateColor(FLinearColor::White);

protected:
	virtual void NativeOnInitialized() override;

	UPROPERTY(BlueprintReadOnly, Category = "PAB Score", meta = (BindWidget)) TObjectPtr<UTextBlock> Col0;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Score", meta = (BindWidget)) TObjectPtr<UTextBlock> Col1;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Score", meta = (BindWidget)) TObjectPtr<UTextBlock> Col2;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Score", meta = (BindWidget)) TObjectPtr<UTextBlock> Col3;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Score", meta = (BindWidget)) TObjectPtr<UTextBlock> Col4;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Score", meta = (BindWidget)) TObjectPtr<UTextBlock> Col5;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Score", meta = (BindWidgetOptional)) TObjectPtr<UBorder> Background;
	UPROPERTY(BlueprintReadOnly, Category = "PAB Score", meta = (BindWidgetOptional)) TObjectPtr<UImage> Badge;

private:
	UTextBlock* Cols[NumCols] = {};
};
