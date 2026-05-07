#include <QtTest/QtTest>

#include <QDir>
#include <QFile>
#include <QJsonObject>
#include <QStringList>
#include <QTemporaryDir>

#include "common/config/json_config.h"
#include "common/core/game_lifecycle.h"
#include "common/core/spawn_lane_deck.h"
#include "common/core/weighted_deck.h"
#include "common/logging/logger.h"
#include "common/resources/resource_service.h"
#include "common/test/command_line_options.h"

namespace typegame {

class CommonCoreTest : public QObject
{
	Q_OBJECT

private slots:
	void parserLeavesGuiLaunchUntouched();
	void parserParsesTestMode();
	void parserRejectsIncompleteTestArguments();
	void parserRejectsUnknownArgument();
	void jsonConfigReadsWritesAndFiltersSharedValues();
	void gameLifecycleGuardsTransitions();
	void spawnLaneDeckDistributesPositionsAcrossLanes();
	void weightedDeckKeepsConfiguredRatioWhileRotating();
	void loggerWritesQtMessagesToConfiguredFile();
	void resourceServiceReturnsQrcPathsAndMissingState();
};

void CommonCoreTest::parserLeavesGuiLaunchUntouched()
{
	const CommandLineOptionsParser parser;
	const CommandLineOptions noArgumentOptions = parser.parse(QStringList() << QStringLiteral("typegame.exe"));
	QVERIFY(!noArgumentOptions.isTestMode);
	QVERIFY(noArgumentOptions.gameName.isEmpty());
	QVERIFY(noArgumentOptions.error.isEmpty());

	const CommandLineOptions gameOnlyOptions = parser.parse(QStringList()
		<< QStringLiteral("typegame.exe")
		<< QStringLiteral("Apple"));
	QVERIFY(!gameOnlyOptions.isTestMode);
	QCOMPARE(gameOnlyOptions.gameName, QStringLiteral("apple"));
	QVERIFY(gameOnlyOptions.error.isEmpty());
}

void CommonCoreTest::parserParsesTestMode()
{
	const CommandLineOptionsParser parser;
	const CommandLineOptions options = parser.parse(QStringList()
		<< QStringLiteral("typegame.exe")
		<< QStringLiteral("Space")
		<< QStringLiteral("--test")
		<< QStringLiteral("--input")
		<< QStringLiteral("input.json")
		<< QStringLiteral("--output")
		<< QStringLiteral("output.json"));

	QVERIFY(options.isTestMode);
	QCOMPARE(options.gameName, QStringLiteral("space"));
	QCOMPARE(options.inputFilePath, QStringLiteral("input.json"));
	QCOMPARE(options.outputFilePath, QStringLiteral("output.json"));
	QVERIFY(options.error.isEmpty());
}

void CommonCoreTest::parserRejectsIncompleteTestArguments()
{
	const CommandLineOptionsParser parser;

	CommandLineOptions options = parser.parse(QStringList()
		<< QStringLiteral("typegame.exe")
		<< QStringLiteral("apple")
		<< QStringLiteral("--test")
		<< QStringLiteral("--input"));
	QVERIFY(options.isTestMode);
	QVERIFY(options.error.contains(QStringLiteral("--input")));

	options = parser.parse(QStringList()
		<< QStringLiteral("typegame.exe")
		<< QStringLiteral("apple")
		<< QStringLiteral("--test")
		<< QStringLiteral("--input")
		<< QStringLiteral("input.json"));
	QVERIFY(options.isTestMode);
	QVERIFY(options.error.contains(QStringLiteral("--output")));
}

void CommonCoreTest::parserRejectsUnknownArgument()
{
	const CommandLineOptionsParser parser;
	const CommandLineOptions options = parser.parse(QStringList()
		<< QStringLiteral("typegame.exe")
		<< QStringLiteral("space")
		<< QStringLiteral("--test")
		<< QStringLiteral("--bad"));

	QVERIFY(options.isTestMode);
	QVERIFY(options.error.contains(QStringLiteral("Unknown argument")));
}

void CommonCoreTest::jsonConfigReadsWritesAndFiltersSharedValues()
{
	QTemporaryDir temporaryDir;
	QVERIFY(temporaryDir.isValid());

	const QString inputPath = temporaryDir.filePath(QStringLiteral("input.json"));
	QFile inputFile(inputPath);
	QVERIFY(inputFile.open(QIODevice::WriteOnly | QIODevice::Text));
	inputFile.write("{\"letters\":\"a-1b C\\u4f60\\u00e9\",\"settings\":{\"level\":4,\"sound\":false},\"values\":[1,2.5,\"bad\"]}");
	inputFile.close();

	const JsonConfigReadResult result = JsonConfig::readObjectFile(inputPath);
	QVERIFY(result.ok());
	QCOMPARE(JsonConfig::filterLetters(result.object.value(QStringLiteral("letters")).toString()),
		QStringLiteral("ABC"));

	const QJsonObject settingsObject = result.object.value(QStringLiteral("settings")).toObject();
	QCOMPARE(JsonConfig::readInt(settingsObject, {QStringLiteral("missing"), QStringLiteral("level")}, 1), 4);
	QVERIFY(!JsonConfig::readBool(settingsObject, {QStringLiteral("sound")}, true));

	const QVector<double> values = JsonConfig::readDoubleArray(result.object, QStringLiteral("values"));
	QCOMPARE(values.size(), 2);
	QCOMPARE(values.at(0), 1.0);
	QCOMPARE(values.at(1), 2.5);

	QJsonObject outputObject;
	outputObject.insert(QStringLiteral("ok"), true);
	QStringList errors;
	const QString outputPath = QDir(temporaryDir.filePath(QStringLiteral("nested"))).filePath(
		QStringLiteral("output.json"));
	QVERIFY(JsonConfig::writeObjectFile(outputPath, outputObject, &errors));
	QVERIFY(errors.isEmpty());
	QVERIFY(QFile::exists(outputPath));

	const JsonConfigReadResult invalidResult = JsonConfig::readObjectFile(temporaryDir.filePath(
		QStringLiteral("missing.json")));
	QVERIFY(!invalidResult.ok());
	QVERIFY(!invalidResult.errors.isEmpty());
}

void CommonCoreTest::gameLifecycleGuardsTransitions()
{
	GameLifecycle lifecycle(GameLifecycleState::Idle);
	QCOMPARE(lifecycle.state(), GameLifecycleState::Idle);
	QVERIFY(!lifecycle.pause());
	QCOMPARE(lifecycle.state(), GameLifecycleState::Idle);

	QVERIFY(lifecycle.start());
	QCOMPARE(lifecycle.state(), GameLifecycleState::Playing);
	QVERIFY(lifecycle.isActiveRound());
	QVERIFY(lifecycle.pause());
	QCOMPARE(lifecycle.state(), GameLifecycleState::Paused);
	QVERIFY(lifecycle.resume());
	QCOMPARE(lifecycle.state(), GameLifecycleState::Playing);

	lifecycle.end();
	QCOMPARE(lifecycle.state(), GameLifecycleState::End);
	QVERIFY(lifecycle.start());
	QCOMPARE(lifecycle.state(), GameLifecycleState::Playing);
	lifecycle.reset();
	QCOMPARE(lifecycle.state(), GameLifecycleState::Idle);
}

void CommonCoreTest::spawnLaneDeckDistributesPositionsAcrossLanes()
{
	SpawnLaneDeck deck(7, 3);
	QVector<int> positions;
	for (int index = 0; index < 7; ++index)
	{
		positions.append(deck.nextPosition(0, 69, 0, 0));
	}

	QCOMPARE(positions.size(), 7);
	QCOMPARE(positions.at(0), 0);
	QCOMPARE(positions.at(1), 10);
	QCOMPARE(positions.at(2), 20);
	QCOMPARE(positions.at(6), 60);

	const int wrappedPosition = deck.nextPosition(0, 69, 0, 0);
	QCOMPARE(wrappedPosition, 0);
}

void CommonCoreTest::weightedDeckKeepsConfiguredRatioWhileRotating()
{
	WeightedDeck<QString> deck(3);
	deck.reset(QVector<QString>()
		<< QStringLiteral("aircraft")
		<< QStringLiteral("aircraft")
		<< QStringLiteral("aircraft")
		<< QStringLiteral("meteor"));

	QStringList sequence;
	for (int index = 0; index < 4; ++index)
	{
		sequence.append(deck.takeNext(QStringLiteral("fallback"), 0));
	}

	QCOMPARE(sequence.count(QStringLiteral("aircraft")), 3);
	QCOMPARE(sequence.count(QStringLiteral("meteor")), 1);
	QCOMPARE(deck.size(), 4);
}

void CommonCoreTest::loggerWritesQtMessagesToConfiguredFile()
{
	QTemporaryDir temporaryDir;
	QVERIFY(temporaryDir.isValid());

	const QString logPath = temporaryDir.filePath(QStringLiteral("typegame-test.log"));
	qputenv("TYPEGAME_LOG_FILE", logPath.toLocal8Bit());
	Logger::install(LoggerOutput::FileOnly);
	qInfo("logger smoke test message");
	Logger::uninstall();
	qunsetenv("TYPEGAME_LOG_FILE");

	QFile logFile(logPath);
	QVERIFY(logFile.open(QIODevice::ReadOnly | QIODevice::Text));
	const QString content = QString::fromUtf8(logFile.readAll());
	QVERIFY(content.contains(QStringLiteral("logger smoke test message")));
	QVERIFY(content.contains(QStringLiteral("[INFO]")));
}

void CommonCoreTest::resourceServiceReturnsQrcPathsAndMissingState()
{
	const ResourceService &resourceService = ResourceService::instance();

	QCOMPARE(resourceService.path(ResourceId::CommonPublicStart),
		QStringLiteral(":/common/images/public_start.png"));
	QCOMPARE(resourceService.path(ResourceId::SpaceEnemyAircraft),
		QStringLiteral(":/space/images/space_enemy_0.png"));
	QVERIFY(resourceService.exists(ResourceId::CommonPublicStart));
	QVERIFY(resourceService.exists(ResourceId::AppleSoundBackground));

	const ResourceId invalidResourceId = static_cast<ResourceId>(999);
	QVERIFY(resourceService.path(invalidResourceId).isEmpty());
	QVERIFY(!resourceService.exists(invalidResourceId));
}

} // namespace typegame

QTEST_GUILESS_MAIN(typegame::CommonCoreTest)

#include "common_core_test.moc"
