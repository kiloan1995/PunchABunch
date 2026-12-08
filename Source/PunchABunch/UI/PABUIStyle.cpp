// Copyright Punch A Bunch.
#include "UI/PABUIStyle.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "Engine/Font.h"
#include "Styling/CoreStyle.h"

namespace PABUI
{
	const FLinearColor Parchment(0.98f, 0.86f, 0.62f, 0.94f);
	const FLinearColor ParchmentDark(0.75f, 0.52f, 0.28f, 1.f);
	const FLinearColor Ink(0.16f, 0.07f, 0.03f, 1.f);
	const FLinearColor Gold(1.f, 0.78f, 0.15f, 1.f);
	const FLinearColor WaxRed(0.75f, 0.06f, 0.1f, 1.f);
	const FLinearColor Night(0.06f, 0.04f, 0.15f, 0.85f);

	FSlateFontInfo Font(int32 Size, bool bBold)
	{
		// Optional custom rounded font: import e.g. an OFL font as /Game/PAB/UI/F_PAB.
		if (const UObject* Custom = LoadObject<UFont>(nullptr, TEXT("/Game/PAB/UI/F_PAB.F_PAB"), nullptr, LOAD_NoWarn | LOAD_Quiet))
		{
			return FSlateFontInfo(Custom, Size, bBold ? FName(TEXT("Bold")) : FName(TEXT("Regular")));
		}
		return FCoreStyle::GetDefaultFontStyle(bBold ? "Bold" : "Regular", Size);
	}

	FSlateBrush RoundedBrush(const FLinearColor& Fill, float Radius, const FLinearColor& Outline, float OutlineWidth)
	{
		FSlateBrush Brush;
		Brush.DrawAs = ESlateBrushDrawType::RoundedBox;
		Brush.TintColor = FSlateColor(Fill);
		Brush.OutlineSettings = FSlateBrushOutlineSettings(FVector4(Radius, Radius, Radius, Radius), FSlateColor(Outline), OutlineWidth);
		Brush.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
		return Brush;
	}

	FButtonStyle ButtonStyle(const FLinearColor& Fill)
	{
		FButtonStyle Style;
		const FLinearColor Hover = (Fill * 1.25f).GetClamped();
		const FLinearColor Pressed = Fill * 0.75f;
		Style.SetNormal(RoundedBrush(Fill, 14.f, Ink, 3.f));
		Style.SetHovered(RoundedBrush(FLinearColor(Hover.R, Hover.G, Hover.B, 1.f), 14.f, Gold, 4.f));
		Style.SetPressed(RoundedBrush(FLinearColor(Pressed.R, Pressed.G, Pressed.B, 1.f), 14.f, Gold, 4.f));
		Style.SetDisabled(RoundedBrush(FLinearColor(0.4f, 0.4f, 0.4f, 0.6f), 14.f));
		Style.SetNormalPadding(FMargin(16.f, 8.f));
		Style.SetPressedPadding(FMargin(16.f, 10.f, 16.f, 6.f));
		return Style;
	}

	UTextBlock* Text(UWidgetTree* Tree, const FString& Content, int32 Size, const FLinearColor& Color, bool bShadow)
	{
		UTextBlock* T = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		T->SetText(FText::FromString(Content));
		T->SetFont(Font(Size));
		T->SetColorAndOpacity(FSlateColor(Color));
		if (bShadow)
		{
			T->SetShadowOffset(FVector2D(2.f, 3.f));
			T->SetShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.7f));
		}
		return T;
	}

	UBorder* Panel(UWidgetTree* Tree, const FLinearColor& Fill, float Radius, float Padding)
	{
		UBorder* B = Tree->ConstructWidget<UBorder>(UBorder::StaticClass());
		B->SetBrush(RoundedBrush(Fill, Radius, ParchmentDark, 4.f));
		B->SetPadding(FMargin(Padding));
		return B;
	}
}

UPABButton* UPABButton::Make(UWidgetTree* Tree, const FString& Caption, int32 FontSize, const FLinearColor& Fill, TFunction<void()> OnClick)
{
	UPABButton* Button = Tree->ConstructWidget<UPABButton>(UPABButton::StaticClass());
	Button->SetStyle(PABUI::ButtonStyle(Fill));
	Button->OnClickedNative = MoveTemp(OnClick);
	Button->OnClicked.AddUniqueDynamic(Button, &UPABButton::HandleClicked);
	Button->Label = PABUI::Text(Tree, Caption, FontSize, FLinearColor::White, true);
	Button->Label->SetJustification(ETextJustify::Center);
	Button->SetContent(Button->Label);
	return Button;
}

void UPABButton::HandleClicked()
{
	if (OnClickedNative)
	{
		OnClickedNative();
	}
}
