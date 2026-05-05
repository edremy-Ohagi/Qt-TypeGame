#include <QtTest/QtTest>

#include <QStringList>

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
