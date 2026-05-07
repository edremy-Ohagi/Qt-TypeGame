#include <QByteArray>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QProcess>
#include <QTemporaryDir>
#include <QtTest/QtTest>

#include "apple/apple_model.h"
#include "apple/apple_test_runner.h"
#include "common/core/letter_deck.h"

namespace typegame {
namespace {

bool WriteTextFile(const QString &filePath, const QByteArray &content)
{
	QFile file(filePath);
	if (!file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate))
	{
		return false;
	}

	return file.write(content) == content.size();
}

QJsonObject ReadJsonObject(const QString &filePath)
{
	QFile file(filePath);
	if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
	{
		return QJsonObject();
	}

	return QJsonDocument::fromJson(file.readAll()).object();
}

QString TypegameExecutableName()
{
#if defined(Q_OS_WIN)
	return QStringLiteral("typegame.exe");
#else
	return QStringLiteral("typegame");
#endif
}

} // namespace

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
	void commandLineDispatchesAppleTestMode();
	void rejectsInvalidAppleCommandLineJson();
	void rejectsMissingAppleLetters();
	void replaysScriptedAppleInputs();
	void reportsOutputWriteFailure();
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
	QCOMPARE(settings.targetSuccessCount, 10);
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
	LetterDeck deck;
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
	QVERIFY(!model.spawnApple(50.0, 0.0, 30.0, QChar(0x4F60)));
	QVERIFY(model.spawnApple(90.0, 0.0, 30.0, QChar('B')));
	QVERIFY(!model.canSpawn());
	QCOMPARE(model.apples().size(), 2);
	QVERIFY(!model.availableLetters().contains(QChar('A')));
	QVERIFY(!model.availableLetters().contains(QChar('B')));
}

void AppleModelTest::countsSuccessAndAccuracy()
{
	AppleSettings settings;
	settings.targetSuccessCount = 10;
	settings.normalize();

	AppleModel model(settings);
	model.start();

	QVERIFY(model.spawnApple(10.0, 0.0, 20.0, QChar('C')));
	QVERIFY(!model.matchLetter(QChar('X')));
	QVERIFY(model.matchLetter(QChar('c')));
	QCOMPARE(model.successCount(), 1);
	QCOMPARE(model.failureCount(), 0);
	QCOMPARE(model.totalInputCount(), 2);
	QVERIFY(qAbs(model.accuracy() - 50.0) < 0.001);
	QCOMPARE(model.state(), AppleGameState::Playing);

	QVERIFY(model.spawnApple(20.0, 0.0, 700.0, QChar('D')));
	QVERIFY(model.advance(1.0, 1000));
	QVERIFY(model.spawnApple(30.0, 0.0, 700.0, QChar('E')));
	QVERIFY(model.advance(1.0, 1000));
	QCOMPARE(model.failureCount(), 2);
	QCOMPARE(model.totalInputCount(), 2);
	QVERIFY(qAbs(model.accuracy() - 50.0) < 0.001);

	for (ushort code = 'G'; code <= 'O'; ++code)
	{
		const QChar letter(code);
		QVERIFY(model.spawnApple(10.0, 0.0, 20.0, letter));
		QVERIFY(model.matchLetter(letter));
	}
	QCOMPARE(model.successCount(), 10);
	QCOMPARE(model.totalInputCount(), 11);
	QCOMPARE(model.state(), AppleGameState::End);
	QVERIFY(qAbs(model.accuracy() - (10.0 / 11.0 * 100.0)) < 0.001);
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
	QCOMPARE(model.totalInputCount(), 0);
	QCOMPARE(model.state(), AppleGameState::Playing);
	QCOMPARE(model.accuracy(), 0.0);
	QCOMPARE(model.apples().size(), 1);
	QCOMPARE(model.apples().first().state, AppleEntityState::Breaking);
	QVERIFY(!model.availableLetters().contains(QChar('E')));
	QVERIFY(!model.spawnApple(50.0, 0.0, 20.0, QChar('E')));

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
	QVERIFY(WriteTextFile(inputFilePath, R"({
		"letters": "ABCDEFGHIJKLMNOPQRSTUVWXYZABCDEFGHIJKLMNOPQRSTUVWXYZ",
		"settings": {
			"level": 3,
			"maxVisibleApples": 3,
			"targetSuccessCount": 10,
			"failureLimit": 10,
			"soundEnabled": false
		},
		"testGameDuration": 30,
		"randomSeed": 7,
		"testConfig": {
			"correctRounds": 1,
			"errorRounds": 1,
			"allWrongRounds": 1,
			"errorFrequency": 5,
			"errorToleranceRatioForWithErrors": 0.05
		}
	})"));

	AppleTestRunner runner;
	QCOMPARE(runner.run(inputFilePath, outputFilePath), 0);

	const QJsonObject result = ReadJsonObject(outputFilePath);
	QVERIFY(!result.isEmpty());
	QVERIFY(result.value(QStringLiteral("allPassed")).toBool());
	QCOMPARE(result.value(QStringLiteral("gameName")).toString(), QStringLiteral("Apple"));
	QCOMPARE(result.value(QStringLiteral("rounds")).toArray().size(), 3);

	const QJsonObject modeStats = result.value(QStringLiteral("modeStats")).toObject();
	QCOMPARE(modeStats.value(QStringLiteral("AllCorrect")).toString(), QStringLiteral("1/1"));
	QCOMPARE(modeStats.value(QStringLiteral("WithErrors")).toString(), QStringLiteral("1/1"));
	QCOMPARE(modeStats.value(QStringLiteral("AllWrong")).toString(), QStringLiteral("1/1"));
}

