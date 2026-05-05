#include "space/space_test_runner.h"

#include <QByteArray>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QTextStream>
#include <QVector>
#include <QtGlobal>

#include "space/space_model.h"
#include "space/word_provider.h"

namespace typegame {
namespace {

const int gs_sceneWidth = 800;
const int gs_sceneHeight = 600;
const int gs_aircraftDrawWidth = 78;
const int gs_aircraftDrawHeight = 58;
const int gs_meteorDrawSize = 64;
const int gs_defaultTickMilliseconds = 50;
const int gs_defaultTestDurationSeconds = 12;

enum class SpaceTestRoundMode
{
	Combat,
	Life,
	UpgradeReward
};

struct SpaceTestConfig
{
	int combatRounds = 1;
	int lifeRounds = 1;
	int upgradeRewardRounds = 1;
};

struct SpaceRunnerConfig
{
	QString letters;
	QStringList rewardWords;
	SpaceSettings settings = SpaceSettings::defaults();
	int sceneWidth = gs_sceneWidth;
	int sceneHeight = gs_sceneHeight;
	int testGameDuration = gs_defaultTestDurationSeconds;
	int tickMilliseconds = gs_defaultTickMilliseconds;
	quint32 randomSeed = 1;
	SpaceTestConfig testConfig;
};

struct SpaceRoundResult
{
	int round = 0;
	SpaceTestRoundMode mode = SpaceTestRoundMode::Combat;
	bool passed = false;
	int spawnedAircraft = 0;
	int spawnedMeteors = 0;
	int bulletsFired = 0;
	int destroyedEnemies = 0;
	int lifeDamage = 0;
	int difficultyUpgrades = 0;
	int rewardWordsCompleted = 0;
	int advancedRewardLetters = 0;
	int suppressedWrongInputs = 0;
	int wrongInputs = 0;
	int score = 0;
	int life = 18;
	int difficultyLevel = 1;
	int currentSpeedLevel = 1;
	QString rewardWord;
	QStringList errors;
};

QString ModeName(SpaceTestRoundMode mode)
{
	switch (mode)
	{
	case SpaceTestRoundMode::Combat:
		return QStringLiteral("Combat");
	case SpaceTestRoundMode::Life:
		return QStringLiteral("Life");
	case SpaceTestRoundMode::UpgradeReward:
		return QStringLiteral("UpgradeReward");
	}

	return QStringLiteral("Unknown");
}

QString RatioString(int actual, int expected)
{
	return QStringLiteral("%1/%2").arg(actual).arg(expected);
}

QString FilterLetters(const QString &letters)
{
	QString filteredLetters;
	for (const QChar character : letters)
	{
		if (character.isLetter())
		{
			filteredLetters.append(character.toUpper());
		}
	}

	return filteredLetters;
}

QStringList DefaultRewardWords(int maximumLength)
{
	const QStringList candidates = QStringList()
		<< QStringLiteral("ION")
		<< QStringLiteral("NOVA")
		<< QStringLiteral("LASER")
		<< QStringLiteral("ORBIT")
		<< QStringLiteral("BOOST")
		<< QStringLiteral("SHIELD");
	QStringList words;
	for (const QString &candidate : candidates)
	{
		const QString word = NormalizeRewardWord(candidate, maximumLength);
		if (!word.isEmpty() && !words.contains(word))
		{
			words.append(word);
		}
	}

	return words;
}

QStringList FilterRewardWords(const QJsonValue &value, int maximumLength)
{
	QStringList words;
	if (value.isArray())
	{
		const QJsonArray array = value.toArray();
		for (const QJsonValue &item : array)
		{
			const QString word = NormalizeRewardWord(item.toString(), maximumLength);
			if (!word.isEmpty() && !words.contains(word))
			{
				words.append(word);
			}
		}
	}
	else
	{
		const QRegularExpression separatorExpression(QStringLiteral("[,;\\s]+"));
		const QStringList rawWords = value.toString().split(separatorExpression, Qt::SkipEmptyParts);
		for (const QString &rawWord : rawWords)
		{
			const QString word = NormalizeRewardWord(rawWord, maximumLength);
			if (!word.isEmpty() && !words.contains(word))
			{
				words.append(word);
			}
		}
	}

	if (words.isEmpty())
	{
		words = DefaultRewardWords(maximumLength);
	}

	return words;
}

bool ReadJsonFile(const QString &filePath, QJsonObject *pObject, QStringList *pErrors)
{
	QFile file(filePath);
	if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
	{
		pErrors->append(QStringLiteral("Failed to open input file: %1").arg(file.errorString()));
		return false;
	}

	QJsonParseError parseError;
	const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
	if (parseError.error != QJsonParseError::NoError)
	{
		pErrors->append(QStringLiteral("Invalid input JSON: %1 at offset %2")
			.arg(parseError.errorString())
			.arg(parseError.offset));
		return false;
	}

	if (!document.isObject())
	{
		pErrors->append(QStringLiteral("Input JSON root must be an object."));
		return false;
	}

	*pObject = document.object();
	return true;
}

int ReadInt(const QJsonObject &object, const QStringList &keys, int defaultValue)
{
	for (const QString &key : keys)
	{
		if (object.contains(key) && object.value(key).isDouble())
		{
			return object.value(key).toInt();
		}
	}

	return defaultValue;
}

bool ReadBool(const QJsonObject &object, const QStringList &keys, bool defaultValue)
{
	for (const QString &key : keys)
	{
		if (object.contains(key) && object.value(key).isBool())
		{
			return object.value(key).toBool();
		}
	}

	return defaultValue;
}

QString ReadString(const QJsonObject &object, const QStringList &keys, const QString &defaultValue)
{
	for (const QString &key : keys)
	{
		if (object.contains(key) && object.value(key).isString())
		{
			return object.value(key).toString();
		}
	}

	return defaultValue;
}

SpaceSettings ParseSettings(const QJsonObject &settingsObject)
{
	SpaceSettings settings = SpaceSettings::defaults();
	settings.maxVisibleEnemies = ReadInt(settingsObject,
		{QStringLiteral("maxVisibleEnemies"), QStringLiteral("enemyCount"), QStringLiteral("enemysNum")},
		settings.maxVisibleEnemies);
	settings.speedLevel = ReadInt(settingsObject,
		{QStringLiteral("speedLevel"), QStringLiteral("enemySpeed"), QStringLiteral("enemysSpeed")},
		settings.speedLevel);
	settings.upgradeIntervalSeconds = ReadInt(settingsObject,
		{QStringLiteral("upgradeIntervalSeconds"), QStringLiteral("upgradeInterval"), QStringLiteral("upgradeTime")},
		settings.upgradeIntervalSeconds);
	settings.rewardEnabled = ReadBool(settingsObject,
		{QStringLiteral("rewardEnabled"), QStringLiteral("rewardMode"), QStringLiteral("isReward")},
		settings.rewardEnabled);
	settings.hitScoreBase = ReadInt(settingsObject, {QStringLiteral("hitScoreBase")}, settings.hitScoreBase);
	settings.hitScoreDifficultyBonus = ReadInt(settingsObject,
		{QStringLiteral("hitScoreDifficultyBonus")},
		settings.hitScoreDifficultyBonus);
	settings.wrongInputPenalty = ReadInt(settingsObject,
		{QStringLiteral("wrongInputPenalty")},
		settings.wrongInputPenalty);
	settings.rewardIntervalSeconds = ReadInt(settingsObject,
		{QStringLiteral("rewardIntervalSeconds")},
		settings.rewardIntervalSeconds);
	settings.rewardWordMaximumLength = ReadInt(settingsObject,
		{QStringLiteral("rewardWordMaximumLength"), QStringLiteral("maximumRewardWordLength")},
		settings.rewardWordMaximumLength);
	settings.rewardWordSpeed = ReadInt(settingsObject,
		{QStringLiteral("rewardWordSpeed")},
		settings.rewardWordSpeed);
	settings.rewardDomain = ReadString(settingsObject,
		{QStringLiteral("rewardDomain"), QStringLiteral("domain")},
		settings.rewardDomain);
	settings.normalize();
	return settings;
}

SpaceRunnerConfig ParseConfig(const QJsonObject &rootObject, QStringList *pErrors)
{
	SpaceRunnerConfig config;
	config.letters = FilterLetters(rootObject.value(QStringLiteral("letters")).toString());
	if (config.letters.isEmpty())
	{
		pErrors->append(QStringLiteral("Input JSON must provide a non-empty alphabetic letters string."));
	}

	config.testGameDuration = qMax(1, rootObject.value(QStringLiteral("testGameDuration")).toInt(
		gs_defaultTestDurationSeconds));
	config.tickMilliseconds = qBound(10, rootObject.value(QStringLiteral("tickMilliseconds")).toInt(
		gs_defaultTickMilliseconds), 1000);
	config.randomSeed = static_cast<quint32>(qMax(1, rootObject.value(QStringLiteral("randomSeed")).toInt(1)));
	config.settings = ParseSettings(rootObject.value(QStringLiteral("settings")).toObject());
	config.rewardWords = FilterRewardWords(rootObject.value(QStringLiteral("rewardWords")),
		config.settings.rewardWordMaximumLength);

	const QJsonObject sceneObject = rootObject.value(QStringLiteral("scene")).toObject();
	config.sceneWidth = qMax(320, ReadInt(sceneObject, {QStringLiteral("width")},
		rootObject.value(QStringLiteral("sceneWidth")).toInt(gs_sceneWidth)));
	config.sceneHeight = qMax(240, ReadInt(sceneObject, {QStringLiteral("height")},
		rootObject.value(QStringLiteral("sceneHeight")).toInt(gs_sceneHeight)));

	const QJsonObject testConfigObject = rootObject.value(QStringLiteral("testConfig")).toObject();
	config.testConfig.combatRounds = qMax(0, ReadInt(testConfigObject,
		{QStringLiteral("combatRounds")},
		config.testConfig.combatRounds));
	config.testConfig.lifeRounds = qMax(0, ReadInt(testConfigObject,
		{QStringLiteral("lifeRounds")},
		config.testConfig.lifeRounds));
	config.testConfig.upgradeRewardRounds = qMax(0, ReadInt(testConfigObject,
		{QStringLiteral("upgradeRewardRounds"), QStringLiteral("rewardRounds")},
		config.testConfig.upgradeRewardRounds));

	if (config.testConfig.combatRounds + config.testConfig.lifeRounds
		+ config.testConfig.upgradeRewardRounds <= 0)
	{
		pErrors->append(QStringLiteral("At least one Space test round must be requested."));
	}
	if (config.testConfig.combatRounds > 0 && config.settings.maxVisibleEnemies < 2)
	{
		pErrors->append(QStringLiteral("Combat rounds require maxVisibleEnemies >= 2."));
	}
	if (config.testConfig.upgradeRewardRounds > 0 && !config.settings.rewardEnabled)
	{
		pErrors->append(QStringLiteral("UpgradeReward rounds require rewardEnabled true."));
	}

	return config;
}

QJsonObject SettingsToJson(const SpaceSettings &settings)
{
	QJsonObject object;
	object.insert(QStringLiteral("maxVisibleEnemies"), settings.maxVisibleEnemies);
	object.insert(QStringLiteral("speedLevel"), settings.speedLevel);
	object.insert(QStringLiteral("upgradeIntervalSeconds"), settings.upgradeIntervalSeconds);
	object.insert(QStringLiteral("rewardEnabled"), settings.rewardEnabled);
	object.insert(QStringLiteral("hitScoreBase"), settings.hitScoreBase);
	object.insert(QStringLiteral("hitScoreDifficultyBonus"), settings.hitScoreDifficultyBonus);
	object.insert(QStringLiteral("wrongInputPenalty"), settings.wrongInputPenalty);
	object.insert(QStringLiteral("rewardIntervalSeconds"), settings.rewardIntervalSeconds);
	object.insert(QStringLiteral("rewardWordMaximumLength"), settings.rewardWordMaximumLength);
	object.insert(QStringLiteral("rewardWordSpeed"), settings.rewardWordSpeed);
	object.insert(QStringLiteral("rewardDomain"), settings.rewardDomain);
	return object;
}

QChar NextConfiguredLetter(const SpaceRunnerConfig &config, int *pLetterIndex, const QVector<QChar> &availableLetters)
{
	if (config.letters.isEmpty() || availableLetters.isEmpty())
	{
		return QChar();
	}

	for (int attempt = 0; attempt < config.letters.size(); ++attempt)
	{
		const QChar letter = config.letters.at(*pLetterIndex % config.letters.size()).toUpper();
		++(*pLetterIndex);
		if (availableLetters.contains(letter))
		{
			return letter;
		}
	}

	return QChar();
}

QString NextRewardWord(const SpaceRunnerConfig &config, int *pRewardWordIndex)
{
	if (config.rewardWords.isEmpty())
	{
		return QStringLiteral("BOOST");
	}

	const QString word = config.rewardWords.at(*pRewardWordIndex % config.rewardWords.size());
	++(*pRewardWordIndex);
	return word;
}

int MaxSimulationSteps(const SpaceRunnerConfig &config)
{
	return qMax(1, config.testGameDuration * 1000 / config.tickMilliseconds);
}

void AppendRoundFailure(SpaceRoundResult *pResult, const QString &message)
{
	if (pResult != nullptr)
	{
		pResult->errors.append(message);
	}
}

void FillCommonResultState(const SpaceModel &model, SpaceRoundResult *pResult)
{
	if (pResult == nullptr)
	{
		return;
	}

	pResult->score = model.score();
	pResult->life = model.life();
	pResult->difficultyLevel = model.difficultyLevel();
	pResult->currentSpeedLevel = model.currentSpeedLevel();
}

SpaceRoundResult RunCombatRound(const SpaceRunnerConfig &config, int roundNumber)
{
	SpaceRoundResult result;
	result.round = roundNumber;
	result.mode = SpaceTestRoundMode::Combat;

	SpaceSettings settings = config.settings;
	settings.normalize();

	SpaceModel model(settings);
	model.start();
	int letterIndex = (roundNumber - 1) * 7;

	const QChar aircraftLetter = NextConfiguredLetter(config, &letterIndex, model.availableLetters());
	if (aircraftLetter.isNull())
	{
		AppendRoundFailure(&result, QStringLiteral("No deterministic aircraft letter available."));
		FillCommonResultState(model, &result);
		return result;
	}

	const SpacePlayerShip ship = model.playerShip();
	const double aircraftX = qBound(0.0, ship.x + ship.width / 2.0 - gs_aircraftDrawWidth / 2.0,
		static_cast<double>(config.sceneWidth - gs_aircraftDrawWidth));
	if (model.spawnEnemy(SpaceEnemyType::Aircraft, aircraftX, 340.0, gs_aircraftDrawWidth,
		gs_aircraftDrawHeight, 1.0, 40.0, 180.0, 260.0, aircraftLetter))
	{
		++result.spawnedAircraft;
	}
	else
	{
		AppendRoundFailure(&result, QStringLiteral("Failed to spawn deterministic aircraft."));
	}

	const QChar meteorLetter = NextConfiguredLetter(config, &letterIndex, model.availableLetters());
	if (meteorLetter.isNull())
	{
		AppendRoundFailure(&result, QStringLiteral("No deterministic meteor letter available."));
		FillCommonResultState(model, &result);
		return result;
	}

	double meteorStartY = 0.0;
	if (model.spawnEnemy(SpaceEnemyType::Meteor, 80.0, -static_cast<double>(gs_meteorDrawSize), gs_meteorDrawSize,
		gs_meteorDrawSize, 30.0, 0.0, 0.0, 0.0, meteorLetter))
	{
		++result.spawnedMeteors;
		meteorStartY = model.enemies().last().y;
	}
	else
	{
		AppendRoundFailure(&result, QStringLiteral("Failed to spawn deterministic meteor."));
	}

	const SpaceInputResult inputResult = model.handleKey(aircraftLetter);
	if (inputResult.bulletFired)
	{
		++result.bulletsFired;
	}
	else
	{
		AppendRoundFailure(&result, QStringLiteral("Combat round did not fire a guided bullet."));
	}

	bool meteorMovedDown = false;
	for (int step = 0; step < MaxSimulationSteps(config); ++step)
	{
		model.advance(static_cast<double>(config.tickMilliseconds) / 1000.0,
			config.sceneWidth, config.sceneHeight);
		for (const SpaceEnemy &enemy : model.enemies())
		{
			if (enemy.type == SpaceEnemyType::Meteor && enemy.y > meteorStartY)
			{
				meteorMovedDown = true;
			}
		}
		if (model.score() > 0)
		{
			result.destroyedEnemies = 1;
			break;
		}
	}

	if (!meteorMovedDown)
	{
		AppendRoundFailure(&result, QStringLiteral("Meteor did not move downward during combat round."));
	}
	if (model.score() <= 0)
	{
		AppendRoundFailure(&result, QStringLiteral("Guided bullet did not destroy the aircraft in time."));
	}
	if (model.life() != model.maxLife())
	{
		AppendRoundFailure(&result, QStringLiteral("Combat round unexpectedly changed life."));
	}

	FillCommonResultState(model, &result);
	result.passed = result.errors.isEmpty();
	return result;
}

SpaceRoundResult RunLifeRound(const SpaceRunnerConfig &config, int roundNumber)
{
	SpaceRoundResult result;
	result.round = roundNumber;
	result.mode = SpaceTestRoundMode::Life;

	SpaceSettings settings = config.settings;
	settings.normalize();

	SpaceModel model(settings);
	model.start();
	int letterIndex = (roundNumber - 1) * 11;

	const QChar meteorLetter = NextConfiguredLetter(config, &letterIndex, model.availableLetters());
	if (meteorLetter.isNull())
	{
		AppendRoundFailure(&result, QStringLiteral("No deterministic collision meteor letter available."));
		FillCommonResultState(model, &result);
		return result;
	}

	const SpacePlayerShip ship = model.playerShip();
	if (model.spawnEnemy(SpaceEnemyType::Meteor, ship.x + 8.0, ship.y + 8.0, gs_meteorDrawSize,
		gs_meteorDrawSize, 1.0, 0.0, 0.0, 0.0, meteorLetter))
	{
		++result.spawnedMeteors;
	}
	else
	{
		AppendRoundFailure(&result, QStringLiteral("Failed to spawn life-test meteor."));
	}

	const int previousLife = model.life();
	model.advance(0.01, config.sceneWidth, config.sceneHeight);
	result.lifeDamage = previousLife - model.life();
	if (result.lifeDamage != 1)
	{
		AppendRoundFailure(&result, QStringLiteral("Collision did not deduct exactly one life."));
	}
	if (model.state() != SpaceGameState::Playing)
	{
		AppendRoundFailure(&result, QStringLiteral("Single collision should not end the game."));
	}
	model.advance(1.0, config.sceneWidth, config.sceneHeight);

	FillCommonResultState(model, &result);
	result.passed = result.errors.isEmpty();
	return result;
}

SpaceRoundResult RunUpgradeRewardRound(const SpaceRunnerConfig &config, int roundNumber)
{
	SpaceRoundResult result;
	result.round = roundNumber;
	result.mode = SpaceTestRoundMode::UpgradeReward;

	SpaceSettings settings = config.settings;
	settings.normalize();

	SpaceModel model(settings);
	model.start();
	int letterIndex = (roundNumber - 1) * 13;
	int rewardWordIndex = roundNumber - 1;

	const QChar damageLetter = NextConfiguredLetter(config, &letterIndex, model.availableLetters());
	if (damageLetter.isNull())
	{
		AppendRoundFailure(&result, QStringLiteral("No deterministic damage letter available."));
		FillCommonResultState(model, &result);
		return result;
	}

	const SpacePlayerShip ship = model.playerShip();
	if (model.spawnEnemy(SpaceEnemyType::Meteor, ship.x + 8.0, ship.y + 8.0, gs_meteorDrawSize,
		gs_meteorDrawSize, 1.0, 0.0, 0.0, 0.0, damageLetter))
	{
		++result.spawnedMeteors;
	}
	model.advance(0.01, config.sceneWidth, config.sceneHeight);
	result.lifeDamage = model.maxLife() - model.life();
	model.advance(1.0, config.sceneWidth, config.sceneHeight);

	const int previousDifficulty = model.difficultyLevel();
	model.advance(static_cast<double>(settings.upgradeIntervalSeconds) + 0.1,
		config.sceneWidth, config.sceneHeight);
	result.difficultyUpgrades = model.difficultyLevel() - previousDifficulty;

	result.rewardWord = NextRewardWord(config, &rewardWordIndex);
	if (!model.spawnRewardWord(result.rewardWord, config.sceneWidth, config.sceneHeight))
	{
		AppendRoundFailure(&result, QStringLiteral("Failed to spawn deterministic local reward word."));
	}

	const QChar arbitrationLetter = result.rewardWord.isEmpty() ? QChar() : result.rewardWord.at(0);
	if (!arbitrationLetter.isNull())
	{
		if (model.spawnEnemy(SpaceEnemyType::Aircraft, 120.0, -static_cast<double>(gs_aircraftDrawHeight),
			gs_aircraftDrawWidth, gs_aircraftDrawHeight, 1.0, 20.0, 160.0, 240.0, arbitrationLetter))
		{
			++result.spawnedAircraft;
		}
	}

	for (const QChar character : result.rewardWord)
	{
		const SpaceInputResult inputResult = model.handleKey(character);
		if (inputResult.advancedRewardWord)
		{
			++result.advancedRewardLetters;
		}
		if (inputResult.completedRewardWord)
		{
			++result.rewardWordsCompleted;
		}
		if (inputResult.bulletFired)
		{
			++result.bulletsFired;
		}
		if (inputResult.suppressedWrongInput)
		{
			++result.suppressedWrongInputs;
		}
		if (inputResult.wrongInput)
		{
			++result.wrongInputs;
		}
	}

	if (result.lifeDamage < 1)
	{
		AppendRoundFailure(&result, QStringLiteral("Reward round did not set up pre-reward life damage."));
	}
	if (result.difficultyUpgrades < 1)
	{
		AppendRoundFailure(&result, QStringLiteral("Upgrade countdown did not increase difficulty."));
	}
	if (result.advancedRewardLetters != result.rewardWord.size() || result.rewardWordsCompleted != 1)
	{
		AppendRoundFailure(&result, QStringLiteral("Reward word was not completed by deterministic input."));
	}
	if (model.life() != model.maxLife())
	{
		AppendRoundFailure(&result, QStringLiteral("Completing reward word did not restore life to maximum."));
	}
	if (result.bulletsFired < 1)
	{
		AppendRoundFailure(&result, QStringLiteral("Reward/enemy arbitration did not fire a bullet."));
	}
	if (result.suppressedWrongInputs < 1)
	{
		AppendRoundFailure(&result, QStringLiteral("Reward-only input did not suppress wrong-input penalty."));
	}
	if (result.wrongInputs != 0)
	{
		AppendRoundFailure(&result, QStringLiteral("Reward round generated a wrong input penalty."));
	}

	FillCommonResultState(model, &result);
	result.passed = result.errors.isEmpty();
	return result;
}

QJsonObject RoundToJson(const SpaceRoundResult &round)
{
	QJsonArray errors;
	for (const QString &error : round.errors)
	{
		errors.append(error);
	}

	QJsonObject comparison;
	if (round.mode == SpaceTestRoundMode::Combat)
	{
		comparison.insert(QStringLiteral("aircraft"), RatioString(round.spawnedAircraft, 1));
		comparison.insert(QStringLiteral("meteor"), RatioString(round.spawnedMeteors, 1));
		comparison.insert(QStringLiteral("bulletsFired"), RatioString(round.bulletsFired, 1));
		comparison.insert(QStringLiteral("destroyedEnemies"), RatioString(round.destroyedEnemies, 1));
	}
	else if (round.mode == SpaceTestRoundMode::Life)
	{
		comparison.insert(QStringLiteral("lifeDamage"), RatioString(round.lifeDamage, 1));
		comparison.insert(QStringLiteral("meteor"), RatioString(round.spawnedMeteors, 1));
	}
	else
	{
		comparison.insert(QStringLiteral("difficultyUpgrades"), RatioString(round.difficultyUpgrades, 1));
		comparison.insert(QStringLiteral("rewardWordsCompleted"), RatioString(round.rewardWordsCompleted, 1));
		comparison.insert(QStringLiteral("advancedRewardLetters"),
			RatioString(round.advancedRewardLetters, round.rewardWord.size()));
		comparison.insert(QStringLiteral("rewardArbitrationBullets"), RatioString(round.bulletsFired, 1));
	}

	QJsonObject object;
	object.insert(QStringLiteral("round"), round.round);
	object.insert(QStringLiteral("mode"), ModeName(round.mode));
	object.insert(QStringLiteral("passed"), round.passed);
	object.insert(QStringLiteral("spawnedAircraft"), round.spawnedAircraft);
	object.insert(QStringLiteral("spawnedMeteors"), round.spawnedMeteors);
	object.insert(QStringLiteral("bulletsFired"), round.bulletsFired);
	object.insert(QStringLiteral("destroyedEnemies"), round.destroyedEnemies);
	object.insert(QStringLiteral("lifeDamage"), round.lifeDamage);
	object.insert(QStringLiteral("difficultyUpgrades"), round.difficultyUpgrades);
	object.insert(QStringLiteral("rewardWordsCompleted"), round.rewardWordsCompleted);
	object.insert(QStringLiteral("advancedRewardLetters"), round.advancedRewardLetters);
	object.insert(QStringLiteral("suppressedWrongInputs"), round.suppressedWrongInputs);
	object.insert(QStringLiteral("wrongInputs"), round.wrongInputs);
	object.insert(QStringLiteral("score"), round.score);
	object.insert(QStringLiteral("life"), round.life);
	object.insert(QStringLiteral("difficultyLevel"), round.difficultyLevel);
	object.insert(QStringLiteral("currentSpeedLevel"), round.currentSpeedLevel);
	object.insert(QStringLiteral("rewardWord"), round.rewardWord);
	object.insert(QStringLiteral("wordProvider"), QStringLiteral("local-deterministic"));
	object.insert(QStringLiteral("networkEnabled"), false);
	object.insert(QStringLiteral("comparison"), comparison);
	object.insert(QStringLiteral("errors"), errors);
	return object;
}

void AddRounds(const SpaceRunnerConfig &config, SpaceTestRoundMode mode, int count, int *pRoundNumber,
	QVector<SpaceRoundResult> *pRounds)
{
	for (int index = 0; index < count; ++index)
	{
		if (mode == SpaceTestRoundMode::Combat)
		{
			pRounds->append(RunCombatRound(config, *pRoundNumber));
		}
		else if (mode == SpaceTestRoundMode::Life)
		{
			pRounds->append(RunLifeRound(config, *pRoundNumber));
		}
		else
		{
			pRounds->append(RunUpgradeRewardRound(config, *pRoundNumber));
		}
		++(*pRoundNumber);
	}
}

QString ModeStatsString(SpaceTestRoundMode mode, const QVector<SpaceRoundResult> &rounds)
{
	int passedCount = 0;
	int totalCount = 0;
	for (const SpaceRoundResult &round : rounds)
	{
		if (round.mode == mode)
		{
			++totalCount;
			if (round.passed)
			{
				++passedCount;
			}
		}
	}

	return RatioString(passedCount, totalCount);
}

QJsonObject BuildCoverageJson(const QVector<SpaceRoundResult> &rounds)
{
	bool aircraft = false;
	bool meteor = false;
	bool bullet = false;
	bool life = false;
	bool upgrade = false;
	bool rewardWord = false;
	for (const SpaceRoundResult &round : rounds)
	{
		aircraft = aircraft || round.spawnedAircraft > 0;
		meteor = meteor || round.spawnedMeteors > 0;
		bullet = bullet || round.bulletsFired > 0;
		life = life || round.lifeDamage > 0;
		upgrade = upgrade || round.difficultyUpgrades > 0;
		rewardWord = rewardWord || round.rewardWordsCompleted > 0;
	}

	QJsonObject object;
	object.insert(QStringLiteral("aircraft"), aircraft);
	object.insert(QStringLiteral("meteor"), meteor);
	object.insert(QStringLiteral("bullet"), bullet);
	object.insert(QStringLiteral("life"), life);
	object.insert(QStringLiteral("upgrade"), upgrade);
	object.insert(QStringLiteral("rewardWord"), rewardWord);
	return object;
}

QJsonObject BuildResultJson(const SpaceRunnerConfig &config, const QVector<SpaceRoundResult> &rounds,
	const QStringList &topLevelErrors)
{
	int passedCount = 0;
	QJsonArray roundArray;
	QJsonArray errors;
	for (const SpaceRoundResult &round : rounds)
	{
		if (round.passed)
		{
			++passedCount;
		}
		for (const QString &error : round.errors)
		{
			errors.append(error);
		}
		roundArray.append(RoundToJson(round));
	}

	for (const QString &error : topLevelErrors)
	{
		errors.append(error);
	}

	QJsonObject modeStats;
	modeStats.insert(ModeName(SpaceTestRoundMode::Combat), ModeStatsString(SpaceTestRoundMode::Combat, rounds));
	modeStats.insert(ModeName(SpaceTestRoundMode::Life), ModeStatsString(SpaceTestRoundMode::Life, rounds));
	modeStats.insert(ModeName(SpaceTestRoundMode::UpgradeReward),
		ModeStatsString(SpaceTestRoundMode::UpgradeReward, rounds));

	QJsonObject inputSummary;
	inputSummary.insert(QStringLiteral("letters"), config.letters.size());
	inputSummary.insert(QStringLiteral("rewardWords"), config.rewardWords.size());
	inputSummary.insert(QStringLiteral("randomSeed"), static_cast<int>(config.randomSeed));
	inputSummary.insert(QStringLiteral("wordProvider"), QStringLiteral("local-deterministic"));
	inputSummary.insert(QStringLiteral("networkEnabled"), false);

	QJsonObject scene;
	scene.insert(QStringLiteral("width"), config.sceneWidth);
	scene.insert(QStringLiteral("height"), config.sceneHeight);

	QJsonObject object;
	object.insert(QStringLiteral("allPassed"), errors.isEmpty() && passedCount == rounds.size());
	object.insert(QStringLiteral("gameName"), QStringLiteral("Space"));
	object.insert(QStringLiteral("modeStats"), modeStats);
	object.insert(QStringLiteral("result"), QStringLiteral("%1/%2 passed").arg(passedCount).arg(rounds.size()));
	object.insert(QStringLiteral("testDuration"), config.testGameDuration);
	object.insert(QStringLiteral("settings"), SettingsToJson(config.settings));
	object.insert(QStringLiteral("scene"), scene);
	object.insert(QStringLiteral("inputSequenceSummary"), inputSummary);
	object.insert(QStringLiteral("coverage"), BuildCoverageJson(rounds));
	object.insert(QStringLiteral("rounds"), roundArray);
	object.insert(QStringLiteral("errors"), errors);
	return object;
}

bool WriteJsonFile(const QString &filePath, const QJsonObject &object, QStringList *pErrors)
{
	QFileInfo fileInfo(filePath);
	if (!fileInfo.absoluteDir().exists() && !QDir().mkpath(fileInfo.absolutePath()))
	{
		pErrors->append(QStringLiteral("Failed to create output directory: %1").arg(fileInfo.absolutePath()));
		return false;
	}

	QFile file(filePath);
	if (!file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate))
	{
		pErrors->append(QStringLiteral("Failed to open output file: %1").arg(file.errorString()));
		return false;
	}

