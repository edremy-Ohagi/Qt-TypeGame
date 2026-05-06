/* -------------------------------------------------------------------------
//    文件名      ：    settings_dialog_helpers.h
//    创建者      ：    edremy <1104615494@qq.com>
//    创建时间    ：    2026-05-06
//    功能描述    ：    设置弹窗通用布局控件工具
// -------------------------------------------------------------------------*/

#ifndef __TYPEGAME_SETTINGS_DIALOG_HELPERS_H__
#define __TYPEGAME_SETTINGS_DIALOG_HELPERS_H__

#include <QMessageBox>
#include <QSize>
#include <QString>

#include "common/ui/state_strip_button.h"

class QSlider;
class QSpinBox;
class QWidget;

namespace typegame {

struct SettingsDialogButtons
{
	StateStripButton *pOkButton = nullptr;
	StateStripButton *pCancelButton = nullptr;
	StateStripButton *pDefaultButton = nullptr;
};

class SettingsDialogHelpers
{
public:
	SettingsDialogHelpers() = delete;

	static QSize referenceDialogSize();
	static void initSlider(QSlider *pSlider);
	static void initSpinBox(QSpinBox *pSpinBox);
	static void createSliderSpinBoxRow(QWidget *pParent, const QString &labelText, int y, QSlider *pSlider,
		QSpinBox *pSpinBox);
	static SettingsDialogButtons createStandardButtons(QWidget *pParent, const QString &okToolTip,
		const QString &cancelToolTip, const QString &defaultToolTip);

	template <typename SettingsType, typename StorePendingFunction, typename ApplyPendingFunction,
		typename StartWithPendingFunction, typename ResumeFunction>
	static void handleAcceptedSettings(QWidget *pParent, const SettingsType &newSettings,
		const SettingsType &dialogSettings, bool hasActiveRound, bool shouldResumeAfterDialog,
		const QString &restartTitle, const QString &restartPrompt, StorePendingFunction storePending,
		ApplyPendingFunction applyPending, StartWithPendingFunction startWithPending, ResumeFunction resumeGame)
	{
		if (newSettings == dialogSettings)
		{
			if (shouldResumeAfterDialog)
			{
				resumeGame();
			}
			return;
		}

		if (!hasActiveRound)
		{
			storePending(newSettings);
			applyPending();
			return;
		}

		const QMessageBox::StandardButton reply = QMessageBox::question(pParent, restartTitle, restartPrompt,
			QMessageBox::Yes | QMessageBox::Cancel, QMessageBox::Yes);
		storePending(newSettings);
		if (reply == QMessageBox::Yes)
		{
			startWithPending();
		}
		else if (shouldResumeAfterDialog)
		{
			resumeGame();
		}
	}
};

} // namespace typegame

#endif // __TYPEGAME_SETTINGS_DIALOG_HELPERS_H__
