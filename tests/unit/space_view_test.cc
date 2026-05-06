#include <QtTest/QtTest>

#include <QAbstractButton>
#include <QApplication>
#include <QComboBox>
#include <QCoreApplication>
#include <QDialog>
#include <QMessageBox>
#include <QSignalSpy>
#include <QSpinBox>
#include <QSlider>
#include <QTimer>
#include <QToolButton>

#include "common/audio/audio_service.h"
#include "common/ui/sprite_slider.h"
#include "space/space_controller.h"
#include "space/space_view.h"

namespace typegame {
namespace {

QToolButton *FindMenuButton(QWidget *pWidget, const QString &text)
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

SpaceController *FindController(SpaceView *pView)
{
	if (pView == nullptr)
	{
		return nullptr;
	}

	return pView->findChild<SpaceController *>();
}

void VerifyReferenceSettingsDialogGeometry(QDialog *pDialog)
{
	QVERIFY(pDialog != nullptr);
	QCOMPARE(pDialog->size(), QSize(454, 314));

	QToolButton *pOkButton = FindMenuButton(pDialog, QStringLiteral("OK"));
	QToolButton *pCancelButton = FindMenuButton(pDialog, QStringLiteral("Cancel"));
	QToolButton *pDefaultButton = FindMenuButton(pDialog, QStringLiteral("Default"));
	QVERIFY(pOkButton != nullptr);
	QVERIFY(pCancelButton != nullptr);
	QVERIFY(pDefaultButton != nullptr);
	QCOMPARE(pOkButton->geometry(), QRect(185, 266, 72, 29));
	QCOMPARE(pCancelButton->geometry(), QRect(276, 266, 72, 29));
	QCOMPARE(pDefaultButton->geometry(), QRect(367, 266, 72, 29));
}

void VerifySettingsControlsStayInside(QDialog *pDialog)
{
	QVERIFY(pDialog != nullptr);
	const QRect dialogRect = pDialog->rect();
	const QList<QWidget *> directChildren = pDialog->findChildren<QWidget *>(QString(), Qt::FindDirectChildrenOnly);
	for (QWidget *pChild : directChildren)
	{
		if (pChild == nullptr || pChild->isWindow())
		{
			continue;
		}
		QVERIFY2(dialogRect.contains(pChild->geometry()),
			qPrintable(QStringLiteral("%1 geometry %2 overflows dialog")
				.arg(QString::fromLatin1(pChild->metaObject()->className()))
				.arg(QStringLiteral("%1,%2 %3x%4")
					.arg(pChild->geometry().x())
					.arg(pChild->geometry().y())
					.arg(pChild->geometry().width())
					.arg(pChild->geometry().height()))));
	}

	const QList<QSpinBox *> spinBoxes = pDialog->findChildren<QSpinBox *>();
	QCOMPARE(spinBoxes.size(), 3);
	for (QSpinBox *pSpinBox : spinBoxes)
	{
		QVERIFY(pSpinBox != nullptr);
		QVERIFY(pSpinBox->width() >= 58);
		QVERIFY(pSpinBox->geometry().right() <= dialogRect.right() - 10);
	}

	const QList<QSlider *> sliders = pDialog->findChildren<QSlider *>();
	QCOMPARE(sliders.size(), 3);
	for (QSlider *pSlider : sliders)
	{
		QVERIFY(dynamic_cast<SpriteSlider *>(pSlider) != nullptr);
		QVERIFY(!pSlider->styleSheet().contains(QStringLiteral("slider_slider.png")));
	}
}

void AcceptSettingsDialogWithNumericValues(int numericValue, int intervalSeconds, QMessageBox::StandardButton answer)
{
	QDialog *pDialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
	if (pDialog == nullptr)
	{
		return;
	}
	VerifyReferenceSettingsDialogGeometry(pDialog);
	VerifySettingsControlsStayInside(pDialog);

	const QList<QSpinBox *> spinBoxes = pDialog->findChildren<QSpinBox *>();
	for (QSpinBox *pSpinBox : spinBoxes)
	{
		if (pSpinBox == nullptr)
		{
			continue;
		}

		if (pSpinBox->minimum() == 1 && pSpinBox->maximum() == 10)
		{
			pSpinBox->setValue(numericValue);
		}
		else if (pSpinBox->minimum() == 5 && pSpinBox->maximum() == 120)
		{
			pSpinBox->setValue(intervalSeconds);
		}
	}

	QTimer::singleShot(0, [answer]()
	{
		QMessageBox *pMessageBox = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
		if (pMessageBox == nullptr)
		{
			return;
		}

		QAbstractButton *pButton = pMessageBox->button(answer);
		if (pButton != nullptr)
		{
			QTest::mouseClick(pButton, Qt::LeftButton);
		}
	});
	pDialog->accept();
}

void AcceptSettingsDialogWithRewardDomain(const QString &domain)
{
	QDialog *pDialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
	if (pDialog == nullptr)
	{
		return;
	}
	VerifyReferenceSettingsDialogGeometry(pDialog);
	VerifySettingsControlsStayInside(pDialog);

	QComboBox *pComboBox = pDialog->findChild<QComboBox *>();
	QVERIFY(pComboBox != nullptr);
	const int domainIndex = pComboBox->findData(domain);
	QVERIFY(domainIndex >= 0);
	pComboBox->setCurrentIndex(domainIndex);
	pDialog->accept();
}

} // namespace

class SpaceViewTest : public QObject
{
	Q_OBJECT

private slots:
	void escapeRoutesThroughPauseMenu();
	void aircraftSpawnStartsNearSideBands();
	void highScoreButtonShowsBoardAndReturns();
	void pausedSettingsCancelApplyNextGame();
	void pausedSettingsYesRestartsImmediately();
	void settingsDialogAppliesRewardDomain();
	void gameOverKeyReturnsToTitle();
};

void SpaceViewTest::escapeRoutesThroughPauseMenu()
{
	SpaceView view;
	view.resize(800, 600);
	view.show();
	QVERIFY(QTest::qWaitForWindowExposed(&view));

	SpaceController *pController = FindController(&view);
	QVERIFY(pController != nullptr);
	AudioService *pAudioBeforeStart = view.findChild<AudioService *>();

	QToolButton *pStartButton = FindMenuButton(&view, QStringLiteral("Start Game"));
	QToolButton *pReturnButton = FindMenuButton(&view, QStringLiteral("Return"));
	QToolButton *pExitButton = FindMenuButton(&view, QStringLiteral("Exit"));
	QVERIFY(pStartButton != nullptr);
	QVERIFY(pReturnButton != nullptr);
	QVERIFY(pExitButton != nullptr);

	QSignalSpy exitSpy(&view, &SpaceView::exitRequested);
	QVERIFY(exitSpy.isValid());
	QVERIFY(pStartButton->isVisible());
	QVERIFY(!pReturnButton->isVisible());

	QTest::mouseClick(pStartButton, Qt::LeftButton);
	QCoreApplication::processEvents();
	QCOMPARE(pController->model().state(), SpaceGameState::Playing);
	QVERIFY(!pStartButton->isVisible());
	QVERIFY(!pReturnButton->isVisible());
	if (pAudioBeforeStart == nullptr)
	{
		QVERIFY(view.findChild<AudioService *>() == nullptr);
		QTest::qWait(500);
		QVERIFY(view.findChild<AudioService *>() == nullptr);
	}

	QTest::keyClick(&view, Qt::Key_Escape);
	QCoreApplication::processEvents();
	QCOMPARE(pController->model().state(), SpaceGameState::Paused);
	QVERIFY(pReturnButton->isVisible());
	QVERIFY(pExitButton->isVisible());

	QTest::mouseClick(pReturnButton, Qt::LeftButton);
	QCoreApplication::processEvents();
	QCOMPARE(pController->model().state(), SpaceGameState::Playing);
	QVERIFY(!pReturnButton->isVisible());

	QTest::keyClick(&view, Qt::Key_Escape);
	QCoreApplication::processEvents();
	QCOMPARE(pController->model().state(), SpaceGameState::Paused);

	QTest::mouseClick(pExitButton, Qt::LeftButton);
	QCoreApplication::processEvents();
	QCOMPARE(pController->model().state(), SpaceGameState::Initial);
	QVERIFY(pStartButton->isVisible());
	QVERIFY(!pReturnButton->isVisible());
	QCOMPARE(exitSpy.count(), 0);

	QTest::keyClick(&view, Qt::Key_Escape);
	QCoreApplication::processEvents();
	QCOMPARE(exitSpy.count(), 1);
}

void SpaceViewTest::aircraftSpawnStartsNearSideBands()
{
	SpaceView view;
	view.resize(800, 600);
	view.show();
	QVERIFY(QTest::qWaitForWindowExposed(&view));

	SpaceController *pController = FindController(&view);
	QVERIFY(pController != nullptr);

	QToolButton *pStartButton = FindMenuButton(&view, QStringLiteral("Start Game"));
	QVERIFY(pStartButton != nullptr);
	QTest::mouseClick(pStartButton, Qt::LeftButton);
	QCoreApplication::processEvents();

	int checkedAircraftCount = 0;
	for (const SpaceEnemy &enemy : pController->model().enemies())
	{
		if (enemy.type != SpaceEnemyType::Aircraft)
		{
			continue;
		}

		const double centerOffset = qAbs(enemy.x + enemy.width / 2.0 - 400.0);
		QVERIFY(centerOffset >= 150.0);
		++checkedAircraftCount;
	}

	QVERIFY(checkedAircraftCount >= 1);
}

void SpaceViewTest::highScoreButtonShowsBoardAndReturns()
{
	SpaceView view;
	view.resize(800, 600);
	view.show();
	QVERIFY(QTest::qWaitForWindowExposed(&view));

	QToolButton *pStartButton = FindMenuButton(&view, QStringLiteral("Start Game"));
	QToolButton *pReturnButton = FindMenuButton(&view, QStringLiteral("Return"));
	QToolButton *pHighScoreButton = FindMenuButton(&view, QStringLiteral("High Score"));
	QVERIFY(pStartButton != nullptr);
	QVERIFY(pReturnButton != nullptr);
	QVERIFY(pHighScoreButton != nullptr);

	QVERIFY(pStartButton->isVisible());
	QVERIFY(!pReturnButton->isVisible());
	QTest::mouseClick(pHighScoreButton, Qt::LeftButton);
	QCoreApplication::processEvents();

	QVERIFY(!pStartButton->isVisible());
	QVERIFY(pReturnButton->isVisible());
	QVERIFY(!pHighScoreButton->isVisible());

	QTest::mouseClick(pReturnButton, Qt::LeftButton);
	QCoreApplication::processEvents();
	QVERIFY(pStartButton->isVisible());
	QVERIFY(!pReturnButton->isVisible());
	QVERIFY(pHighScoreButton->isVisible());
}

void SpaceViewTest::pausedSettingsCancelApplyNextGame()
{
	SpaceView view;
	view.resize(800, 600);
	view.show();
	QVERIFY(QTest::qWaitForWindowExposed(&view));

	SpaceController *pController = FindController(&view);
	QVERIFY(pController != nullptr);

	QToolButton *pStartButton = FindMenuButton(&view, QStringLiteral("Start Game"));
	QToolButton *pOptionButton = FindMenuButton(&view, QStringLiteral("Option"));
	QToolButton *pExitButton = FindMenuButton(&view, QStringLiteral("Exit"));
	QVERIFY(pStartButton != nullptr);
	QVERIFY(pOptionButton != nullptr);
	QVERIFY(pExitButton != nullptr);

	QTest::mouseClick(pStartButton, Qt::LeftButton);
	QCoreApplication::processEvents();
	QCOMPARE(pController->model().state(), SpaceGameState::Playing);
	QTest::keyClick(&view, Qt::Key_Escape);
	QCoreApplication::processEvents();
	QCOMPARE(pController->model().state(), SpaceGameState::Paused);

	QTimer::singleShot(0, []()
	{
		AcceptSettingsDialogWithNumericValues(5, 40, QMessageBox::Cancel);
	});
	QTest::mouseClick(pOptionButton, Qt::LeftButton);
	QCoreApplication::processEvents();

	QCOMPARE(pController->model().state(), SpaceGameState::Paused);
	QCOMPARE(pController->model().settings().maxVisibleEnemies, 3);
	QCOMPARE(pController->model().settings().speedLevel, 3);
	QCOMPARE(pController->model().settings().upgradeIntervalSeconds, 30);

	QTest::mouseClick(pExitButton, Qt::LeftButton);
	QCoreApplication::processEvents();
	QCOMPARE(pController->model().state(), SpaceGameState::Initial);
	QCOMPARE(pController->model().settings().maxVisibleEnemies, 3);

	QTest::mouseClick(pStartButton, Qt::LeftButton);
	QCoreApplication::processEvents();
	QCOMPARE(pController->model().state(), SpaceGameState::Playing);
	QCOMPARE(pController->model().settings().maxVisibleEnemies, 5);
	QCOMPARE(pController->model().settings().speedLevel, 5);
	QCOMPARE(pController->model().settings().upgradeIntervalSeconds, 40);
}

void SpaceViewTest::pausedSettingsYesRestartsImmediately()
{
	SpaceView view;
	view.resize(800, 600);
	view.show();
	QVERIFY(QTest::qWaitForWindowExposed(&view));

	SpaceController *pController = FindController(&view);
	QVERIFY(pController != nullptr);

	QToolButton *pStartButton = FindMenuButton(&view, QStringLiteral("Start Game"));
	QToolButton *pOptionButton = FindMenuButton(&view, QStringLiteral("Option"));
	QVERIFY(pStartButton != nullptr);
	QVERIFY(pOptionButton != nullptr);

	QTest::mouseClick(pStartButton, Qt::LeftButton);
	QCoreApplication::processEvents();
	QCOMPARE(pController->model().state(), SpaceGameState::Playing);
	const QChar wrongLetter = pController->model().availableLetters().first();
	pController->handleKey(wrongLetter);
	QCOMPARE(pController->model().score(), -5);
	QTest::keyClick(&view, Qt::Key_Escape);
	QCoreApplication::processEvents();
	QCOMPARE(pController->model().state(), SpaceGameState::Paused);

	QTimer::singleShot(0, []()
	{
		AcceptSettingsDialogWithNumericValues(6, 45, QMessageBox::Yes);
	});
	QTest::mouseClick(pOptionButton, Qt::LeftButton);
	QCoreApplication::processEvents();

	QCOMPARE(pController->model().state(), SpaceGameState::Playing);
	QCOMPARE(pController->model().settings().maxVisibleEnemies, 6);
	QCOMPARE(pController->model().settings().speedLevel, 6);
	QCOMPARE(pController->model().settings().upgradeIntervalSeconds, 45);
	QCOMPARE(pController->model().score(), 0);
}

void SpaceViewTest::settingsDialogAppliesRewardDomain()
{
	SpaceView view;
	view.resize(800, 600);
	view.show();
	QVERIFY(QTest::qWaitForWindowExposed(&view));

	SpaceController *pController = FindController(&view);
	QVERIFY(pController != nullptr);
	QToolButton *pOptionButton = FindMenuButton(&view, QStringLiteral("Option"));
	QVERIFY(pOptionButton != nullptr);

	QCOMPARE(pController->model().settings().rewardDomain, QStringLiteral("random"));
	QTimer::singleShot(0, []()
	{
		AcceptSettingsDialogWithRewardDomain(QStringLiteral("medicine"));
	});
	QTest::mouseClick(pOptionButton, Qt::LeftButton);
	QCoreApplication::processEvents();

	QCOMPARE(pController->model().settings().rewardDomain, QStringLiteral("medicine"));
}

void SpaceViewTest::gameOverKeyReturnsToTitle()
{
	SpaceView view;
	view.resize(800, 600);
	view.show();
	QVERIFY(QTest::qWaitForWindowExposed(&view));

	SpaceController *pController = FindController(&view);
	QVERIFY(pController != nullptr);
	QSignalSpy exitSpy(&view, &SpaceView::exitRequested);
	QVERIFY(exitSpy.isValid());

	pController->startGame();
	pController->endGame();
	QCoreApplication::processEvents();
	QCOMPARE(pController->model().state(), SpaceGameState::End);

	QTest::keyClick(&view, Qt::Key_G);
	QCoreApplication::processEvents();
	QCOMPARE(pController->model().state(), SpaceGameState::Initial);
	QCOMPARE(exitSpy.count(), 0);
}

} // namespace typegame

QTEST_MAIN(typegame::SpaceViewTest)

#include "space_view_test.moc"
