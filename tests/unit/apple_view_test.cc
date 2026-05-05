#include <QtTest/QtTest>

#include <QApplication>
#include <QCheckBox>
#include <QDialog>
#include <QSignalSpy>
#include <QSpinBox>
#include <QTimer>
#include <QToolButton>

#include "apple/apple_controller.h"
#include "apple/apple_view.h"

namespace typegame {
namespace {

QToolButton *FindButton(QWidget *pWidget, const QString &text)
{
	if (pWidget == nullptr)
	{
		return nullptr;
	}

	const QList<QToolButton *> buttons = pWidget->findChildren<QToolButton *>();
	for (QToolButton *pButton : buttons)
	{
		if (pButton != nullptr && pButton->text() == text)
		{
			return pButton;
		}
	}

	return nullptr;
}

AppleController *FindController(AppleView *pView)
{
	if (pView == nullptr)
	{
		return nullptr;
	}

	return pView->findChild<AppleController *>();
}

void VerifyReferenceDialogButtons(QDialog *pDialog)
{
	QVERIFY(pDialog != nullptr);
	QCOMPARE(pDialog->size(), QSize(454, 314));

	QToolButton *pOkButton = FindButton(pDialog, QStringLiteral("OK"));
	QToolButton *pCancelButton = FindButton(pDialog, QStringLiteral("Cancel"));
	QToolButton *pDefaultButton = FindButton(pDialog, QStringLiteral("Default"));
	QVERIFY(pOkButton != nullptr);
	QVERIFY(pCancelButton != nullptr);
	QVERIFY(pDefaultButton != nullptr);
	QCOMPARE(pOkButton->geometry(), QRect(185, 266, 72, 29));
	QCOMPARE(pCancelButton->geometry(), QRect(276, 266, 72, 29));
	QCOMPARE(pDefaultButton->geometry(), QRect(367, 266, 72, 29));
}

void AcceptSettingsDialog()
{
	QDialog *pDialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
	QVERIFY(pDialog != nullptr);
	VerifyReferenceDialogButtons(pDialog);

	const QList<QSpinBox *> spinBoxes = pDialog->findChildren<QSpinBox *>();
	for (QSpinBox *pSpinBox : spinBoxes)
	{
		if (pSpinBox == nullptr)
		{
			continue;
		}

		if (pSpinBox->minimum() == 1 && pSpinBox->maximum() == 10)
		{
			pSpinBox->setValue(4);
		}
		else if (pSpinBox->minimum() == 1 && pSpinBox->maximum() == 5)
		{
			pSpinBox->setValue(5);
		}
		else if (pSpinBox->minimum() == 10 && pSpinBox->maximum() == 1000)
		{
			pSpinBox->setValue(20);
		}
		else if (pSpinBox->minimum() == 5 && pSpinBox->maximum() == 50)
		{
			pSpinBox->setValue(8);
		}
	}

	QCheckBox *pSoundCheckBox = pDialog->findChild<QCheckBox *>();
	QVERIFY(pSoundCheckBox != nullptr);
	pSoundCheckBox->setChecked(false);
	pDialog->accept();
}

} // namespace

class AppleViewTest : public QObject
{
	Q_OBJECT

private slots:
	void settingsDialogUsesReferenceBackgroundAndAppliesValues();
};

void AppleViewTest::settingsDialogUsesReferenceBackgroundAndAppliesValues()
{
	AppleView view;
	view.resize(800, 600);
	view.show();
	QVERIFY(QTest::qWaitForWindowExposed(&view));

	AppleController *pController = FindController(&view);
	QVERIFY(pController != nullptr);
	QToolButton *pSettingsButton = FindButton(&view, QStringLiteral("Settings"));
	QVERIFY(pSettingsButton != nullptr);

	QTimer::singleShot(0, []()
	{
		AcceptSettingsDialog();
	});
	QTest::mouseClick(pSettingsButton, Qt::LeftButton);
	QCoreApplication::processEvents();

	const AppleSettings settings = pController->model().settings();
	QCOMPARE(settings.level, 4);
	QCOMPARE(settings.maxVisibleApples, 5);
	QCOMPARE(settings.targetSuccessCount, 20);
	QCOMPARE(settings.failureLimit, 8);
	QVERIFY(!settings.soundEnabled);
}

} // namespace typegame

QTEST_MAIN(typegame::AppleViewTest)

#include "apple_view_test.moc"
