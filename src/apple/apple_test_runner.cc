#include "apple/apple_test_runner.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRandomGenerator>
#include <QTextStream>
#include <QVector>
#include <QtGlobal>

#include "apple/apple_letter_deck.h"
#include "apple/apple_model.h"

namespace typegame {
namespace {

const int gs_sceneWidth = 800;
const int gs_sceneHeight = 600;
const int gs_appleDrawSize = 72;
const int gs_minimumSpawnMargin = 20;
const int gs_defaultTickMilliseconds = 50;
const int gs_defaultInputIntervalMilliseconds = 250;

enum class TestRoundMode
{
	AllCorrect,
	WithErrors,
	AllWrong
};

struct AppleTestConfig
{
	int correctRounds = 1;
	int errorRounds = 1;
	int allWrongRounds = 1;
	int errorFrequency = 5;
	double errorToleranceRatioForWithErrors = 0.05;
};

struct AppleRunnerConfig
{
	QString letters;
	QString inputs;
	AppleSettings settings = AppleSettings::defaults();
	int testGameDuration = 30;
	int tickMilliseconds = gs_defaultTickMilliseconds;
	int inputIntervalMilliseconds = gs_defaultInputIntervalMilliseconds;
	quint32 randomSeed = 1;
	QVector<double> spawnPositions;
	QVector<double> speedFactors;
	AppleTestConfig testConfig;
};

struct RoundResult
{
	int round = 0;
	TestRoundMode mode = TestRoundMode::AllCorrect;
	bool passed = false;
	int spawned = 0;
	int correctInputs = 0;
	int expectedCorrectInputs = 0;
	int wrongInputs = 0;
	int expectedWrongInputs = 0;
	int successCount = 0;
	int expectedSuccessCount = 0;
	int failureCount = 0;
	int expectedFailureCount = 0;
	double accuracy = 0.0;
	double expectedAccuracy = 0.0;
	bool usedScriptedInputs = false;
	int scriptedInputsUsed = 0;
	QStringList errors;
};

QString ModeName(TestRoundMode mode)
{
	switch (mode)
	{
	case TestRoundMode::AllCorrect:
		return QStringLiteral("AllCorrect");
	case TestRoundMode::WithErrors:
		return QStringLiteral("WithErrors");
	case TestRoundMode::AllWrong:
		return QStringLiteral("AllWrong");
	}

	return QStringLiteral("Unknown");
}

QString RatioString(int actual, int expected)
{
	return QStringLiteral("%1/%2").arg(actual).arg(expected);
}

double AccuracyForCounts(int successCount, int failureCount)
{
	const int totalCount = successCount + failureCount;
	if (totalCount <= 0)
	{
		return 0.0;
	}

	return (static_cast<double>(successCount) / static_cast<double>(totalCount)) * 100.0;
}

QString AccuracyRatioString(double actualAccuracy, double expectedAccuracy)
{
	return QStringLiteral("%1/%2").arg(actualAccuracy, 0, 'f', 1).arg(expectedAccuracy, 0, 'f', 1);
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

double ReadDouble(const QJsonObject &object, const QStringList &keys, double defaultValue)
{
	for (const QString &key : keys)
	{
		if (object.contains(key) && object.value(key).isDouble())
		{
			return object.value(key).toDouble();
		}
	}

	return defaultValue;
}

QVector<double> ReadDoubleArray(const QJsonObject &object, const QString &key)
{
	QVector<double> values;
	if (!object.contains(key) || !object.value(key).isArray())
	{
		return values;
	}

	const QJsonArray array = object.value(key).toArray();
	values.reserve(array.size());
	for (const QJsonValue &value : array)
	{
		if (value.isDouble())
		{
			values.append(value.toDouble());
		}
	}

	return values;
}

AppleRunnerConfig ParseConfig(const QJsonObject &rootObject, QStringList *pErrors)
{
	AppleRunnerConfig config;
	config.letters = FilterLetters(rootObject.value(QStringLiteral("letters")).toString());
	if (config.letters.isEmpty())
	{
		pErrors->append(QStringLiteral("Input JSON must provide a non-empty alphabetic letters string."));
	}

	config.inputs = FilterLetters(rootObject.value(QStringLiteral("inputs")).toString());
	config.testGameDuration = qMax(1, rootObject.value(QStringLiteral("testGameDuration")).toInt(30));
	config.tickMilliseconds = qBound(10, rootObject.value(QStringLiteral("tickMilliseconds")).toInt(
		gs_defaultTickMilliseconds), 1000);
	config.inputIntervalMilliseconds = qBound(10, rootObject.value(QStringLiteral("inputIntervalMs")).toInt(
		gs_defaultInputIntervalMilliseconds), 5000);
	config.randomSeed = static_cast<quint32>(qMax(1, rootObject.value(QStringLiteral("randomSeed")).toInt(1)));
	config.spawnPositions = ReadDoubleArray(rootObject, QStringLiteral("spawnXs"));
	config.speedFactors = ReadDoubleArray(rootObject, QStringLiteral("speedFactors"));

	const QJsonObject settingsObject = rootObject.value(QStringLiteral("settings")).toObject();
	config.settings.level = ReadInt(settingsObject,
		{QStringLiteral("level"), QStringLiteral("speedLevel"), QStringLiteral("appleSpeed"), QStringLiteral("enemysSpeed")},
		config.settings.level);
	config.settings.maxVisibleApples = ReadInt(settingsObject,
		{QStringLiteral("maxVisibleApples"), QStringLiteral("applesNum"), QStringLiteral("appleNum"),
			QStringLiteral("enemysNum")},
		config.settings.maxVisibleApples);
	config.settings.targetSuccessCount = ReadInt(settingsObject,
		{QStringLiteral("targetSuccessCount"), QStringLiteral("targetApples"), QStringLiteral("passApples")},
		config.settings.targetSuccessCount);
	config.settings.failureLimit = ReadInt(settingsObject,
		{QStringLiteral("failureLimit"), QStringLiteral("failureCount"), QStringLiteral("lifeCount")},
		config.settings.failureLimit);
	config.settings.soundEnabled = ReadBool(settingsObject,
		{QStringLiteral("soundEnabled"), QStringLiteral("sound"), QStringLiteral("isSound")},
		config.settings.soundEnabled);
	config.settings.normalize();

	const QJsonObject testConfigObject = rootObject.value(QStringLiteral("testConfig")).toObject();
	config.testConfig.correctRounds = qMax(0, ReadInt(testConfigObject, {QStringLiteral("correctRounds")},
		config.testConfig.correctRounds));
	config.testConfig.errorRounds = qMax(0, ReadInt(testConfigObject, {QStringLiteral("errorRounds")},
		config.testConfig.errorRounds));
	config.testConfig.allWrongRounds = qMax(0, ReadInt(testConfigObject, {QStringLiteral("allWrongRounds")},
		config.testConfig.allWrongRounds));
	config.testConfig.errorFrequency = qMax(1, ReadInt(testConfigObject, {QStringLiteral("errorFrequency")},
		config.testConfig.errorFrequency));
	config.testConfig.errorToleranceRatioForWithErrors = qMax(0.0, ReadDouble(testConfigObject,
		{QStringLiteral("errorToleranceRatioForWithErrors")},
		config.testConfig.errorToleranceRatioForWithErrors));

	if (config.testConfig.correctRounds + config.testConfig.errorRounds + config.testConfig.allWrongRounds <= 0)
	{
		pErrors->append(QStringLiteral("At least one test round must be requested."));
	}

	return config;
}

QJsonObject SettingsToJson(const AppleSettings &settings)
{
	QJsonObject object;
	object.insert(QStringLiteral("level"), settings.level);
	object.insert(QStringLiteral("maxVisibleApples"), settings.maxVisibleApples);
	object.insert(QStringLiteral("targetSuccessCount"), settings.targetSuccessCount);
	object.insert(QStringLiteral("failureLimit"), settings.failureLimit);
	object.insert(QStringLiteral("soundEnabled"), settings.soundEnabled);
	return object;
}

double BaseFallSpeed(const AppleSettings &settings)
{
	return 84.0 + static_cast<double>(settings.level) * 18.0;
}

int SpawnIntervalMilliseconds(const AppleSettings &settings)
{
	return qMax(450, 1400 - settings.level * 85);
}

QChar WrongLetterFor(const AppleModel &model)
{
	for (ushort code = 'A'; code <= 'Z'; ++code)
	{
		bool isVisible = false;
		for (const AppleEntity &apple : model.apples())
		{
			if (apple.state == AppleEntityState::Falling && apple.letter == QChar(code))
			{
				isVisible = true;
				break;
			}
		}

		if (!isVisible)
		{
			return QChar(code);
		}
	}

	return QChar('1');
}

bool HasFallingAppleLetter(const AppleModel &model, QChar letter)
{
	const QChar normalizedLetter = letter.toUpper();
	for (const AppleEntity &apple : model.apples())
	{
		if (apple.state == AppleEntityState::Falling && apple.letter == normalizedLetter)
		{
			return true;
		}
	}

	return false;
}

QChar FirstFallingAppleLetter(const AppleModel &model)
{
	for (const AppleEntity &apple : model.apples())
	{
		if (apple.state == AppleEntityState::Falling)
		{
			return apple.letter;
		}
	}

	return QChar();
}

QChar NextConfiguredLetter(const AppleRunnerConfig &config, int *pLetterIndex, const QVector<QChar> &availableLetters)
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

double NextSpawnX(const AppleRunnerConfig &config, int spawnedCount, QRandomGenerator *pRandom)
{
	const double minX = gs_minimumSpawnMargin;
	const double maxX = gs_sceneWidth - gs_appleDrawSize - gs_minimumSpawnMargin;
	if (!config.spawnPositions.isEmpty())
	{
		return qBound(minX, config.spawnPositions.at(spawnedCount % config.spawnPositions.size()), maxX);
	}

	return minX + pRandom->bounded(static_cast<int>(maxX - minX + 1.0));
}

double NextSpeed(const AppleRunnerConfig &config, int spawnedCount, QRandomGenerator *pRandom)
{
	double factor = 1.0;
	if (!config.speedFactors.isEmpty())
	{
		factor = qBound(0.10, config.speedFactors.at(spawnedCount % config.speedFactors.size()), 5.0);
	}
	else
	{
		factor = static_cast<double>(pRandom->bounded(75, 126)) / 100.0;
	}

	return BaseFallSpeed(config.settings) * factor;
}

bool HasFallingApple(const AppleModel &model)
{
	return !FirstFallingAppleLetter(model).isNull();
}

void SpawnIfDue(const AppleRunnerConfig &config, AppleModel *pModel, int elapsedMilliseconds, int *pNextSpawnMilliseconds,
	int *pLetterIndex, int *pSpawnedCount, QRandomGenerator *pRandom)
{
	while (elapsedMilliseconds >= *pNextSpawnMilliseconds && pModel->canSpawn())
	{
		const QChar letter = NextConfiguredLetter(config, pLetterIndex, pModel->availableLetters());
		if (letter.isNull())
		{
			break;
		}

		const double x = NextSpawnX(config, *pSpawnedCount, pRandom);
		const double speed = NextSpeed(config, *pSpawnedCount, pRandom);
		if (pModel->spawnApple(x, -static_cast<double>(gs_appleDrawSize), speed, letter))
		{
			++(*pSpawnedCount);
		}

		*pNextSpawnMilliseconds += SpawnIntervalMilliseconds(config.settings);
	}
}

QChar GeneratedInputForMode(TestRoundMode mode, const AppleModel &model, const AppleTestConfig &testConfig,
	int generatedInputCount)
{
	if (!HasFallingApple(model))
	{
		return QChar();
	}

	if (mode == TestRoundMode::AllWrong)
	{
		return WrongLetterFor(model);
	}

	if (mode == TestRoundMode::WithErrors && generatedInputCount % testConfig.errorFrequency == 0)
	{
		return WrongLetterFor(model);
	}

	return FirstFallingAppleLetter(model);
}

RoundResult RunRound(const AppleRunnerConfig &config, TestRoundMode mode, int roundNumber)
{
	RoundResult result;
	result.round = roundNumber;
	result.mode = mode;
	result.usedScriptedInputs = !config.inputs.isEmpty();

	AppleModel model(config.settings);
	model.start();

	QRandomGenerator random(config.randomSeed + static_cast<quint32>(roundNumber * 97));
	int letterIndex = 0;
	int spawnedCount = 0;
	int nextSpawnMilliseconds = 0;
	int nextInputMilliseconds = 0;
	int generatedInputCount = 0;
	int scriptedInputIndex = 0;
	const int maxDurationMilliseconds = config.testGameDuration * 1000;

	for (int elapsedMilliseconds = 0; elapsedMilliseconds <= maxDurationMilliseconds
		&& model.state() != AppleGameState::End; elapsedMilliseconds += config.tickMilliseconds)
	{
		SpawnIfDue(config, &model, elapsedMilliseconds, &nextSpawnMilliseconds, &letterIndex, &spawnedCount, &random);

		if (elapsedMilliseconds >= nextInputMilliseconds && HasFallingApple(model))
		{
			QChar inputLetter;
			if (result.usedScriptedInputs)
			{
				if (scriptedInputIndex < config.inputs.size())
				{
					inputLetter = config.inputs.at(scriptedInputIndex++);
					++result.scriptedInputsUsed;
					if (HasFallingAppleLetter(model, inputLetter))
					{
						++result.expectedCorrectInputs;
					}
					else
					{
						++result.expectedWrongInputs;
					}
				}
			}
			else
			{
				++generatedInputCount;
				inputLetter = GeneratedInputForMode(mode, model, config.testConfig, generatedInputCount);
			}

			if (!inputLetter.isNull())
			{
				if (model.matchLetter(inputLetter))
				{
					++result.correctInputs;
				}
				else
				{
					++result.wrongInputs;
				}
			}

			nextInputMilliseconds += config.inputIntervalMilliseconds;
		}

		model.advance(static_cast<double>(config.tickMilliseconds) / 1000.0, gs_sceneHeight);
	}

	while (model.state() != AppleGameState::End && model.failureCount() >= model.settings().failureLimit)
	{
		model.advance(static_cast<double>(config.tickMilliseconds) / 1000.0, gs_sceneHeight);
	}

	result.spawned = spawnedCount;
	result.successCount = model.successCount();
	result.failureCount = model.failureCount();
	result.accuracy = model.accuracy();

	if (result.usedScriptedInputs)
	{
		result.expectedSuccessCount = result.expectedCorrectInputs;
		result.expectedFailureCount = result.failureCount;
		result.expectedAccuracy = AccuracyForCounts(result.expectedSuccessCount, result.expectedFailureCount);
		result.passed = result.correctInputs == result.expectedCorrectInputs
			&& result.wrongInputs == result.expectedWrongInputs
			&& result.successCount == result.expectedSuccessCount;
	}
	else if (mode == TestRoundMode::AllCorrect)
	{
		result.expectedCorrectInputs = config.settings.targetSuccessCount;
		result.expectedWrongInputs = 0;
		result.expectedSuccessCount = config.settings.targetSuccessCount;
		result.expectedFailureCount = 0;
		result.expectedAccuracy = 100.0;
		result.passed = result.successCount >= config.settings.targetSuccessCount
			&& result.failureCount == 0
			&& result.wrongInputs == 0;
	}
	else if (mode == TestRoundMode::WithErrors)
	{
		const int expectedWrongInputs = generatedInputCount / config.testConfig.errorFrequency;
		const int toleratedDelta = qMax(1, static_cast<int>(static_cast<double>(qMax(1, expectedWrongInputs))
			* config.testConfig.errorToleranceRatioForWithErrors));
		result.expectedWrongInputs = expectedWrongInputs;
		result.expectedCorrectInputs = qMax(0, generatedInputCount - expectedWrongInputs);
		result.expectedSuccessCount = result.correctInputs;
		result.expectedFailureCount = result.failureCount;
		result.expectedAccuracy = AccuracyForCounts(result.expectedSuccessCount, result.expectedFailureCount);
		result.passed = result.successCount >= config.settings.targetSuccessCount
			&& qAbs(result.wrongInputs - expectedWrongInputs) <= toleratedDelta;
	}
	else
	{
		result.expectedCorrectInputs = 0;
		result.expectedWrongInputs = result.wrongInputs;
		result.expectedSuccessCount = 0;
		result.expectedFailureCount = result.failureCount;
		result.expectedAccuracy = AccuracyForCounts(result.expectedSuccessCount, result.expectedFailureCount);
		result.passed = result.successCount == 0 && result.correctInputs == 0 && result.wrongInputs > 0
			&& result.failureCount > 0;
	}

	if (!result.passed)
	{
		result.errors.append(QStringLiteral("%1 round did not meet expected Apple test invariants.")
			.arg(ModeName(mode)));
	}

	return result;
}

QJsonObject RoundToJson(const RoundResult &round)
{
	QJsonObject comparison;
	comparison.insert(QStringLiteral("correctInputs"), RatioString(round.correctInputs, round.expectedCorrectInputs));
	comparison.insert(QStringLiteral("wrongInputs"), RatioString(round.wrongInputs, round.expectedWrongInputs));
	comparison.insert(QStringLiteral("success"), RatioString(round.successCount, round.expectedSuccessCount));
	comparison.insert(QStringLiteral("failure"), RatioString(round.failureCount, round.expectedFailureCount));
	comparison.insert(QStringLiteral("accuracy"), AccuracyRatioString(round.accuracy, round.expectedAccuracy));

	QJsonArray errors;
	for (const QString &error : round.errors)
	{
		errors.append(error);
	}

	QJsonObject object;
	object.insert(QStringLiteral("round"), round.round);
	object.insert(QStringLiteral("mode"), ModeName(round.mode));
	object.insert(QStringLiteral("passed"), round.passed);
	object.insert(QStringLiteral("spawned"), round.spawned);
	object.insert(QStringLiteral("successCount"), round.successCount);
	object.insert(QStringLiteral("failureCount"), round.failureCount);
	object.insert(QStringLiteral("accuracy"), round.accuracy);
	object.insert(QStringLiteral("inputSource"), round.usedScriptedInputs ? QStringLiteral("scripted") : QStringLiteral("generated"));
	object.insert(QStringLiteral("scriptedInputsUsed"), round.scriptedInputsUsed);
	object.insert(QStringLiteral("missed"), round.failureCount);
	object.insert(QStringLiteral("comparison"), comparison);
	object.insert(QStringLiteral("errors"), errors);
	return object;
}

void AddRounds(const AppleRunnerConfig &config, TestRoundMode mode, int count, int *pRoundNumber,
	QVector<RoundResult> *pRounds)
{
	for (int index = 0; index < count; ++index)
	{
		pRounds->append(RunRound(config, mode, *pRoundNumber));
		++(*pRoundNumber);
	}
}

QString ModeStatsString(TestRoundMode mode, const QVector<RoundResult> &rounds)
{
	int passedCount = 0;
	int totalCount = 0;
	for (const RoundResult &round : rounds)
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

QJsonObject BuildResultJson(const AppleRunnerConfig &config, const QVector<RoundResult> &rounds,
	const QStringList &topLevelErrors)
{
	int passedCount = 0;
	QJsonArray roundArray;
	QJsonArray errors;
	for (const RoundResult &round : rounds)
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
	modeStats.insert(ModeName(TestRoundMode::AllCorrect), ModeStatsString(TestRoundMode::AllCorrect, rounds));
	modeStats.insert(ModeName(TestRoundMode::WithErrors), ModeStatsString(TestRoundMode::WithErrors, rounds));
	modeStats.insert(ModeName(TestRoundMode::AllWrong), ModeStatsString(TestRoundMode::AllWrong, rounds));

	QJsonObject inputSummary;
	inputSummary.insert(QStringLiteral("letters"), config.letters.size());
	inputSummary.insert(QStringLiteral("inputs"), config.inputs.size());
	inputSummary.insert(QStringLiteral("spawnPositions"), config.spawnPositions.size());
	inputSummary.insert(QStringLiteral("speedFactors"), config.speedFactors.size());
	inputSummary.insert(QStringLiteral("randomSeed"), static_cast<int>(config.randomSeed));

	QJsonObject object;
	object.insert(QStringLiteral("allPassed"), errors.isEmpty() && passedCount == rounds.size());
	object.insert(QStringLiteral("gameName"), QStringLiteral("Apple"));
	object.insert(QStringLiteral("modeStats"), modeStats);
	object.insert(QStringLiteral("result"), QStringLiteral("%1/%2 passed").arg(passedCount).arg(rounds.size()));
	object.insert(QStringLiteral("testDuration"), config.testGameDuration);
	object.insert(QStringLiteral("settings"), SettingsToJson(config.settings));
	object.insert(QStringLiteral("inputSequenceSummary"), inputSummary);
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

	file.write(QJsonDocument(object).toJson(QJsonDocument::Indented));
	file.write("\n");
	return true;
}

void PrintConfigSummary(const AppleRunnerConfig &config)
{
	QTextStream out(stdout);
	out << "Apple Test Runner\n";
	out << "Loaded " << config.letters.size() << " letters from config\n";
	out << "Loaded " << config.inputs.size() << " scripted inputs from config\n";
	out << "Loaded testGameDuration: " << config.testGameDuration << " seconds\n";
	out << "Loaded level: " << config.settings.level << "\n";
	out << "Loaded maxVisibleApples: " << config.settings.maxVisibleApples << "\n";
	out << "Loaded targetSuccessCount: " << config.settings.targetSuccessCount << "\n";
	out << "Loaded failureLimit: " << config.settings.failureLimit << "\n";
	out << "Loaded correctRounds: " << config.testConfig.correctRounds << "\n";
	out << "Loaded errorRounds: " << config.testConfig.errorRounds << "\n";
	out << "Loaded allWrongRounds: " << config.testConfig.allWrongRounds << "\n";
	out << "Loaded errorFrequency: " << config.testConfig.errorFrequency << "\n";
	out << "Loaded randomSeed: " << config.randomSeed << "\n";
	out.flush();
}

} // namespace

int AppleTestRunner::run(const QString &inputFilePath, const QString &outputFilePath) const
{
	QTextStream out(stdout);
	out << "Launching Apple game in test mode...\n";
	out << "Using config file: " << inputFilePath << "\n";
	out << "Using output file: " << outputFilePath << "\n";
	out.flush();

	QStringList errors;
	QJsonObject rootObject;
	if (!ReadJsonFile(inputFilePath, &rootObject, &errors))
	{
		AppleRunnerConfig emptyConfig;
		QStringList writeErrors;
		WriteJsonFile(outputFilePath, BuildResultJson(emptyConfig, {}, errors), &writeErrors);
		for (const QString &error : writeErrors)
		{
			errors.append(error);
		}
		return 2;
	}

	const AppleRunnerConfig config = ParseConfig(rootObject, &errors);
	if (!errors.isEmpty())
	{
		QStringList writeErrors;
		WriteJsonFile(outputFilePath, BuildResultJson(config, {}, errors), &writeErrors);
		return 2;
	}

	PrintConfigSummary(config);

	QVector<RoundResult> rounds;
	int roundNumber = 1;
	AddRounds(config, TestRoundMode::AllCorrect, config.testConfig.correctRounds, &roundNumber, &rounds);
	AddRounds(config, TestRoundMode::WithErrors, config.testConfig.errorRounds, &roundNumber, &rounds);
	AddRounds(config, TestRoundMode::AllWrong, config.testConfig.allWrongRounds, &roundNumber, &rounds);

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

	out << "Apple test result: " << resultObject.value(QStringLiteral("result")).toString() << "\n";
	out << "All passed: " << (resultObject.value(QStringLiteral("allPassed")).toBool() ? "true" : "false") << "\n";
	out.flush();

	return resultObject.value(QStringLiteral("allPassed")).toBool() ? 0 : 1;
}

} // namespace typegame
