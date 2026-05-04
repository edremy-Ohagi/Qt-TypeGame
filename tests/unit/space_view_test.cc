#include <QtTest/QtTest>

#include <QCoreApplication>
#include <QSignalSpy>
#include <QToolButton>

#include "space/space_controller.h"
#include "space/space_view.h"

namespace typegame {
namespace {

QToolButton *FindMenuButton(SpaceView *pView, const QString &text)
{
	if (pView == nullptr)
	{
		return nullptr;
	}

	const QList<QToolButton *> buttons = pView->findChildren<QToolButton *>();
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

} // namespace

class SpaceViewTest : public QObject
{
	Q_OBJECT

private slots:
	void escapeRoutesThroughPauseMenu();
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