void AppleModelTest::commandLineDispatchesAppleTestMode()
{
	QTemporaryDir temporaryDir;
	QVERIFY(temporaryDir.isValid());

	const QString inputFilePath = temporaryDir.filePath(QStringLiteral("apple_cli_input.json"));
	const QString outputFilePath = temporaryDir.filePath(QStringLiteral("apple_cli_output.json"));
	QVERIFY(WriteTextFile(inputFilePath, R"({
		"letters": "ABCDEFGHIJKLMNOPQRSTUVWXYZABCDEFGHIJKLMNOPQRSTUVWXYZ",
		"settings": {
			"level": 3,
			"maxVisibleApples": 3,
			"targetSuccessCount": 10,
			"failureLimit": 10,
			"soundEnabled": false
		},
		"testGameDuration": 30,
		"randomSeed": 7,
		"testConfig": {
			"correctRounds": 1,
			"errorRounds": 0,
			"allWrongRounds": 0
		}
	})"));

	const QString executablePath = QFileInfo(QCoreApplication::applicationFilePath()).absoluteDir().filePath(
		TypegameExecutableName());
	QVERIFY2(QFileInfo::exists(executablePath), qPrintable(executablePath));

	QProcess process;
	process.setProgram(executablePath);
	process.setArguments(QStringList()
		<< QStringLiteral("apple")
		<< QStringLiteral("--test")
		<< QStringLiteral("--input")
		<< inputFilePath
		<< QStringLiteral("--output")
		<< outputFilePath);
	process.start();
	QVERIFY(process.waitForStarted());
	QVERIFY(process.waitForFinished(30000));
	QCOMPARE(process.exitStatus(), QProcess::NormalExit);
	QCOMPARE(process.exitCode(), 0);

	const QJsonObject result = ReadJsonObject(outputFilePath);
	QVERIFY(result.value(QStringLiteral("allPassed")).toBool());
	QCOMPARE(result.value(QStringLiteral("gameName")).toString(), QStringLiteral("Apple"));
}

void AppleModelTest::rejectsInvalidAppleCommandLineJson()
{
	QTemporaryDir temporaryDir;
	QVERIFY(temporaryDir.isValid());

	const QString inputFilePath = temporaryDir.filePath(QStringLiteral("invalid_input.json"));
	const QString outputFilePath = temporaryDir.filePath(QStringLiteral("invalid_output.json"));
	QVERIFY(WriteTextFile(inputFilePath, QByteArray("{ invalid json")));

	AppleTestRunner runner;
	QCOMPARE(runner.run(inputFilePath, outputFilePath), 2);

	const QJsonObject result = ReadJsonObject(outputFilePath);
	QVERIFY(!result.value(QStringLiteral("allPassed")).toBool());
	const QJsonArray errors = result.value(QStringLiteral("errors")).toArray();
	QVERIFY(!errors.isEmpty());
	QVERIFY(errors.first().toString().contains(QStringLiteral("Invalid input JSON")));
}