	QByteArray content = QJsonDocument(object).toJson(QJsonDocument::Indented);
	content.append('\n');
	const qint64 bytesWritten = file.write(content);
	if (bytesWritten != content.size())
	{
		pErrors->append(QStringLiteral("Failed to write complete output file: %1").arg(file.errorString()));
		return false;
	}
	if (!file.flush())
	{
		pErrors->append(QStringLiteral("Failed to flush output file: %1").arg(file.errorString()));
		return false;
	}

	return true;
}

void PrintConfigSummary(const SpaceRunnerConfig &config)
{
	QTextStream out(stdout);
	out << "Space Test Runner\n";
	out << "Loaded " << config.letters.size() << " letters from config\n";
	out << "Loaded " << config.rewardWords.size() << " deterministic reward words from config\n";
	out << "Loaded testGameDuration: " << config.testGameDuration << " seconds\n";
	out << "Loaded maxVisibleEnemies: " << config.settings.maxVisibleEnemies << "\n";
	out << "Loaded speedLevel: " << config.settings.speedLevel << "\n";
	out << "Loaded upgradeIntervalSeconds: " << config.settings.upgradeIntervalSeconds << "\n";
	out << "Loaded rewardEnabled: " << (config.settings.rewardEnabled ? "true" : "false") << "\n";
	out << "Loaded combatRounds: " << config.testConfig.combatRounds << "\n";
	out << "Loaded lifeRounds: " << config.testConfig.lifeRounds << "\n";
	out << "Loaded upgradeRewardRounds: " << config.testConfig.upgradeRewardRounds << "\n";
	out << "Word provider: local-deterministic\n";
	out << "Network LLM enabled: false\n";
	out.flush();
}

} // namespace

