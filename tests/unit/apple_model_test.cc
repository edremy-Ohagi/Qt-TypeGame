#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QtTest/QtTest>

#include "apple/apple_letter_deck.h"
#include "apple/apple_model.h"
#include "apple/apple_test_runner.h"

namespace typegame {

class AppleModelTest : public QObject
{
	Q_OBJECT

private slots:
	void normalizesSettings();
	void handlesStateTransitions();
	void rotatesLettersThroughFairDeck();
	void keepsActiveLettersUnique();
	void countsSuccessAndAccuracy();
	void countsFailuresAtSeventyPercentHeight();
	void writesAppleCommandLineResult();
};

void AppleModelTest::normalizesSettings()
{
	AppleSettings settings;
	settings.level = 99;
	settings.maxVisibleApples = 0;
	settings.targetSuccessCount = 0;
	settings.failureLimit = -4;
	settings.soundEnabled = false;

	settings.normalize();

	QCOMPARE(settings.level, 10);
	QCOMPARE(settings.maxVisibleApples, 1);
	QCOMPARE(settings.targetSuccessCount, 20);
	QCOMPARE(settings.failureLimit, 5);
	QVERIFY(!settings.soundEnabled);

	const AppleSettings defaults = AppleSettings::defaults();
	QCOMPARE(defaults.level, 3);
	QCOMPARE(defaults.maxVisibleApples, 3);
	QCOMPARE(defaults.targetSuccessCount, 100);
	QCOMPARE(defaults.failureLimit, 10);
	QVERIFY(defaults.soundEnabled);
}

void AppleModelTest::handlesStateTransitions()
{
	AppleModel model;

	QCOMPARE(model.state(), AppleGameState::Idle);
	model.pause();
	QCOMPARE(model.state(), AppleGameState::Idle);

	model.start();
	QCOMPARE(model.state(), AppleGameState::Playing);
	model.pause();
	QCOMPARE(model.state(), AppleGameState::Paused);
	model.resume();
	QCOMPARE(model.state(), AppleGameState::Playing);
	model.end();
	QCOMPARE(model.state(), AppleGameState::End);

	model.resume();
	QCOMPARE(model.state(), AppleGameState::End);
	model.reset();
	QCOMPARE(model.state(), AppleGameState::Idle);
}

void AppleModelTest::rotatesLettersThroughFairDeck()
{
	AppleLetterDeck deck;
	QVector<QChar> availableLetters;
	for (ushort code = 'A'; code <= 'Z'; ++code)
	{
		availableLetters.append(QChar(code));
	}

	QCOMPARE(deck.takeNext(availableLetters, 0), QChar('A'));
	QCOMPARE(deck.takeNext(availableLetters, 4), QChar('F'));
	QVERIFY(deck.letters().indexOf(QChar('A')) > 20);
	QVERIFY(deck.letters().indexOf(QChar('F')) > 20);

	QVector<QChar> sparseAvailableLetters;
	sparseAvailableLetters.append(QChar('A'));
	QCOMPARE(deck.takeNext(sparseAvailableLetters, 0), QChar('A'));

	QVector<QChar> noAvailableLetters;
	QVERIFY(deck.takeNext(noAvailableLetters, 0).isNull());
}

void AppleModelTest::keepsActiveLettersUnique()
{
	AppleSettings settings;
	settings.maxVisibleApples = 2;
	settings.normalize();

	AppleModel model(settings);
	model.start();

	QVERIFY(model.spawnApple(10.0, 0.0, 30.0, QChar('A')));
	QVERIFY(!model.spawnApple(50.0, 0.0, 30.0, QChar('A')));
	QVERIFY(model.spawnApple(90.0, 0.0, 30.0, QChar('B')));
	QVERIFY(!model.canSpawn());
	QCOMPARE(model.apples().size(), 2);
	QVERIFY(!model.availableLetters().contains(QChar('A')));
	QVERIFY(!model.availableLetters().contains(QChar('B')));
}

void AppleModelTest::countsSuccessAndAccuracy()
{
	AppleSettings settings;
	settings.targetSuccessCount = 20;
	settings.normalize();

	AppleModel model(settings);
	model.start();

	QVERIFY(model.spawnApple(10.0, 0.0, 20.0, QChar('C')));
	QVERIFY(!model.matchLetter(QChar('X')));
	QVERIFY(model.matchLetter(QChar('c')));
	QCOMPARE(model.successCount(), 1);
	QCOMPARE(model.failureCount(), 0);
	QCOMPARE(model.state(), AppleGameState::Playing);

	for (ushort code = 'D'; code <= 'V'; ++code)
	{
		const QChar letter(code);
		QVERIFY(model.spawnApple(10.0, 0.0, 20.0, letter));
		QVERIFY(model.matchLetter(letter));
	}
	QCOMPARE(model.successCount(), 20);
	QCOMPARE(model.state(), AppleGameState::End);
	QCOMPARE(model.accuracy(), 100.0);
}

void AppleModelTest::countsFailuresAtSeventyPercentHeight()
{
	AppleSettings settings;
	settings.failureLimit = 5;
	settings.normalize();

	AppleModel model(settings);
	model.start();

	QCOMPARE(model.failureThreshold(1000), 700.0);
	QVERIFY(model.spawnApple(10.0, 0.0, 700.0, QChar('E')));
	QVERIFY(model.advance(1.0, 1000));
	QCOMPARE(model.failureCount(), 1);
	QCOMPARE(model.successCount(), 0);
	QCOMPARE(model.state(), AppleGameState::Playing);
	QCOMPARE(model.accuracy(), 0.0);
	QCOMPARE(model.apples().size(), 1);
	QCOMPARE(model.apples().first().state, AppleEntityState::Breaking);

	QVERIFY(model.advance(1.0, 1000));
	QVERIFY(model.apples().isEmpty());

	for (ushort code = 'F'; code <= 'H'; ++code)
	{
		const QChar letter(code);
		QVERIFY(model.spawnApple(10.0, 0.0, 700.0, letter));
		QVERIFY(model.advance(1.0, 1000));
		QVERIFY(model.advance(1.0, 1000));
	}
	QVERIFY(model.spawnApple(10.0, 0.0, 700.0, QChar('J')));
	QVERIFY(model.advance(1.0, 1000));
	QCOMPARE(model.failureCount(), 5);
	QCOMPARE(model.state(), AppleGameState::Playing);
	QVERIFY(model.advance(1.0, 1000));
	QCOMPARE(model.state(), AppleGameState::End);
	QVERIFY(model.apples().isEmpty());
}

void AppleModelTest::writesAppleCommandLineResult()
{
	QTemporaryDir temporaryDir;
	QVERIFY(temporaryDir.isValid());

	const QString inputFilePath = temporaryDir.filePath(QStringLiteral("apple_input.json"));
	const QString outputFilePath = temporaryDir.filePath(QStringLiteral("apple_output.json"));
	QFile inputFile(inputFilePath);
	QVERIFY(inputFile.open(QIODevice::WriteOnly | QIODevice::Text));
	inputFile.write(R"({
		"letters": "ABCDEFGHIJKLMNOPQRSTUVWXYZABCDEFGHIJKLMNOPQRSTUVWXYZ",
		"settings": {
			"level": 3,
			"maxVisibleApples": 3,
			"targetSuccessCount": 20,
			"failureLimit": 10,
			"soundEnabled": false
		},
		"testGameDuration": 30,
		"randomSeed": 7,
		"testConfig": {
			"correctRounds": 1,
			"errorRounds": 0,
			"allWrongRounds": 0,
			"errorFrequency": 5,
			"errorToleranceRatioForWithErrors": 0.05
		}
	})");
	inputFile.close();

	AppleTestRunner runner;
	QCOMPARE(runner.run(inputFilePath, outputFilePath), 0);

	QFile outputFile(outputFilePath);
	QVERIFY(outputFile.open(QIODevice::ReadOnly | QIODevice::Text));
	const QJsonDocument document = QJsonDocument::fromJson(outputFile.readAll());
	QVERIFY(document.isObject());
	const QJsonObject result = document.object();
	QVERIFY(result.value(QStringLiteral("allPassed")).toBool());
	QCOMPARE(result.value(QStringLiteral("gameName")).toString(), QStringLiteral("Apple"));
	QCOMPARE(result.value(QStringLiteral("rounds")).toArray().size(), 1);
}

} // namespace typegame

QTEST_MAIN(typegame::AppleModelTest)

#include "apple_model_test.moc"