void AppleModelTest::rejectsMissingAppleLetters()
{
	QTemporaryDir temporaryDir;
	QVERIFY(temporaryDir.isValid());

	const QString inputFilePath = temporaryDir.filePath(QStringLiteral("missing_letters_input.json"));
	const QString outputFilePath = temporaryDir.filePath(QStringLiteral("missing_letters_output.json"));
	QVERIFY(WriteTextFile(inputFilePath, R"({
		"settings": {
			"level": 3,
			"maxVisibleApples": 3,
			"targetSuccessCount": 10,
			"failureLimit": 10
		},
		"testConfig": {
			"correctRounds": 1,
			"errorRounds": 0,
			"allWrongRounds": 0
		}
	})"));

	AppleTestRunner runner;
	QCOMPARE(runner.run(inputFilePath, outputFilePath), 2);

	const QJsonObject result = ReadJsonObject(outputFilePath);
	QVERIFY(!result.value(QStringLiteral("allPassed")).toBool());
	const QJsonArray errors = result.value(QStringLiteral("errors")).toArray();
	QVERIFY(!errors.isEmpty());
	QVERIFY(errors.first().toString().contains(QStringLiteral("letters")));
}

void AppleModelTest::replaysScriptedAppleInputs()
{
	QTemporaryDir temporaryDir;
	QVERIFY(temporaryDir.isValid());

	const QString inputFilePath = temporaryDir.filePath(QStringLiteral("scripted_input.json"));
	const QString outputFilePath = temporaryDir.filePath(QStringLiteral("scripted_output.json"));
	QVERIFY(WriteTextFile(inputFilePath, R"({
		"letters": "ABCDEFGHIJKLMNOPQRSTUVWXYZABCDEFGHIJKLMNOPQRSTUVWXYZ",
		"inputs": "AZ",
		"settings": {
			"level": 3,
			"maxVisibleApples": 3,
			"targetSuccessCount": 10,
			"failureLimit": 10,
			"soundEnabled": false
		},
		"testGameDuration": 8,
		"randomSeed": 7,
		"speedFactors": [1.0],
		"testConfig": {
			"correctRounds": 1,
			"errorRounds": 0,
			"allWrongRounds": 0
		}
	})"));

	AppleTestRunner runner;
	QCOMPARE(runner.run(inputFilePath, outputFilePath), 0);

	const QJsonObject result = ReadJsonObject(outputFilePath);
	QVERIFY(result.value(QStringLiteral("allPassed")).toBool());
	const QJsonObject round = result.value(QStringLiteral("rounds")).toArray().first().toObject();
	QCOMPARE(round.value(QStringLiteral("inputSource")).toString(), QStringLiteral("scripted"));
	QCOMPARE(round.value(QStringLiteral("scriptedInputsUsed")).toInt(), 2);
	const QJsonObject comparison = round.value(QStringLiteral("comparison")).toObject();
	QCOMPARE(comparison.value(QStringLiteral("correctInputs")).toString(), QStringLiteral("1/1"));
	QCOMPARE(comparison.value(QStringLiteral("wrongInputs")).toString(), QStringLiteral("1/1"));
	QCOMPARE(comparison.value(QStringLiteral("accuracy")).toString(), QStringLiteral("50.0/50.0"));
}

void AppleModelTest::reportsOutputWriteFailure()
{
	QTemporaryDir temporaryDir;
	QVERIFY(temporaryDir.isValid());

	const QString inputFilePath = temporaryDir.filePath(QStringLiteral("apple_input.json"));
	const QString blockedPath = temporaryDir.filePath(QStringLiteral("blocked"));
	const QString outputFilePath = QDir(blockedPath).filePath(QStringLiteral("apple_output.json"));
	QVERIFY(WriteTextFile(inputFilePath, R"({
		"letters": "ABCDEFGHIJKLMNOPQRSTUVWXYZABCDEFGHIJKLMNOPQRSTUVWXYZ",
		"settings": {
			"level": 3,
			"maxVisibleApples": 3,
			"targetSuccessCount": 10,
			"failureLimit": 10
		},
		"testGameDuration": 1,
		"testConfig": {
			"correctRounds": 1,
			"errorRounds": 0,
			"allWrongRounds": 0
		}
	})"));
	QVERIFY(WriteTextFile(blockedPath, QByteArray("not a directory")));

	AppleTestRunner runner;
	QCOMPARE(runner.run(inputFilePath, outputFilePath), 3);
}

} // namespace typegame

QTEST_MAIN(typegame::AppleModelTest)

#include "apple_model_test.moc"
