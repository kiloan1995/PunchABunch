// Copyright Punch A Bunch.
#include "UI/PABDialogWidget.h"

#include "Components/TextBlock.h"
#include "UI/PABWidgets.h"

void UPABDialogWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	OkButton->OnClickedNative.AddWeakLambda(this, [this]()
	{
		if (OnConfirmed) { OnConfirmed(); }
	});
}

void UPABDialogWidget::SetContent(const FText& Title, const FText& Message)
{
	TitleText->SetText(Title);
	MessageText->SetText(Message);
}
