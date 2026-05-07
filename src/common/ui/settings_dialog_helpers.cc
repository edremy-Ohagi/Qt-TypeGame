#include "common/ui/settings_dialog_helpers.h"

#include <QAbstractSpinBox>
#include <QLabel>
#include <QSlider>
#include <QSpinBox>
#include <QWidget>

namespace typegame {
namespace {

const QSize gs_referenceDialogSize(454, 314);
constexpr int gs_labelX = 70;
constexpr int gs_labelWidth = 152;
constexpr int gs_controlHeight = 24;
constexpr int gs_sliderX = 230;
constexpr int gs_sliderWidth = 146;
constexpr int gs_spinBoxX = 382;
constexpr int gs_spinBoxWidth = 58;
constexpr int gs_spinBoxHeight = 22;
constexpr int gs_okButtonX = 185;
constexpr int gs_cancelButtonX = 276;
constexpr int gs_defaultButtonX = 367;
constexpr int gs_buttonY = 266;

} // namespace

QSize SettingsDialogHelpers::referenceDialogSize()
{
	return gs_referenceDialogSize;
}

void SettingsDialogHelpers::initSlider(QSlider *pSlider)
{
	if (pSlider == nullptr)
	{
		return;
	}

	pSlider->setFixedHeight(gs_controlHeight);
	pSlider->setStyleSheet(QString());
}

void SettingsDialogHelpers::initSpinBox(QSpinBox *pSpinBox)
{
	if (pSpinBox == nullptr)
	{
		return;
	}

	pSpinBox->setButtonSymbols(QAbstractSpinBox::NoButtons);
	pSpinBox->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
	pSpinBox->setFixedSize(gs_spinBoxWidth, gs_spinBoxHeight);
}

void SettingsDialogHelpers::createSliderSpinBoxRow(QWidget *pParent, const QString &labelText, int y, QSlider *pSlider,
	QSpinBox *pSpinBox)
{
	if (pParent == nullptr || pSlider == nullptr || pSpinBox == nullptr)
	{
		return;
	}

	QLabel *pLabel = new QLabel(labelText, pParent);
	pLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
	pLabel->setGeometry(gs_labelX, y, gs_labelWidth, gs_controlHeight);
	pSlider->setGeometry(gs_sliderX, y, gs_sliderWidth, gs_controlHeight);
	pSpinBox->setGeometry(gs_spinBoxX, y + 1, gs_spinBoxWidth, gs_spinBoxHeight);
}

SettingsDialogButtons SettingsDialogHelpers::createStandardButtons(QWidget *pParent, const QString &okToolTip,
	const QString &cancelToolTip, const QString &defaultToolTip)
{
	SettingsDialogButtons buttons;
	buttons.pOkButton = new StateStripButton(ResourceId::CommonOk, okToolTip, pParent);
	buttons.pCancelButton = new StateStripButton(ResourceId::CommonCancel, cancelToolTip, pParent);
	buttons.pDefaultButton = new StateStripButton(ResourceId::CommonDefault, defaultToolTip, pParent);

	buttons.pOkButton->setFixedSize(buttons.pOkButton->naturalSize());
	buttons.pCancelButton->setFixedSize(buttons.pCancelButton->naturalSize());
	buttons.pDefaultButton->setFixedSize(buttons.pDefaultButton->naturalSize());
	buttons.pOkButton->move(gs_okButtonX, gs_buttonY);
	buttons.pCancelButton->move(gs_cancelButtonX, gs_buttonY);
	buttons.pDefaultButton->move(gs_defaultButtonX, gs_buttonY);
	return buttons;
}

} // namespace typegame
