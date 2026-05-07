#include <QtTest/QtTest>

#include <cmath>

#include <QByteArray>
#include <QCoreApplication>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QTemporaryDir>

#include "space/space_high_score.h"
#include "space/space_model.h"
#include "space/space_test_runner.h"
#include "space/word_provider.h"
#include "common/core/letter_deck.h"

namespace typegame {
namespace {

bool NearlyEqual(double left, double right, double epsilon = 0.001)
{
	return qAbs(left - right) <= epsilon;
}

double VectorLength(double x, double y)
{
	return std::sqrt(x * x + y * y);
}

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

void RestoreEnvironmentVariable(const char *pName, bool wasSet, const QByteArray &value)
{
	if (wasSet)
	{
		qputenv(pName, value);
	}
	else
	{
		qunsetenv(pName);
	}
}

double MaximumAircraftCenterOffset(double horizontalSpeedCap)
{
	const double centerX = 400.0;
	const double enemyWidth = 78.0;
	const double centerRange = 208.0;
	const double horizontalAcceleration = horizontalSpeedCap * horizontalSpeedCap / centerRange;
	const double durationSeconds = 1.5707963267948966 * centerRange / horizontalSpeedCap;

	SpaceModel model;
	model.start();
	if (!model.spawnEnemy(SpaceEnemyType::Aircraft, centerX - enemyWidth / 2.0, -120.0, enemyWidth, 58.0, 1.0,
		horizontalSpeedCap * 0.70, horizontalSpeedCap, horizontalAcceleration, QChar('S')))
	{
		return 0.0;
	}

	double maximumOffset = 0.0;
	double elapsedSeconds = 0.0;
	while (elapsedSeconds < durationSeconds)
	{
		model.advance(0.05, 800, 600);
		const SpaceEnemy enemy = model.enemies().first();
		maximumOffset = qMax(maximumOffset, qAbs(enemy.x + enemy.width / 2.0 - centerX));
		elapsedSeconds += 0.05;
	}

	return maximumOffset;
}

} // namespace

class SpaceModelTest : public QObject
{
	Q_OBJECT

private slots:
	void normalizesSettings();
	void handlesStateTransitions();
	void rotatesLettersThroughFairDeck();
	void keepsEnemyLettersUnique();
	void reservesExplodingEnemyLettersUntilRemoved();
	void movesAircraftAroundCenterLine();
	void keepsAircraftSwingAmplitudeSimilarAcrossSpeedLevels();
	void keepsAircraftInsideCenterSwingRangeAtHighSpeed();
	void keepsAircraftInsideCenterSwingRangeWithLargeElapsed();
	void movesMeteorUniformlyDownward();
	void movesPlayerShipAndReversesAtBounds();
	void wrongInputSubtractsScore();
	void validatesRewardWordsAndLocalFallback();
	void loadsSiliconFlowConfigFromEnvironment();
	void failsSiliconFlowRequestWithoutApiKey();
	void liveSiliconFlowRequestWhenEnabled();
	void handlesRewardWordInputArbitration();
	void movesRewardWordAndRestoresLifeOnCompletion();
	void correctInputLaunchesBulletAndScoresAfterExplosion();
	void highDifficultyBulletsGainSpeedAndTurning();
	void turnsBulletGraduallyTowardMovingTarget();
	void guidedBulletHitsFastDriftingAircraft();
	void collisionCostsLifeAndCanEndGame();
	void updatesUpgradeCountdownAndDifficulty();
	void upgradesActiveEnemySpeedComponents();
	void removesEnemyAndCostsLifeWhenEnemyEscapes();
	void storesOnlyTopNineHighScores();
	void writesSpaceCommandLineResult();
	void commandLineDispatchesSpaceTestMode();
	void rejectsInvalidSpaceCommandLineJson();
	void rejectsMissingSpaceLetters();
	void rejectsIncompatibleSpaceCommandLineSettings();
	void rejectsUnwritableSpaceCommandLineOutput();
};

void SpaceModelTest::normalizesSettings()
{
	SpaceSettings settings;
	settings.maxVisibleEnemies = 99;
	settings.speedLevel = 0;
	settings.upgradeIntervalSeconds = 1;
	settings.rewardEnabled = false;
	settings.hitScoreBase = -1;
	settings.hitScoreDifficultyBonus = -1;
	settings.wrongInputPenalty = -1;
	settings.rewardIntervalSeconds = -1;
	settings.rewardWordMaximumLength = 99;
	settings.rewardWordSpeed = 999;
	settings.rewardDomain = QStringLiteral("unknown");

	settings.normalize();

	QCOMPARE(settings.maxVisibleEnemies, 10);
	QCOMPARE(settings.speedLevel, 1);
	QCOMPARE(settings.upgradeIntervalSeconds, 5);
	QVERIFY(!settings.rewardEnabled);
	QCOMPARE(settings.hitScoreBase, 1);
	QCOMPARE(settings.hitScoreDifficultyBonus, 0);
	QCOMPARE(settings.wrongInputPenalty, 0);
	QCOMPARE(settings.rewardIntervalSeconds, 3);
	QCOMPARE(settings.rewardWordMaximumLength, 12);
	QCOMPARE(settings.rewardWordSpeed, 320);
	QCOMPARE(settings.rewardDomain, QStringLiteral("random"));

	const SpaceSettings defaults = SpaceSettings::defaults();
	QCOMPARE(defaults.maxVisibleEnemies, 3);
	QCOMPARE(defaults.speedLevel, 3);
	QCOMPARE(defaults.upgradeIntervalSeconds, 30);
	QVERIFY(defaults.rewardEnabled);
	QCOMPARE(defaults.hitScoreBase, 10);
	QCOMPARE(defaults.hitScoreDifficultyBonus, 4);
	QCOMPARE(defaults.wrongInputPenalty, 5);
	QCOMPARE(defaults.rewardIntervalSeconds, 10);
	QCOMPARE(defaults.rewardWordMaximumLength, 10);
	QCOMPARE(defaults.rewardWordSpeed, 132);
	QCOMPARE(defaults.rewardDomain, QStringLiteral("random"));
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

void SpaceModelTest::rotatesLettersThroughFairDeck()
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

void SpaceModelTest::keepsEnemyLettersUnique()
{
	SpaceSettings settings;
	settings.maxVisibleEnemies = 2;
	settings.normalize();

	SpaceModel model(settings);
	model.start();

	QVERIFY(model.spawnEnemy(SpaceEnemyType::Aircraft, 20.0, 0.0, 60.0, 40.0, 40.0, 20.0, 80.0, 100.0, QChar('A')));
	QVERIFY(!model.spawnEnemy(SpaceEnemyType::Meteor, 100.0, 0.0, 64.0, 64.0, 30.0, 0.0, 0.0, 0.0, QChar('a')));
	QVERIFY(!model.spawnEnemy(SpaceEnemyType::Meteor, 100.0, 0.0, 64.0, 64.0, 30.0, 0.0, 0.0, 0.0,
		QChar(0x4F60)));
	QVERIFY(model.spawnEnemy(SpaceEnemyType::Meteor, 100.0, 0.0, 64.0, 64.0, 30.0, 0.0, 0.0, 0.0, QChar('B')));
	QVERIFY(!model.canSpawnEnemy());
	QCOMPARE(model.enemies().size(), 2);
	QVERIFY(!model.availableLetters().contains(QChar('A')));
	QVERIFY(!model.availableLetters().contains(QChar('B')));
}

void SpaceModelTest::reservesExplodingEnemyLettersUntilRemoved()
{
	SpaceSettings settings;
	settings.maxVisibleEnemies = 3;
	settings.normalize();

	SpaceModel model(settings);
	model.start();

	const SpacePlayerShip ship = model.playerShip();
	QVERIFY(model.spawnEnemy(SpaceEnemyType::Meteor, ship.x, ship.y, 64.0, 64.0, 1.0, 0.0, 0.0, 0.0,
		QChar('A')));
	QVERIFY(model.advance(0.01, 800, 600));
	QCOMPARE(model.enemies().size(), 1);
	QCOMPARE(model.enemies().first().state, SpaceEnemyState::Exploding);
	QVERIFY(!model.availableLetters().contains(QChar('A')));
	QVERIFY(!model.spawnEnemy(SpaceEnemyType::Aircraft, 20.0, -58.0, 78.0, 58.0, 40.0, 20.0, 80.0, 100.0,
		QChar('A')));
	QVERIFY(model.spawnEnemy(SpaceEnemyType::Aircraft, 20.0, -58.0, 78.0, 58.0, 40.0, 20.0, 80.0, 100.0,
		QChar('B')));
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

void SpaceModelTest::keepsAircraftSwingAmplitudeSimilarAcrossSpeedLevels()
{
	const double lowSpeedOffset = MaximumAircraftCenterOffset(150.0);
	const double highSpeedOffset = MaximumAircraftCenterOffset(300.0);

	QVERIFY(lowSpeedOffset > 120.0);
	QVERIFY(highSpeedOffset > 120.0);
	QVERIFY(qAbs(lowSpeedOffset - highSpeedOffset) < 18.0);
}

void SpaceModelTest::keepsAircraftInsideCenterSwingRangeAtHighSpeed()
{
	SpaceModel model;
	model.start();

	QVERIFY(model.spawnEnemy(SpaceEnemyType::Aircraft, 372.0, -120.0, 78.0, 58.0, 1.0, 900.0, 900.0, 1800.0,
		QChar('R')));

	for (int index = 0; index < 240; ++index)
	{
		QVERIFY(model.advance(0.05, 800, 600));
		QCOMPARE(model.enemies().size(), 1);

		const SpaceEnemy enemy = model.enemies().first();
		QVERIFY(enemy.x >= 128.0);
		QVERIFY(enemy.x + enemy.width <= 672.0);
	}
}

void SpaceModelTest::keepsAircraftInsideCenterSwingRangeWithLargeElapsed()
{
	SpaceModel model;
	model.start();

	QVERIFY(model.spawnEnemy(SpaceEnemyType::Aircraft, 372.0, -120.0, 78.0, 58.0, 1.0, 900.0, 900.0, 1800.0,
		QChar('R')));
	QVERIFY(model.advance(3.0, 800, 600));
	QCOMPARE(model.enemies().size(), 1);

	const SpaceEnemy enemy = model.enemies().first();
	QVERIFY(enemy.x >= 128.0);
	QVERIFY(enemy.x + enemy.width <= 672.0);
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

	QVERIFY(model.advance(2.1, 800, 600));
	QVERIFY(model.playerShip().x + model.playerShip().width <= 800.0);
	QVERIFY(model.playerShip().vx < 0.0);
}

void SpaceModelTest::wrongInputSubtractsScore()
{
	SpaceModel model;
	model.start();

	const SpaceInputResult result = model.handleKey(QChar('X'));

	QVERIFY(result.wrongInput);
	QVERIFY(!result.matchedEnemy);
	QCOMPARE(result.scoreDelta, -5);
	QCOMPARE(model.score(), -5);
}

void SpaceModelTest::validatesRewardWordsAndLocalFallback()
{
	QCOMPARE(NormalizeRewardWord(QStringLiteral(" comet "), 8), QStringLiteral("COMET"));
	QVERIFY(IsValidRewardWord(QStringLiteral("nova"), 8));
	QVERIFY(NormalizeRewardWord(QStringLiteral("go"), 8).isEmpty());
	QVERIFY(NormalizeRewardWord(QStringLiteral("rocket9"), 8).isEmpty());
	QVERIFY(NormalizeRewardWord(QStringLiteral("longerword"), 8).isEmpty());
	QCOMPARE(ExtractRewardWord(QStringLiteral("\"laser\""), 8), QStringLiteral("LASER"));
	QCOMPARE(ExtractRewardWord(QStringLiteral("word: laser"), 8), QStringLiteral("LASER"));
	QCOMPARE(ExtractRewardWord(QStringLiteral("<think>pick one short word</think> orbit"), 8),
		QStringLiteral("ORBIT"));
	QVERIFY(ExtractRewardWord(QStringLiteral("laser orbit"), 8).isEmpty());
	QString decoratedReply = QString(QChar(0x201C)) + QStringLiteral("answer")
		+ QString(QChar(0xFF1A)) + QStringLiteral(" vector") + QString(QChar(0x201D));
	QCOMPARE(ExtractRewardWord(decoratedReply, 8), QStringLiteral("VECTOR"));
	QCOMPARE(ExtractRewardWord(QStringLiteral("word: return"), 8), QString());
	QVERIFY(RewardDomainIds(true).contains(QStringLiteral("random")));
	QVERIFY(RewardDomainIds(false).contains(QStringLiteral("finance")));
	QVERIFY(!RewardDomainIds(false).contains(QStringLiteral("random")));
	QCOMPARE(NormalizeRewardDomain(QStringLiteral("medical")), QStringLiteral("medicine"));
	QCOMPARE(NormalizeRewardDomain(QStringLiteral("health")), QStringLiteral("medicine"));
	QCOMPARE(NormalizeRewardDomain(QStringLiteral("research")), QStringLiteral("science"));
	QCOMPARE(NormalizeRewardDomain(QStringLiteral("economy")), QStringLiteral("finance"));
	QCOMPARE(NormalizeRewardDomain(QStringLiteral("arts")), QStringLiteral("art"));
	QCOMPARE(NormalizeRewardDomain(QStringLiteral("travel destination")), QStringLiteral("random"));
	QCOMPARE(NormalizeRewardDomain(QStringLiteral("bad-domain")), QStringLiteral("random"));
	QCOMPARE(RewardDomainPromptName(QStringLiteral("finance")), QStringLiteral("finance and economics"));
	QCOMPARE(RewardDomainPromptName(QStringLiteral("medicine")), QStringLiteral("medicine and healthcare"));
	QCOMPARE(RewardDomainPromptName(QStringLiteral("science")), QStringLiteral("scientific research"));
	QCOMPARE(RewardDomainPromptName(QStringLiteral("technology")), QStringLiteral("technology"));
	QCOMPARE(RewardDomainPromptName(QStringLiteral("travel")), QStringLiteral("travel and geography"));
	QCOMPARE(RewardDomainPromptName(QStringLiteral("culture")), QStringLiteral("culture and customs"));
	QCOMPARE(RewardDomainPromptName(QStringLiteral("history")), QStringLiteral("history"));
	QCOMPARE(RewardDomainPromptName(QStringLiteral("food")), QStringLiteral("food and cooking"));
	QCOMPARE(RewardDomainPromptName(QStringLiteral("environment")), QStringLiteral("environment"));
	QCOMPARE(RewardDomainPromptName(QStringLiteral("art")), QStringLiteral("art and literature"));
	QCOMPARE(RewardDomainPromptName(QStringLiteral("unknown")), QStringLiteral("general knowledge"));

	SiliconFlowConfig config = SiliconFlowConfig::defaults();
	config.normalize();
	QCOMPARE(config.model, QStringLiteral("THUDM/GLM-4-9B-0414"));
	QVERIFY(config.fallbackModels.contains(QStringLiteral("Qwen/Qwen3-8B")));
	QCOMPARE(config.maxTokens, 12);
	QVERIFY(NearlyEqual(config.temperature, 0.3));
	QVERIFY(NearlyEqual(config.topP, 0.8));
	QVERIFY(!config.enableThinking);

	LocalWordProvider provider(QStringList() << QStringLiteral("cat") << QStringLiteral("orbit"), nullptr);
	WordProviderRequest request;
	request.maximumLength = 5;
	QSignalSpy readySpy(&provider, &WordProvider::wordReady);
	QVERIFY(readySpy.isValid());
	provider.requestWord(request);
	QTRY_COMPARE(readySpy.count(), 1);
	QCOMPARE(readySpy.takeFirst().at(0).toString(), QStringLiteral("CAT"));

	request.excludedWords.append(QStringLiteral("CAT"));
	provider.requestWord(request);
	QTRY_COMPARE(readySpy.count(), 1);
	QCOMPARE(readySpy.takeFirst().at(0).toString(), QStringLiteral("ORBIT"));

	LocalWordProvider exhaustedProvider(QStringList() << QStringLiteral("cat"), nullptr);
	WordProviderRequest exhaustedRequest;
	exhaustedRequest.maximumLength = 5;
	exhaustedRequest.excludedWords.append(QStringLiteral("cat"));
	QSignalSpy exhaustedSpy(&exhaustedProvider, &WordProvider::wordFailed);
	QVERIFY(exhaustedSpy.isValid());
	exhaustedProvider.requestWord(exhaustedRequest);
	QTRY_COMPARE(exhaustedSpy.count(), 1);
	QVERIFY(exhaustedSpy.takeFirst().at(0).toString().contains(QStringLiteral("exhausted")));

	LocalWordProvider wordbankProvider;
	WordProviderRequest financeRequest;
	financeRequest.maximumLength = 8;
	financeRequest.domain = QStringLiteral("finance");
	QSignalSpy wordbankReadySpy(&wordbankProvider, &WordProvider::wordReady);
	QVERIFY(wordbankReadySpy.isValid());
	wordbankProvider.requestWord(financeRequest);
	QTRY_COMPARE(wordbankReadySpy.count(), 1);
	const QString wordbankWord = wordbankReadySpy.takeFirst().at(0).toString();
	QVERIFY(IsValidRewardWord(wordbankWord, financeRequest.maximumLength));
}

void SpaceModelTest::loadsSiliconFlowConfigFromEnvironment()
{
	const char *pApiKeyEnvironmentName = "TYPEGAME_SILICONFLOW_API_KEY";
	const bool hadApiKeyEnvironment = qEnvironmentVariableIsSet(pApiKeyEnvironmentName);
	const QByteArray oldApiKeyEnvironment = qgetenv(pApiKeyEnvironmentName);

	SiliconFlowConfig normalizedConfig;
	normalizedConfig.provider = QStringLiteral(" SiliconFlow ");
	normalizedConfig.endpoint.clear();
	normalizedConfig.model.clear();
	normalizedConfig.apiKey = QStringLiteral(" secret ");
	normalizedConfig.timeoutMilliseconds = 500;
	normalizedConfig.maximumWordLength = 99;
	normalizedConfig.maxTokens = 2;
	normalizedConfig.temperature = 9.0;
	normalizedConfig.topP = 0.0;
	normalizedConfig.enableThinking = true;
	normalizedConfig.normalize();

	QCOMPARE(normalizedConfig.provider, QStringLiteral("siliconflow"));
	QCOMPARE(normalizedConfig.endpoint, QStringLiteral("https://api.siliconflow.cn/v1/chat/completions"));
	QCOMPARE(normalizedConfig.model, QStringLiteral("THUDM/GLM-4-9B-0414"));
	QVERIFY(normalizedConfig.fallbackModels.contains(QStringLiteral("Qwen/Qwen3-8B")));
	QCOMPARE(normalizedConfig.apiKey, QStringLiteral("secret"));
	QCOMPARE(normalizedConfig.timeoutMilliseconds, 1000);
	QCOMPARE(normalizedConfig.maximumWordLength, 12);
	QCOMPARE(normalizedConfig.maxTokens, 4);
	QVERIFY(NearlyEqual(normalizedConfig.temperature, 2.0));
	QVERIFY(NearlyEqual(normalizedConfig.topP, 0.01));
	QVERIFY(normalizedConfig.enableThinking);
	QVERIFY(normalizedConfig.hasApiKey());

	qputenv(pApiKeyEnvironmentName, QByteArrayLiteral("from-env"));

	const SiliconFlowConfig config = SiliconFlowConfig::fromDefaultLocations();

	RestoreEnvironmentVariable(pApiKeyEnvironmentName, hadApiKeyEnvironment, oldApiKeyEnvironment);

	QCOMPARE(config.apiKey, QStringLiteral("from-env"));
	QVERIFY(config.hasApiKey());
}

void SpaceModelTest::failsSiliconFlowRequestWithoutApiKey()
{
	SiliconFlowConfig config = SiliconFlowConfig::defaults();
	config.apiKey.clear();
	config.normalize();

	SiliconFlowWordProvider provider(config, nullptr);
	QVERIFY(!provider.isConfigured());

	QSignalSpy failedSpy(&provider, &WordProvider::wordFailed);
	QVERIFY(failedSpy.isValid());

	WordProviderRequest request;
	request.maximumLength = 10;
	provider.requestWord(request);

	QTRY_COMPARE(failedSpy.count(), 1);
	QVERIFY(failedSpy.takeFirst().at(0).toString().contains(QStringLiteral("api key")));
}

void SpaceModelTest::liveSiliconFlowRequestWhenEnabled()
{
	if (qgetenv("TYPEGAME_LIVE_LLM_TEST") != QByteArrayLiteral("1"))
	{
		QSKIP("Set TYPEGAME_LIVE_LLM_TEST=1 to run the live SiliconFlow request.");
	}

	const SiliconFlowConfig config = SiliconFlowConfig::fromDefaultLocations();
	if (!config.hasApiKey())
	{
		QSKIP("SiliconFlow API key is not configured.");
	}

	SiliconFlowWordProvider provider(config, nullptr);
	QSignalSpy readySpy(&provider, &WordProvider::wordReady);
	QSignalSpy failedSpy(&provider, &WordProvider::wordFailed);
	QVERIFY(readySpy.isValid());
	QVERIFY(failedSpy.isValid());

	WordProviderRequest request;
	request.maximumLength = 10;
	request.domain = QStringLiteral("science");
	provider.requestWord(request);

	QTRY_VERIFY_WITH_TIMEOUT(readySpy.count() + failedSpy.count() > 0, 15000);
	const QString failureReason = failedSpy.isEmpty() ? QString() : failedSpy.first().at(0).toString();
	QVERIFY2(failedSpy.count() == 0, qPrintable(failureReason));
	const QString word = readySpy.takeFirst().at(0).toString();
	QVERIFY(IsValidRewardWord(word, request.maximumLength));
	qInfo("Live SiliconFlow reward word received: %s", qPrintable(word));
}

void SpaceModelTest::handlesRewardWordInputArbitration()
{
	SpaceSettings settings;
	settings.maxVisibleEnemies = 2;
	settings.rewardEnabled = true;
	settings.normalize();

	SpaceModel model(settings);
	model.start();
	QVERIFY(model.spawnRewardWord(QStringLiteral("ACE"), 800, 600));
	QVERIFY(model.spawnEnemy(SpaceEnemyType::Aircraft, 100.0, 120.0, 78.0, 58.0, 40.0, 20.0, 80.0, 100.0,
		QChar('A')));

	const SpaceInputResult enemyAndRewardResult = model.handleKey(QChar('a'));
	QVERIFY(enemyAndRewardResult.advancedRewardWord);
	QVERIFY(enemyAndRewardResult.matchedEnemy);
	QVERIFY(enemyAndRewardResult.bulletFired);
	QVERIFY(!enemyAndRewardResult.wrongInput);
	QCOMPARE(model.rewardWord().typedLength, 1);

	const SpaceInputResult rewardOnlyResult = model.handleKey(QChar('C'));
	QVERIFY(rewardOnlyResult.advancedRewardWord);
	QVERIFY(rewardOnlyResult.suppressedWrongInput);
	QVERIFY(!rewardOnlyResult.matchedEnemy);
	QVERIFY(!rewardOnlyResult.wrongInput);
	QCOMPARE(model.score(), 0);

	const SpaceInputResult wrongResult = model.handleKey(QChar('Z'));
	QVERIFY(wrongResult.wrongInput);
	QCOMPARE(model.score(), -5);
}

void SpaceModelTest::movesRewardWordAndRestoresLifeOnCompletion()
{
	SpaceSettings settings;
	settings.maxVisibleEnemies = 1;
	settings.rewardEnabled = true;
	settings.normalize();

	SpaceModel model(settings);
	model.start();
	const SpacePlayerShip ship = model.playerShip();
	QVERIFY(model.spawnEnemy(SpaceEnemyType::Meteor, ship.x, ship.y, 64.0, 64.0, 1.0, 0.0, 0.0, 0.0,
		QChar('D')));
	QVERIFY(model.advance(0.01, 800, 600));
	QCOMPARE(model.life(), 17);
	QVERIFY(model.advance(1.0, 800, 600));

	QVERIFY(model.spawnRewardWord(QStringLiteral("BOOST"), 800, 600));
	const double startX = model.rewardWord().x;
	QVERIFY(model.advance(1.0, 800, 600));
	QVERIFY(model.rewardWord().x < startX);

	QVERIFY(model.handleKey(QChar('B')).advancedRewardWord);
	QVERIFY(model.handleKey(QChar('O')).advancedRewardWord);
	QVERIFY(model.handleKey(QChar('O')).advancedRewardWord);
	QVERIFY(model.handleKey(QChar('S')).advancedRewardWord);
	const SpaceInputResult completedResult = model.handleKey(QChar('T'));
	QVERIFY(completedResult.advancedRewardWord);
	QVERIFY(completedResult.completedRewardWord);
	QCOMPARE(model.life(), 18);
	QVERIFY(!model.rewardWord().active);

	QVERIFY(model.spawnRewardWord(QStringLiteral("ORBIT"), 800, 600));
	QVERIFY(model.advance(20.0, 800, 600));
	QVERIFY(!model.rewardWord().active);
}

void SpaceModelTest::correctInputLaunchesBulletAndScoresAfterExplosion()
{
	SpaceModel model;
	model.start();

	const SpacePlayerShip ship = model.playerShip();
	QVERIFY(model.spawnEnemy(SpaceEnemyType::Meteor, ship.x + ship.width / 2.0 - 30.0, 430.0, 60.0, 40.0, 1.0,
		0.0, 0.0, 0.0, QChar('H')));

	const SpaceInputResult result = model.handleKey(QChar('h'));
	QVERIFY(result.matchedEnemy);
	QVERIFY(result.bulletFired);
	QVERIFY(!result.wrongInput);
	QCOMPARE(model.bullets().size(), 1);
	QVERIFY(model.bullets().first().speed >= 790.0);
	QVERIFY(model.bullets().first().turnAcceleration >= 5600.0);
	QCOMPARE(model.score(), 0);

	for (int index = 0; index < 80 && model.score() == 0; ++index)
	{
		QVERIFY(model.advance(0.05, 800, 600));
	}

	QCOMPARE(model.score(), 10);
	QVERIFY(model.bullets().isEmpty());
}

void SpaceModelTest::highDifficultyBulletsGainSpeedAndTurning()
{
	SpaceSettings settings;
	settings.speedLevel = 10;
	settings.normalize();

	SpaceModel model(settings);
	model.start();

	const SpacePlayerShip ship = model.playerShip();
	QVERIFY(model.spawnEnemy(SpaceEnemyType::Aircraft, ship.x + ship.width / 2.0 - 30.0, 260.0, 78.0, 58.0, 1.0,
		120.0, 260.0, 160.0, QChar('F')));

	QVERIFY(model.handleKey(QChar('F')).bulletFired);
	QCOMPARE(model.bullets().size(), 1);
	QVERIFY(model.bullets().first().speed >= 1040.0);
	QVERIFY(model.bullets().first().turnAcceleration >= 8600.0);
}

void SpaceModelTest::turnsBulletGraduallyTowardMovingTarget()
{
	SpaceModel model;
	model.start();

	QVERIFY(model.spawnEnemy(SpaceEnemyType::Aircraft, 50.0, 220.0, 60.0, 40.0, 1.0, 10000.0, 10000.0, 1.0,
		QChar('T')));
	QVERIFY(model.handleKey(QChar('T')).bulletFired);
	const SpaceBullet initialBullet = model.bullets().first();

	QVERIFY(model.advance(0.05, 800, 600));
	QCOMPARE(model.bullets().size(), 1);

	const SpaceBullet turnedBullet = model.bullets().first();
	const SpaceEnemy targetEnemy = model.enemies().first();
	double desiredX = targetEnemy.x + targetEnemy.width / 2.0 - (turnedBullet.x + turnedBullet.width / 2.0);
	double desiredY = targetEnemy.y + targetEnemy.height / 2.0 - (turnedBullet.y + turnedBullet.height / 2.0);
	const double desiredLength = VectorLength(desiredX, desiredY);
	desiredX = desiredX / desiredLength * turnedBullet.speed;
	desiredY = desiredY / desiredLength * turnedBullet.speed;

	QVERIFY(!NearlyEqual(turnedBullet.vx, initialBullet.vx));
	QVERIFY(VectorLength(turnedBullet.vx - desiredX, turnedBullet.vy - desiredY) > 0.5);
	QVERIFY(NearlyEqual(VectorLength(turnedBullet.vx, turnedBullet.vy), turnedBullet.speed, 0.001));
}

void SpaceModelTest::guidedBulletHitsFastDriftingAircraft()
{
	SpaceSettings settings;
	settings.speedLevel = 10;
	settings.normalize();

	SpaceModel model(settings);
	model.start();

	const SpacePlayerShip ship = model.playerShip();
	QVERIFY(model.spawnEnemy(SpaceEnemyType::Aircraft, ship.x + ship.width / 2.0 - 180.0, 310.0, 78.0, 58.0, 1.0,
		720.0, 720.0, 2400.0, QChar('G')));
	QVERIFY(model.handleKey(QChar('G')).bulletFired);

	bool hit = false;
	for (int index = 0; index < 120 && !hit; ++index)
	{
		QVERIFY(model.advance(0.05, 800, 600));
		if (!model.enemies().isEmpty() && model.enemies().first().state == SpaceEnemyState::Exploding)
		{
			hit = true;
		}
	}

	QVERIFY(hit);
}

void SpaceModelTest::collisionCostsLifeAndCanEndGame()
{
	SpaceSettings settings;
	settings.maxVisibleEnemies = 1;
	settings.normalize();

	SpaceModel model(settings);
	model.start();

	for (int index = 0; index < 18; ++index)
	{
		const SpacePlayerShip ship = model.playerShip();
		const QChar letter(static_cast<ushort>('A' + index));
		QVERIFY(model.spawnEnemy(SpaceEnemyType::Meteor, ship.x + 8.0, ship.y + 8.0, 64.0, 64.0, 1.0, 0.0, 0.0,
			0.0, letter));
		QVERIFY(model.advance(0.01, 800, 600));

		if (index < 17)
		{
			QCOMPARE(model.life(), 17 - index);
			QCOMPARE(model.state(), SpaceGameState::Playing);
			QVERIFY(!model.enemies().isEmpty());
			QCOMPARE(model.enemies().first().state, SpaceEnemyState::Exploding);
			QVERIFY(model.advance(1.0, 800, 600));
			QVERIFY(model.enemies().isEmpty());
		}
	}

	QCOMPARE(model.life(), 0);
	QCOMPARE(model.state(), SpaceGameState::End);
	QVERIFY(model.enemies().isEmpty());
	QVERIFY(model.bullets().isEmpty());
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

void SpaceModelTest::upgradesActiveEnemySpeedComponents()
{
	SpaceSettings settings;
	settings.maxVisibleEnemies = 2;
	settings.upgradeIntervalSeconds = 5;
	settings.normalize();

	SpaceModel model(settings);
	model.start();

	QVERIFY(model.spawnEnemy(SpaceEnemyType::Aircraft, 100.0, 0.0, 60.0, 40.0, 20.0, 40.0, 80.0, 100.0,
		QChar('A')));
	QVERIFY(model.spawnEnemy(SpaceEnemyType::Meteor, 220.0, 0.0, 64.0, 64.0, 18.0, 0.0, 0.0, 0.0, QChar('B')));

	const SpaceEnemy oldAircraft = model.enemies().at(0);
	const SpaceEnemy oldMeteor = model.enemies().at(1);

	QVERIFY(model.advance(5.1, 800, 600));
	QCOMPARE(model.difficultyLevel(), 2);
	QCOMPARE(model.currentSpeedLevel(), 4);
	QCOMPARE(model.enemies().size(), 2);

	const SpaceEnemy upgradedAircraft = model.enemies().at(0);
	const SpaceEnemy upgradedMeteor = model.enemies().at(1);
	QVERIFY(upgradedAircraft.vy > oldAircraft.vy);
	QVERIFY(upgradedAircraft.horizontalSpeedCap > oldAircraft.horizontalSpeedCap);
	QVERIFY(upgradedAircraft.horizontalAcceleration > oldAircraft.horizontalAcceleration);
	QVERIFY(upgradedMeteor.vy > oldMeteor.vy);
	QVERIFY(qAbs(upgradedAircraft.vx) <= upgradedAircraft.horizontalSpeedCap);
	QVERIFY(upgradedAircraft.vy >= oldAircraft.vy * 1.19);
	QVERIFY(upgradedAircraft.horizontalSpeedCap >= oldAircraft.horizontalSpeedCap * 1.16);
	QVERIFY(upgradedAircraft.horizontalAcceleration >= oldAircraft.horizontalAcceleration * 1.20);
	QVERIFY(upgradedMeteor.vy >= oldMeteor.vy * 1.19);
	QCOMPARE(upgradedMeteor.horizontalSpeedCap, 0.0);
	QCOMPARE(upgradedMeteor.horizontalAcceleration, 0.0);
}

void SpaceModelTest::removesEnemyAndCostsLifeWhenEnemyEscapes()
{
	SpaceModel model;
	model.start();

	QVERIFY(model.spawnEnemy(SpaceEnemyType::Meteor, 120.0, 665.0, 64.0, 64.0, 30.0, 0.0, 0.0, 0.0, QChar('Z')));
	QVERIFY(model.advance(0.1, 800, 600));

	QCOMPARE(model.life(), 17);
	QCOMPARE(model.score(), 0);
	QVERIFY(model.enemies().isEmpty());
	QCOMPARE(model.state(), SpaceGameState::Playing);
}

void SpaceModelTest::storesOnlyTopNineHighScores()
{
	QTemporaryDir temporaryDir;
	QVERIFY(temporaryDir.isValid());

	SpaceHighScoreBoard defaultBoard;
	QVERIFY(!defaultBoard.storageFilePath().isEmpty());
	QVERIFY(defaultBoard.storageFilePath().contains(QStringLiteral("space_high_scores.json")));

	SpaceHighScoreBoard board(temporaryDir.filePath(QStringLiteral("space_high_scores.json")));
	QVERIFY(board.addEntry(QString(), 10));
	QCOMPARE(board.entries().first().name, QStringLiteral("anonymous"));
	QCOMPARE(board.entries().first().score, 10);
	board.clear();

	QVERIFY(board.addEntry(QStringLiteral("   "), 10));
	QCOMPARE(board.entries().first().name, QStringLiteral("anonymous"));
	board.clear();

	QVERIFY(!board.addEntry(QStringLiteral("minus"), -1));
	QVERIFY(!board.canRecord(-1));

	for (int score = 0; score < 10; ++score)
	{
		QVERIFY(board.addEntry(QStringLiteral("p%1").arg(score), score));
	}

	QCOMPARE(board.entries().size(), SpaceHighScoreBoard::maximumEntryCount());
	QCOMPARE(board.entries().first().score, 9);
	QCOMPARE(board.entries().last().score, 1);
	QVERIFY(!board.canRecord(0));

	QVERIFY(board.addEntry(QStringLiteral("winner"), 30));
	QCOMPARE(board.entries().size(), SpaceHighScoreBoard::maximumEntryCount());
	QCOMPARE(board.entries().first().name, QStringLiteral("winner"));
	QCOMPARE(board.entries().first().score, 30);
	QCOMPARE(board.entries().last().score, 2);
	QVERIFY(board.save());

	SpaceHighScoreBoard loadedBoard(board.storageFilePath());
	QVERIFY(loadedBoard.load());
	QCOMPARE(loadedBoard.entries().size(), SpaceHighScoreBoard::maximumEntryCount());
	QCOMPARE(loadedBoard.entries().first().name, QStringLiteral("winner"));
	QCOMPARE(loadedBoard.entries().last().score, 2);
}

void SpaceModelTest::writesSpaceCommandLineResult()
{
	QTemporaryDir temporaryDir;
	QVERIFY(temporaryDir.isValid());

	const QString inputFilePath = temporaryDir.filePath(QStringLiteral("space_input.json"));
	const QString outputFilePath = temporaryDir.filePath(QStringLiteral("space_output.json"));
	QVERIFY(WriteTextFile(inputFilePath, R"({
		"letters": "ABCDEFGHIJKLMNOPQRSTUVWXYZABCDEFGHIJKLMNOPQRSTUVWXYZ",
		"rewardWords": ["TELESCOPE"],
		"settings": {
			"maxVisibleEnemies": 3,
			"speedLevel": 3,
			"upgradeIntervalSeconds": 5,
			"rewardEnabled": true,
			"rewardWordMaximumLength": 9,
			"rewardWordSpeed": 118,
			"rewardDomain": "science"
		},
		"testGameDuration": 12,
		"tickMilliseconds": 50,
		"testConfig": {
			"combatRounds": 1,
			"lifeRounds": 1,
			"upgradeRewardRounds": 1
		}
	})"));

	SpaceTestRunner runner;
	QCOMPARE(runner.run(inputFilePath, outputFilePath), 0);

	const QJsonObject result = ReadJsonObject(outputFilePath);
	QVERIFY(!result.isEmpty());
	QVERIFY(result.value(QStringLiteral("allPassed")).toBool());
	QCOMPARE(result.value(QStringLiteral("gameName")).toString(), QStringLiteral("Space"));
	QCOMPARE(result.value(QStringLiteral("rounds")).toArray().size(), 3);

	const QJsonObject modeStats = result.value(QStringLiteral("modeStats")).toObject();
	QCOMPARE(modeStats.value(QStringLiteral("Combat")).toString(), QStringLiteral("1/1"));
	QCOMPARE(modeStats.value(QStringLiteral("Life")).toString(), QStringLiteral("1/1"));
	QCOMPARE(modeStats.value(QStringLiteral("UpgradeReward")).toString(), QStringLiteral("1/1"));

	const QJsonObject coverage = result.value(QStringLiteral("coverage")).toObject();
	QVERIFY(coverage.value(QStringLiteral("aircraft")).toBool());
	QVERIFY(coverage.value(QStringLiteral("meteor")).toBool());
	QVERIFY(coverage.value(QStringLiteral("bullet")).toBool());
	QVERIFY(coverage.value(QStringLiteral("life")).toBool());
	QVERIFY(coverage.value(QStringLiteral("upgrade")).toBool());
	QVERIFY(coverage.value(QStringLiteral("rewardWord")).toBool());

	const QJsonObject inputSummary = result.value(QStringLiteral("inputSequenceSummary")).toObject();
	QCOMPARE(inputSummary.value(QStringLiteral("wordProvider")).toString(), QStringLiteral("local-deterministic"));
	QVERIFY(!inputSummary.value(QStringLiteral("networkEnabled")).toBool());

	const QJsonObject settings = result.value(QStringLiteral("settings")).toObject();
	QVERIFY(settings.value(QStringLiteral("rewardEnabled")).toBool());
	QCOMPARE(settings.value(QStringLiteral("upgradeIntervalSeconds")).toInt(), 5);
	QCOMPARE(settings.value(QStringLiteral("rewardWordMaximumLength")).toInt(), 9);

	const QJsonArray rounds = result.value(QStringLiteral("rounds")).toArray();
	QCOMPARE(rounds.at(2).toObject().value(QStringLiteral("rewardWord")).toString(), QStringLiteral("TELESCOPE"));
}

void SpaceModelTest::commandLineDispatchesSpaceTestMode()
{
	QTemporaryDir temporaryDir;
	QVERIFY(temporaryDir.isValid());

	const QString inputFilePath = temporaryDir.filePath(QStringLiteral("space_cli_input.json"));
	const QString outputFilePath = temporaryDir.filePath(QStringLiteral("space_cli_output.json"));
	QVERIFY(WriteTextFile(inputFilePath, R"({
		"letters": "ABCDEFGHIJKLMNOPQRSTUVWXYZABCDEFGHIJKLMNOPQRSTUVWXYZ",
		"rewardWords": ["ION"],
		"settings": {
			"maxVisibleEnemies": 3,
			"speedLevel": 3,
			"upgradeIntervalSeconds": 5,
			"rewardEnabled": true,
			"rewardWordMaximumLength": 3
		},
		"testGameDuration": 8,
		"tickMilliseconds": 50,
		"testConfig": {
			"combatRounds": 1,
			"lifeRounds": 0,
			"upgradeRewardRounds": 0
		}
	})"));

	const QString executablePath = QFileInfo(QCoreApplication::applicationFilePath()).absoluteDir().filePath(
		TypegameExecutableName());
	QVERIFY2(QFileInfo::exists(executablePath), qPrintable(executablePath));

	QProcess process;
	process.setProgram(executablePath);
	process.setArguments(QStringList()
		<< QStringLiteral("space")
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
	QCOMPARE(result.value(QStringLiteral("gameName")).toString(), QStringLiteral("Space"));
}

void SpaceModelTest::rejectsInvalidSpaceCommandLineJson()
{
	QTemporaryDir temporaryDir;
	QVERIFY(temporaryDir.isValid());

	const QString inputFilePath = temporaryDir.filePath(QStringLiteral("invalid_space_input.json"));
	const QString outputFilePath = temporaryDir.filePath(QStringLiteral("invalid_space_output.json"));
	QVERIFY(WriteTextFile(inputFilePath, QByteArray("{ invalid json")));

	SpaceTestRunner runner;
	QCOMPARE(runner.run(inputFilePath, outputFilePath), 2);

	const QJsonObject result = ReadJsonObject(outputFilePath);
	QVERIFY(!result.value(QStringLiteral("allPassed")).toBool());
	const QJsonArray errors = result.value(QStringLiteral("errors")).toArray();
	QVERIFY(!errors.isEmpty());
	QVERIFY(errors.first().toString().contains(QStringLiteral("Invalid input JSON")));
}

void SpaceModelTest::rejectsMissingSpaceLetters()
{
	QTemporaryDir temporaryDir;
	QVERIFY(temporaryDir.isValid());

	const QString inputFilePath = temporaryDir.filePath(QStringLiteral("missing_space_letters_input.json"));
	const QString outputFilePath = temporaryDir.filePath(QStringLiteral("missing_space_letters_output.json"));
	QVERIFY(WriteTextFile(inputFilePath, R"({
		"rewardWords": ["BOOST"],
		"settings": {
			"maxVisibleEnemies": 3,
			"speedLevel": 3,
			"upgradeIntervalSeconds": 5,
			"rewardEnabled": true
		},
		"testConfig": {
			"combatRounds": 1,
			"lifeRounds": 0,
			"upgradeRewardRounds": 0
		}
	})"));

	SpaceTestRunner runner;
	QCOMPARE(runner.run(inputFilePath, outputFilePath), 2);

	const QJsonObject result = ReadJsonObject(outputFilePath);
	QVERIFY(!result.value(QStringLiteral("allPassed")).toBool());
	const QJsonArray errors = result.value(QStringLiteral("errors")).toArray();
	QVERIFY(!errors.isEmpty());
	QVERIFY(errors.first().toString().contains(QStringLiteral("letters")));
}

void SpaceModelTest::rejectsIncompatibleSpaceCommandLineSettings()
{
	QTemporaryDir temporaryDir;
	QVERIFY(temporaryDir.isValid());

	const QString inputFilePath = temporaryDir.filePath(QStringLiteral("incompatible_space_settings_input.json"));
	const QString outputFilePath = temporaryDir.filePath(QStringLiteral("incompatible_space_settings_output.json"));
	QVERIFY(WriteTextFile(inputFilePath, R"({
		"letters": "ABCDEFGHIJKLMNOPQRSTUVWXYZABCDEFGHIJKLMNOPQRSTUVWXYZ",
		"rewardWords": ["BOOST"],
		"settings": {
			"maxVisibleEnemies": 1,
			"speedLevel": 3,
			"upgradeIntervalSeconds": 5,
			"rewardEnabled": false
		},
		"testConfig": {
			"combatRounds": 1,
			"lifeRounds": 0,
			"upgradeRewardRounds": 1
		}
	})"));

	SpaceTestRunner runner;
	QCOMPARE(runner.run(inputFilePath, outputFilePath), 2);

	const QJsonObject result = ReadJsonObject(outputFilePath);
	QVERIFY(!result.value(QStringLiteral("allPassed")).toBool());
	const QJsonArray errors = result.value(QStringLiteral("errors")).toArray();

	bool rejectedLowEnemyCount = false;
	bool rejectedDisabledReward = false;
	for (const QJsonValue &error : errors)
	{
		rejectedLowEnemyCount = rejectedLowEnemyCount
			|| error.toString().contains(QStringLiteral("maxVisibleEnemies"));
		rejectedDisabledReward = rejectedDisabledReward
			|| error.toString().contains(QStringLiteral("rewardEnabled"));
	}

	QVERIFY(rejectedLowEnemyCount);
	QVERIFY(rejectedDisabledReward);
}

void SpaceModelTest::rejectsUnwritableSpaceCommandLineOutput()
{
	QTemporaryDir temporaryDir;
	QVERIFY(temporaryDir.isValid());

	const QString inputFilePath = temporaryDir.filePath(QStringLiteral("space_input.json"));
	QVERIFY(WriteTextFile(inputFilePath, R"({
		"letters": "ABCDEFGHIJKLMNOPQRSTUVWXYZABCDEFGHIJKLMNOPQRSTUVWXYZ",
		"rewardWords": ["ION"],
		"settings": {
			"maxVisibleEnemies": 3,
			"speedLevel": 3,
			"upgradeIntervalSeconds": 5,
			"rewardEnabled": true
		},
		"testConfig": {
			"combatRounds": 1,
			"lifeRounds": 0,
			"upgradeRewardRounds": 0
		}
	})"));

	SpaceTestRunner runner;
	QCOMPARE(runner.run(inputFilePath, temporaryDir.path()), 3);
}

} // namespace typegame

QTEST_MAIN(typegame::SpaceModelTest)

#include "space_model_test.moc"