int SpaceTestRunner::run(const QString &inputFilePath, const QString &outputFilePath) const
{
	QTextStream out(stdout);
	out << "Launching Space game in test mode...\n";
	out << "Using config file: " << inputFilePath << "\n";
	out << "Using output file: " << outputFilePath << "\n";
	out.flush();

	QStringList errors;
	QJsonObject rootObject;
	if (!ReadJsonFile(inputFilePath, &rootObject, &errors))
	{
		SpaceRunnerConfig emptyConfig;
		QStringList writeErrors;
		if (!WriteJsonFile(outputFilePath, BuildResultJson(emptyConfig, {}, errors), &writeErrors))
		{
			for (const QString &error : writeErrors)
			{
				out << error << "\n";
			}
			out.flush();
			return 3;
		}
		return 2;
	}

	const SpaceRunnerConfig config = ParseConfig(rootObject, &errors);
	if (!errors.isEmpty())
	{
		QStringList writeErrors;
		if (!WriteJsonFile(outputFilePath, BuildResultJson(config, {}, errors), &writeErrors))
		{
			for (const QString &error : writeErrors)
			{
				out << error << "\n";
			}
			out.flush();
			return 3;
		}
		return 2;
	}

	PrintConfigSummary(config);

	QVector<SpaceRoundResult> rounds;
	int roundNumber = 1;
	AddRounds(config, SpaceTestRoundMode::Combat, config.testConfig.combatRounds, &roundNumber, &rounds);
	AddRounds(config, SpaceTestRoundMode::Life, config.testConfig.lifeRounds, &roundNumber, &rounds);
	AddRounds(config, SpaceTestRoundMode::UpgradeReward, config.testConfig.upgradeRewardRounds, &roundNumber, &rounds);

	const QJsonObject resultObject = BuildResultJson(config, rounds, {});
	QStringList writeErrors;
	if (!WriteJsonFile(outputFilePath, resultObject, &writeErrors))
	{
		for (const QString &error : writeErrors)
		{
			out << error << "\n";
		}
		out.flush();
		return 3;
	}

	out << "Space test result: " << resultObject.value(QStringLiteral("result")).toString() << "\n";
	out << "All passed: " << (resultObject.value(QStringLiteral("allPassed")).toBool() ? "true" : "false") << "\n";
	out.flush();

	return resultObject.value(QStringLiteral("allPassed")).toBool() ? 0 : 1;
}

} // namespace typegame
