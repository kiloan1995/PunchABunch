// Copyright Punch A Bunch.
#pragma once

#include "CoreMinimal.h"
#include "Components/Button.h"
#include "Fonts/SlateFontInfo.h"
#include "Styling/SlateBrush.h"
#include "Styling/SlateTypes.h"
#include "PABUIStyle.generated.h"

class UWidgetTree;
class UTextBlock;
class UBorder;

/** Parchment & wax-seal look shared by all widgets. */
namespace PABUI
{
	extern PUNCHABUNCH_API const FLinearColor Parchment;
	extern PUNCHABUNCH_API const FLinearColor ParchmentDark;
	extern PUNCHABUNCH_API const FLinearColor Ink;
	extern PUNCHABUNCH_API const FLinearColor Gold;
	extern PUNCHABUNCH_API const FLinearColor WaxRed;
	extern PUNCHABUNCH_API const FLinearColor Night;

	PUNCHABUNCH_API FSlateFontInfo Font(int32 Size, bool bBold = true);
	PUNCHABUNCH_API FSlateBrush RoundedBrush(const FLinearColor& Fill, float Radius, const FLinearColor& Outline = FLinearColor::Transparent, float OutlineWidth = 0.f);
	PUNCHABUNCH_API FButtonStyle ButtonStyle(const FLinearColor& Fill);
	PUNCHABUNCH_API UTextBlock* Text(UWidgetTree* Tree, const FString& Content, int32 Size, const FLinearColor& Color = Ink, bool bShadow = false);
	PUNCHABUNCH_API UBorder* Panel(UWidgetTree* Tree, const FLinearColor& Fill = Parchment, float Radius = 18.f, float Padding = 18.f);
}

/** Button with a native click callback (no UFUNCTION binding needed by owners). */
UCLASS()
class PUNCHABUNCH_API UPABButton : public UButton
{
	GENERATED_BODY()
public:
	TFunction<void()> OnClickedNative;
	UTextBlock* Label = nullptr;

	static UPABButton* Make(UWidgetTree* Tree, const FString& Caption, int32 FontSize, const FLinearColor& Fill, TFunction<void()> OnClick);

	UFUNCTION() void HandleClicked();
};
