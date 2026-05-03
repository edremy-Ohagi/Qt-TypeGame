#include <QtTest/QtTest>

#include "space/space_model.h"

namespace typegame {
namespace {

bool NearlyEqual(double left, double right, double epsilon = 0.001)
{
	return qAbs(left - right) <= epsilon;
}

} // namespace

class SpaceModelTest : public QObject
{
	Q_OBJECT

private slots:
	void normalizesSettings();
	void handlesStateTransitions();
	void keepsEnemyLettersUnique();
	void movesAircraftAroundCenterLine();
	void movesMeteorUniformlyDownward();
	void movesPlayerShipAndReversesAtBounds();
	void updatesUpgradeCountdownAndDifficulty();
	void appliesLifeDamageWhenEnemyEscapes();
};

void SpaceModelTest::normalizesSettings()
{
	SpaceSettings settings;
	settings.maxVisibleEnemies = 99;
	settings.speedLevel = 0;
	settings.upgradeIntervalSeconds = 1;
	settings.rewardEnabled = false;

	settings.normalize();

	QCOMPARE(settings.maxVisibleEnemies, 10);
	QCOMPARE(settings.speedLevel, 1);
	QCOMPARE(settings.upgradeIntervalSeconds, 5);
	QVERIFY(!settings.rewardEnabled);

	const SpaceSettings defaults = SpaceSettings::defaults();
	QCOMPARE(defaults.maxVisibleEnemies, 3);
	QCOMPARE(defaults.speedLevel, 3);
	QCOMPARE(defaults.upgradeIntervalSeconds, 30);
	QVERIFY(defaults.rewardEnabled);
}

void SpaceModelTest::handlesStateTransitions()
{
	SpaceModel model;

	QCOMPARE(model.state(), SpaceGameState::Initial);
	model.pause();
	QCOMPARE(model.state(), SpaceGameState::Initial);

	model.start();
	QCOMPARE(model.state(), SpaceGameState::Playing);
	model.pause();
	QCOMPARE(model.state(), SpaceGameState::Paused);
	model.resume();
	QCOMPARE(model.state(), SpaceGameState::Playing);
	model.end();
	QCOMPARE(model.state(), SpaceGameState::End);

	model.resume();
	QCOMPARE(model.state(), SpaceGameState::End);
	model.reset(800, 600);
	QCOMPARE(model.state(), SpaceGameState::Initial);
}

void SpaceModelTest::keepsEnemyLettersUnique()
{
	SpaceSettings settings;
	settings.maxVisibleEnemies = 2;
	settings.normalize();

	SpaceModel model(settings);
	model.start();

	QVERIFY(model.spawnEnemy(SpaceEnemyType::Aircraft, 20.0, 0.0, 60.0, 40.0, 40.0, 20.0, 80.0, 100.0, QChar('A')));
	QVERIFY(!model.spawnEnemy(SpaceEnemyType::Meteor, 100.0, 0.0, 64.0, 64.0, 30.0, 0.0, 0.0, 0.0, QChar('a')));
	QVERIFY(model.spawnEnemy(SpaceEnemyType::Meteor, 100.0, 0.0, 64.0, 64.0, 30.0, 0.0, 0.0, 0.0, QChar('B')));
	QVERIFY(!model.canSpawnEnemy());
	QCOMPARE(model.enemies().size(), 2);
	QVERIFY(!model.availableLetters().contains(QChar('A')));
	QVERIFY(!model.availableLetters().contains(QChar('B')));
}

void SpaceModelTest::movesAircraftAroundCenterLine()
{
	SpaceModel model;
	model.start();

	QVERIFY(model.spawnEnemy(SpaceEnemyType::Aircraft, 372.0, 0.0, 60.0, 40.0, 50.0, 100.0, 130.0, 200.0,
		QChar('C')));
	QVERIFY(model.advance(0.10, 800, 600));

	const SpaceEnemy enemy = model.enemies().first();
	QVERIFY(enemy.x > 372.0);
	QVERIFY(enemy.vx < 100.0);
	QVERIFY(NearlyEqual(enemy.y, 5.0));
}

void SpaceModelTest::movesMeteorUniformlyDownward()
{
	SpaceModel model;
	model.start();

	QVERIFY(model.spawnEnemy(SpaceEnemyType::Meteor, 120.0, -64.0, 64.0, 64.0, 30.0, 0.0, 0.0, 0.0, QChar('M')));
	QVERIFY(model.advance(2.0, 800, 600));

	const SpaceEnemy enemy = model.enemies().first();
	QVERIFY(NearlyEqual(enemy.x, 120.0));
	QVERIFY(NearlyEqual(enemy.y, -4.0));
	QVERIFY(NearlyEqual(enemy.vx, 0.0));
}

void SpaceModelTest::movesPlayerShipAndReversesAtBounds()
{
	SpaceModel model;
	model.start();

	const double startX = model.playerShip().x;
	QVERIFY(model.advance(1.0, 800, 600));
	QVERIFY(model.playerShip().x > startX);
	QVERIFY(NearlyEqual(model.playerShip().y, 514.0));

	QVERIFY(model.advance(10.0, 800, 600));
	QVERIFY(model.playerShip().x + model.playerShip().width <= 800.0);
	QVERIFY(model.playerShip().vx < 0.0);
}

void SpaceModelTest::updatesUpgradeCountdownAndDifficulty()
{
	SpaceSettings settings;
	settings.upgradeIntervalSeconds = 5;
	settings.normalize();

	SpaceModel model(settings);
	model.start();

	QCOMPARE(model.difficultyLevel(), 1);
	QCOMPARE(model.currentSpeedLevel(), 3);
	QVERIFY(model.advance(5.1, 800, 600));
	QCOMPARE(model.difficultyLevel(), 2);
	QCOMPARE(model.currentSpeedLevel(), 4);
	QVERIFY(model.upgradeCountdownSeconds() > 0.0);
	QVERIFY(model.upgradeCountdownSeconds() <= 5.0);
}

void SpaceModelTest::appliesLifeDamageWhenEnemyEscapes()
{
	SpaceModel model;
	model.start();

	QVERIFY(model.spawnEnemy(SpaceEnemyType::Meteor, 120.0, 665.0, 64.0, 64.0, 30.0, 0.0, 0.0, 0.0, QChar('Z')));
	QVERIFY(model.advance(0.1, 800, 600));

	QCOMPARE(model.life(), 17);
	QVERIFY(model.enemies().isEmpty());
	QCOMPARE(model.state(), SpaceGameState::Playing);
}

} // namespace typegame

QTEST_MAIN(typegame::SpaceModelTest)

#include "space_model_test.moc"
