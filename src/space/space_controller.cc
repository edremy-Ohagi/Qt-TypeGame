#include "space/space_controller.h"

#include <cmath>

#include <QDebug>
#include <QSet>
#include <QTimer>
#include <QtGlobal>

#include "common/core/random_source.h"

namespace typegame {
namespace {

constexpr int gs_frameIntervalMilliseconds = 16;
constexpr int gs_aircraftDrawWidth = 78;
constexpr int gs_aircraftDrawHeight = 58;
constexpr int gs_meteorDrawSize = 64;
constexpr int gs_shipDrawWidth = 82;
constexpr int gs_shipDrawHeight = 62;
constexpr int gs_spawnMargin = 24;
constexpr double gs_aircraftSpawnCenterExclusionRatio = 0.32;
constexpr double gs_aircraftSpawnMinimumCenterExclusion = 116.0;
constexpr double gs_aircraftSpawnMaximumCenterExclusion = 170.0;
constexpr double gs_aircraftOscillationRangeRatio = 0.26;
constexpr double gs_aircraftMinimumOscillationRange = 130.0;
constexpr double gs_aircraftMaximumOscillationRange = 220.0;
constexpr int gs_rewardWordPrefetchTargetCount = 3;
constexpr int gs_recentRewardWordLimit = 24;
constexpr int gs_rewardProviderWarmupDelayMilliseconds = 220;
constexpr int gs_rewardProviderWarmupRetryMilliseconds = 1000;

QVector<SpaceEnemyType> EnemyTypeDeckItems()
{
	return QVector<SpaceEnemyType>()
		<< SpaceEnemyType::Aircraft
		<< SpaceEnemyType::Aircraft
		<< SpaceEnemyType::Aircraft
		<< SpaceEnemyType::Aircraft
		<< SpaceEnemyType::Aircraft
		<< SpaceEnemyType::Meteor;
}

double SmoothSpeedFactor(int speedLevel)
{
	const double level = static_cast<double>(qBound(1, speedLevel, 10));
	const double highLevel = qMax(0.0, level - 3.0);
	return level + std::pow(highLevel, 1.45) * 0.40;
}

QSet<int> ExplodingEnemyIds(const QVector<SpaceEnemy> &enemies)
{
	QSet<int> ids;
	for (const SpaceEnemy &enemy : enemies)
	{
		if (enemy.state == SpaceEnemyState::Exploding)
		{
			ids.insert(enemy.id);
		}
	}

	return ids;
}

bool HasNewExplodingEnemy(const QSet<int> &previousIds, const QVector<SpaceEnemy> &enemies)
{
	for (const SpaceEnemy &enemy : enemies)
	{
		if (enemy.state == SpaceEnemyState::Exploding && !previousIds.contains(enemy.id))
		{
			return true;
		}
	}

	return false;
}

} // namespace

SpaceController::SpaceController(QObject *pParent)
	: QObject(pParent)
	, m_model()
	, m_pFrameTimer(new QTimer(this))
	, m_pSpawnTimer(new QTimer(this))
	, m_pRewardTimer(new QTimer(this))
	, m_pRewardProviderWarmupTimer(new QTimer(this))
	, m_pRemoteWordProvider(nullptr)
	, m_pLocalWordProvider(nullptr)
	, m_elapsedTimer()
	, m_sceneSize(800, 600)
	, m_letterDeck()
	, m_spawnLaneDeck(8, 3)
	, m_enemyTypeDeck(3)
	, m_rewardDomainDeck(3)
	, m_spawnCount(0)
	, m_wordRequestPending(false)
	, m_prefetchRequestPending(false)
	, m_pendingWordRequest()
	, m_pendingPrefetchRequest()
	, m_cachedRemoteRewardWords()
	, m_recentRewardWords()
{
	m_enemyTypeDeck.reset(EnemyTypeDeckItems());
	m_rewardDomainDeck.reset(RewardDomainIds(false).toVector());

	m_pFrameTimer->setInterval(gs_frameIntervalMilliseconds);
	m_pFrameTimer->setTimerType(Qt::PreciseTimer);
	connect(m_pFrameTimer, &QTimer::timeout, this, [this]()
	{
		updateFrame();
	});

	connect(m_pSpawnTimer, &QTimer::timeout, this, [this]()
	{
		spawnEnemy();
	});

	m_pRewardTimer->setSingleShot(false);
	connect(m_pRewardTimer, &QTimer::timeout, this, [this]()
	{
		requestRewardWord();
	});

	m_pRewardProviderWarmupTimer->setSingleShot(true);
	connect(m_pRewardProviderWarmupTimer, &QTimer::timeout, this, [this]()
	{
		warmUpRewardProviders();
	});
	scheduleRewardProviderWarmup(gs_rewardProviderWarmupDelayMilliseconds);
}

SpaceController::~SpaceController() = default;

const SpaceModel &SpaceController::model() const
{
	return m_model;
}

int SpaceController::aircraftDrawWidth() const
{
	return gs_aircraftDrawWidth;
}

int SpaceController::aircraftDrawHeight() const
{
	return gs_aircraftDrawHeight;
}

int SpaceController::meteorDrawSize() const
{
	return gs_meteorDrawSize;
}

int SpaceController::shipDrawWidth() const
{
	return gs_shipDrawWidth;
}

int SpaceController::shipDrawHeight() const
{
	return gs_shipDrawHeight;
}

void SpaceController::setSceneSize(const QSize &sceneSize)
{
	m_sceneSize = sceneSize;
	if (m_model.state() == SpaceGameState::Initial)
	{
		m_model.reset(m_sceneSize.width(), m_sceneSize.height());
		emit sceneChanged();
	}
}

void SpaceController::setSettings(const SpaceSettings &settings)
{
	const SpaceSettings previousSettings = m_model.settings();
	m_model.setSettings(settings);
	const SpaceSettings currentSettings = m_model.settings();
	if (previousSettings.rewardEnabled != currentSettings.rewardEnabled
		|| previousSettings.rewardDomain != currentSettings.rewardDomain
		|| previousSettings.rewardWordMaximumLength != currentSettings.rewardWordMaximumLength)
	{
		clearRewardWordCache();
		m_rewardDomainDeck.reset(RewardDomainIds(false).toVector());
	}

	if (m_pSpawnTimer->isActive())
	{
		m_pSpawnTimer->setInterval(spawnIntervalMilliseconds());
	}
	if (m_pRewardTimer->isActive())
	{
		m_pRewardTimer->setInterval(m_model.settings().rewardIntervalSeconds * 1000);
	}
	if (!m_model.settings().rewardEnabled)
	{
		m_pRewardTimer->stop();
		m_wordRequestPending = false;
		m_prefetchRequestPending = false;
		m_pendingWordRequest = WordProviderRequest();
		m_pendingPrefetchRequest = WordProviderRequest();
	}
	else if (m_model.state() == SpaceGameState::Playing && m_pFrameTimer->isActive() && !m_pRewardTimer->isActive())
	{
		m_pRewardTimer->start(m_model.settings().rewardIntervalSeconds * 1000);
	}
	else if (m_model.settings().rewardEnabled && m_model.state() != SpaceGameState::Playing)
	{
		scheduleRewardProviderWarmup(gs_rewardProviderWarmupDelayMilliseconds);
	}
	prefetchRewardWords();
	emit sceneChanged();
}

void SpaceController::startGame()
{
	stopTimers();
	m_model.reset(m_sceneSize.width(), m_sceneSize.height());
	m_model.start();
	m_letterDeck.reset();
	m_spawnLaneDeck.reset();
	m_enemyTypeDeck.reset(EnemyTypeDeckItems());
	m_rewardDomainDeck.reset(RewardDomainIds(false).toVector());
	m_spawnCount = 0;
	m_wordRequestPending = false;
	m_prefetchRequestPending = false;
	m_pendingWordRequest = WordProviderRequest();
	m_pendingPrefetchRequest = WordProviderRequest();
	m_cachedRemoteRewardWords.clear();
	startTimers();

	const int initialEnemyCount = qMin(m_model.settings().maxVisibleEnemies, 3);
	for (int index = 0; index < initialEnemyCount; ++index)
	{
		spawnEnemy(false);
	}

	emit sceneChanged();
}

void SpaceController::resetGame()
{
	stopTimers();
	m_model.reset(m_sceneSize.width(), m_sceneSize.height());
	m_letterDeck.reset();
	m_spawnLaneDeck.reset();
	m_enemyTypeDeck.reset(EnemyTypeDeckItems());
	m_rewardDomainDeck.reset(RewardDomainIds(false).toVector());
	m_spawnCount = 0;
	m_wordRequestPending = false;
	m_prefetchRequestPending = false;
	m_pendingWordRequest = WordProviderRequest();
	m_pendingPrefetchRequest = WordProviderRequest();
	m_cachedRemoteRewardWords.clear();
	scheduleRewardProviderWarmup(gs_rewardProviderWarmupDelayMilliseconds);
	emit sceneChanged();
}

void SpaceController::pauseGame()
{
	if (m_model.state() != SpaceGameState::Playing)
	{
		return;
	}

	stopTimers();
	m_model.pause();
	scheduleRewardProviderWarmup(0);
	emit sceneChanged();
}

void SpaceController::resumeGame()
{
	if (m_model.state() != SpaceGameState::Paused)
	{
		return;
	}

	m_model.resume();
	startTimers();
	prefetchRewardWords();
	emit sceneChanged();
}

void SpaceController::endGame()
{
	stopTimers();
	m_model.end();
	scheduleRewardProviderWarmup(gs_rewardProviderWarmupDelayMilliseconds);
	emit sceneChanged();
}

SpaceInputResult SpaceController::handleKey(QChar letter)
{
	const SpaceInputResult result = m_model.handleKey(letter);
	if (result.bulletFired)
	{
		emit bulletFired();
	}
	if (result.matchedEnemy || result.wrongInput || result.advancedRewardWord || result.completedRewardWord)
	{
		emit sceneChanged();
	}

	return result;
}

void SpaceController::startTimers()
{
	m_elapsedTimer.restart();
	m_pFrameTimer->start();
	m_pSpawnTimer->start(spawnIntervalMilliseconds());
	if (m_model.settings().rewardEnabled)
	{
		m_pRewardTimer->start(m_model.settings().rewardIntervalSeconds * 1000);
	}
}

void SpaceController::stopTimers()
{
	m_pFrameTimer->stop();
	m_pSpawnTimer->stop();
	m_pRewardTimer->stop();
}

void SpaceController::updateFrame()
{
	if (m_model.state() != SpaceGameState::Playing)
	{
		return;
	}

	double elapsedSeconds = static_cast<double>(gs_frameIntervalMilliseconds) / 1000.0;
	if (m_elapsedTimer.isValid())
	{
		elapsedSeconds = qMin(0.10, static_cast<double>(m_elapsedTimer.restart()) / 1000.0);
	}
	else
	{
		m_elapsedTimer.restart();
	}

	const int previousDifficultyLevel = m_model.difficultyLevel();
	const int previousLife = m_model.life();
	const QSet<int> previousExplodingEnemyIds = ExplodingEnemyIds(m_model.enemies());
	m_model.advance(elapsedSeconds, m_sceneSize.width(), m_sceneSize.height());
	if (m_model.difficultyLevel() > previousDifficultyLevel)
	{
		emit difficultyUpgraded();
	}
	if (m_model.life() < previousLife || HasNewExplodingEnemy(previousExplodingEnemyIds, m_model.enemies()))
	{
		emit enemyExplosionStarted();
	}
	const int interval = spawnIntervalMilliseconds();
	if (m_pSpawnTimer->interval() != interval)
	{
		m_pSpawnTimer->setInterval(interval);
	}

	if (m_model.state() == SpaceGameState::End)
	{
		stopTimers();
		emit sceneChanged();
		emit gameFinished();
		return;
	}

	emit sceneChanged();
}

void SpaceController::spawnEnemy(bool notifyView)
{
	if (!m_model.canSpawnEnemy() || m_sceneSize.width() <= 0 || m_sceneSize.height() <= 0)
	{
		return;
	}

	const SpaceEnemyType type = nextEnemyType();
	const int enemyWidth = (type == SpaceEnemyType::Aircraft) ? gs_aircraftDrawWidth : gs_meteorDrawSize;
	const int enemyHeight = (type == SpaceEnemyType::Aircraft) ? gs_aircraftDrawHeight : gs_meteorDrawSize;
	const double centerX = static_cast<double>(m_sceneSize.width()) / 2.0;
	int minX = gs_spawnMargin;
	int maxX = qMax(minX, m_sceneSize.width() - enemyWidth - gs_spawnMargin);
	QVector<SpawnLaneRange> spawnRanges;
	if (type == SpaceEnemyType::Aircraft)
	{
		const double centerExclusion = qBound(gs_aircraftSpawnMinimumCenterExclusion,
			static_cast<double>(m_sceneSize.width()) * gs_aircraftSpawnCenterExclusionRatio,
			gs_aircraftSpawnMaximumCenterExclusion);
		const int baseMinX = minX;
		const int baseMaxX = maxX;
		const int leftMaxX = qMin(baseMaxX,
			static_cast<int>(std::floor(centerX - centerExclusion - static_cast<double>(enemyWidth) / 2.0)));
		const int rightMinX = qMax(baseMinX,
			static_cast<int>(std::ceil(centerX + centerExclusion - static_cast<double>(enemyWidth) / 2.0)));
		const bool canSpawnLeft = baseMinX <= leftMaxX;
		const bool canSpawnRight = rightMinX <= baseMaxX;
		if (canSpawnLeft)
		{
			spawnRanges.append({baseMinX, leftMaxX});
		}
		if (canSpawnRight)
		{
			spawnRanges.append({rightMinX, baseMaxX});
		}
	}
	if (spawnRanges.isEmpty())
	{
		spawnRanges.append({minX, maxX});
	}
	const int x = (maxX == minX && spawnRanges.size() == 1) ? minX : m_spawnLaneDeck.nextPosition(spawnRanges,
		RandomSource::generate(), RandomSource::generate());
	const double horizontalSpeedCap = aircraftHorizontalSpeedCap();
	const double initialHorizontalVelocity = (static_cast<double>(x) + static_cast<double>(enemyWidth) / 2.0 < centerX)
		? horizontalSpeedCap * 0.70
		: -horizontalSpeedCap * 0.70;
	const double verticalSpeed = (type == SpaceEnemyType::Aircraft) ? aircraftVerticalSpeed() : meteorVerticalSpeed();
	const double horizontalVelocity = (type == SpaceEnemyType::Aircraft) ? initialHorizontalVelocity : 0.0;
	const double horizontalAcceleration = (type == SpaceEnemyType::Aircraft) ? aircraftHorizontalAcceleration() : 0.0;
	const QChar letter = nextSpawnLetter();
	if (letter.isNull())
	{
		return;
	}

	if (m_model.spawnEnemy(type, static_cast<double>(x), -static_cast<double>(enemyHeight),
		static_cast<double>(enemyWidth), static_cast<double>(enemyHeight), verticalSpeed, horizontalVelocity,
		horizontalSpeedCap, horizontalAcceleration, letter))
	{
		++m_spawnCount;
		if (notifyView)
		{
			emit enemySpawned(type);
			emit sceneChanged();
		}
	}
}

void SpaceController::requestRewardWord()
{
	if (m_model.state() != SpaceGameState::Playing || !m_model.settings().rewardEnabled
		|| m_model.rewardWord().active || m_wordRequestPending)
	{
		return;
	}

	m_pendingWordRequest = rewardWordRequest();
	if (spawnCachedRewardWord())
	{
		prefetchRewardWords();
		return;
	}

	m_wordRequestPending = true;
	requestLocalRewardWord();
	prefetchRewardWords();
}

void SpaceController::requestLocalRewardWord()
{
	if (!ensureLocalWordProvider())
	{
		m_wordRequestPending = false;
		return;
	}

	m_pLocalWordProvider->requestWord(m_pendingWordRequest);
}

void SpaceController::prefetchRewardWords()
{
	if (!m_model.settings().rewardEnabled || m_model.state() == SpaceGameState::Initial
		|| m_model.state() == SpaceGameState::End || m_prefetchRequestPending
		|| m_cachedRemoteRewardWords.size() >= gs_rewardWordPrefetchTargetCount)
	{
		return;
	}
	if (m_pRemoteWordProvider == nullptr)
	{
		scheduleRewardProviderWarmup(gs_rewardProviderWarmupDelayMilliseconds);
		return;
	}
	if (!ensureRemoteWordProvider() || !m_pRemoteWordProvider->isConfigured())
	{
		return;
	}

	m_pendingPrefetchRequest = rewardWordRequest();
	m_prefetchRequestPending = true;
	m_pRemoteWordProvider->requestWord(m_pendingPrefetchRequest);
}

void SpaceController::scheduleRewardProviderWarmup(int delayMilliseconds)
{
	if (!m_model.settings().rewardEnabled || m_pRewardProviderWarmupTimer->isActive())
	{
		return;
	}

	m_pRewardProviderWarmupTimer->start(qMax(0, delayMilliseconds));
}

void SpaceController::warmUpRewardProviders()
{
	if (!m_model.settings().rewardEnabled)
	{
		return;
	}

	if (m_model.state() == SpaceGameState::Playing)
	{
		ensureLocalWordProvider();
		scheduleRewardProviderWarmup(gs_rewardProviderWarmupRetryMilliseconds);
		return;
	}

	ensureLocalWordProvider();
	ensureRemoteWordProvider();
}

bool SpaceController::ensureRemoteWordProvider()
{
	if (m_pRemoteWordProvider != nullptr)
	{
		return true;
	}

	m_pRemoteWordProvider = new SiliconFlowWordProvider(SiliconFlowConfig::fromDefaultLocations(), this);
	connect(m_pRemoteWordProvider, &WordProvider::wordReady, this, [this](const QString &word)
	{
		handleRemoteRewardWordReady(word);
	});
	connect(m_pRemoteWordProvider, &WordProvider::wordFailed, this, [this](const QString &reason)
	{
		handleRemoteRewardWordFailed(reason);
	});
	return true;
}

bool SpaceController::ensureLocalWordProvider()
{
	if (m_pLocalWordProvider != nullptr)
	{
		return true;
	}

	m_pLocalWordProvider = new LocalWordProvider(this);
	connect(m_pLocalWordProvider, &WordProvider::wordReady, this, [this](const QString &word)
	{
		handleLocalRewardWordReady(word);
	});
	connect(m_pLocalWordProvider, &WordProvider::wordFailed, this, [this](const QString &reason)
	{
		handleLocalRewardWordFailed(reason);
	});
	return true;
}

bool SpaceController::spawnCachedRewardWord()
{
	while (!m_cachedRemoteRewardWords.isEmpty())
	{
		const QString word = m_cachedRemoteRewardWords.takeFirst();
		if (m_model.spawnRewardWord(word, m_sceneSize.width(), m_sceneSize.height()))
		{
			rememberRewardWord(word);
			emit rewardWordSpawned();
			emit sceneChanged();
			return true;
		}
	}

	return false;
}

void SpaceController::clearRewardWordCache()
{
	m_cachedRemoteRewardWords.clear();
	m_prefetchRequestPending = false;
	m_pendingPrefetchRequest = WordProviderRequest();
}

void SpaceController::rememberRewardWord(const QString &word)
{
	const QString normalizedWord = NormalizeRewardWord(word, m_model.settings().rewardWordMaximumLength);
	if (normalizedWord.isEmpty())
	{
		return;
	}

	m_recentRewardWords.removeAll(normalizedWord);
	m_recentRewardWords.append(normalizedWord);
	while (m_recentRewardWords.size() > gs_recentRewardWordLimit)
	{
		m_recentRewardWords.removeFirst();
	}
}

QStringList SpaceController::rewardWordExclusions() const
{
	QStringList excludedWords = m_recentRewardWords;
	if (m_model.rewardWord().active)
	{
		excludedWords.append(m_model.rewardWord().word);
	}
	excludedWords += m_cachedRemoteRewardWords;
	excludedWords.removeDuplicates();
	return excludedWords;
}

bool SpaceController::rewardPrefetchRequestStillMatchesSettings() const
{
	if (!m_model.settings().rewardEnabled || m_model.state() == SpaceGameState::Initial
		|| m_model.state() == SpaceGameState::End)
	{
		return false;
	}

	const QString configuredDomain = NormalizeRewardDomain(m_model.settings().rewardDomain);
	const QString requestDomain = NormalizeRewardDomain(m_pendingPrefetchRequest.domain);
	return configuredDomain == QStringLiteral("random") || requestDomain == configuredDomain;
}

void SpaceController::handleRemoteRewardWordReady(const QString &word)
{
	if (!m_prefetchRequestPending)
	{
		return;
	}

	m_prefetchRequestPending = false;
	if (!rewardPrefetchRequestStillMatchesSettings())
	{
		return;
	}

	const QString normalizedWord = NormalizeRewardWord(word, m_model.settings().rewardWordMaximumLength);
	if (!normalizedWord.isEmpty() && !m_cachedRemoteRewardWords.contains(normalizedWord)
		&& !m_recentRewardWords.contains(normalizedWord)
		&& (!m_model.rewardWord().active || m_model.rewardWord().word != normalizedWord))
	{
		if (m_wordRequestPending && m_model.state() == SpaceGameState::Playing && !m_model.rewardWord().active
			&& m_model.spawnRewardWord(normalizedWord, m_sceneSize.width(), m_sceneSize.height()))
		{
			m_wordRequestPending = false;
			rememberRewardWord(normalizedWord);
			emit rewardWordSpawned();
			emit sceneChanged();
			prefetchRewardWords();
			return;
		}

		m_cachedRemoteRewardWords.append(normalizedWord);
	}

	prefetchRewardWords();
}

void SpaceController::handleRemoteRewardWordFailed(const QString &reason)
{
	if (!m_prefetchRequestPending)
	{
		return;
	}

	m_prefetchRequestPending = false;
	qWarning() << "Remote reward word prefetch failed:" << reason;
}

void SpaceController::handleLocalRewardWordReady(const QString &word)
{
	if (!m_wordRequestPending)
	{
		return;
	}

	m_wordRequestPending = false;
	if (m_model.state() != SpaceGameState::Playing || !m_model.settings().rewardEnabled)
	{
		return;
	}

	if (m_model.spawnRewardWord(word, m_sceneSize.width(), m_sceneSize.height()))
	{
		rememberRewardWord(word);
		emit rewardWordSpawned();
		emit sceneChanged();
	}
}

void SpaceController::handleLocalRewardWordFailed(const QString &reason)
{
	Q_UNUSED(reason);

	m_wordRequestPending = false;
}

WordProviderRequest SpaceController::rewardWordRequest()
{
	WordProviderRequest request;
	request.maximumLength = m_model.settings().rewardWordMaximumLength;
	request.domain = concreteRewardDomainForRequest();
	request.excludedWords = rewardWordExclusions();

	return request;
}

QString SpaceController::concreteRewardDomainForRequest()
{
	const QString configuredDomain = NormalizeRewardDomain(m_model.settings().rewardDomain);
	if (configuredDomain != QStringLiteral("random"))
	{
		return configuredDomain;
	}

	const QStringList domains = RewardDomainIds(false);
	if (domains.isEmpty())
	{
		return QStringLiteral("culture");
	}

	if (m_rewardDomainDeck.isEmpty())
	{
		m_rewardDomainDeck.reset(domains.toVector());
	}

	return m_rewardDomainDeck.takeNext(QStringLiteral("culture"), RandomSource::generate());
}

QChar SpaceController::nextSpawnLetter()
{
	return m_letterDeck.takeNext(m_model.availableLetters(), RandomSource::generate());
}

SpaceEnemyType SpaceController::nextEnemyType()
{
	if (m_enemyTypeDeck.isEmpty())
	{
		m_enemyTypeDeck.reset(EnemyTypeDeckItems());
	}

	return m_enemyTypeDeck.takeNext(SpaceEnemyType::Aircraft, RandomSource::generate());
}

double SpaceController::aircraftVerticalSpeed() const
{
	const double speedFactor = SmoothSpeedFactor(m_model.currentSpeedLevel());
	return 38.0 + speedFactor * 8.0;
}

double SpaceController::meteorVerticalSpeed() const
{
	const double speedFactor = SmoothSpeedFactor(m_model.currentSpeedLevel());
	return 24.0 + speedFactor * 4.0;
}

double SpaceController::aircraftHorizontalSpeedCap() const
{
	const double speedFactor = SmoothSpeedFactor(m_model.currentSpeedLevel());
	return 130.0 + speedFactor * 20.0;
}

double SpaceController::aircraftHorizontalAcceleration() const
{
	const double horizontalSpeedCap = aircraftHorizontalSpeedCap();
	const double centerRange = qBound(gs_aircraftMinimumOscillationRange,
		static_cast<double>(qMax(1, m_sceneSize.width())) * gs_aircraftOscillationRangeRatio,
		gs_aircraftMaximumOscillationRange);
	return horizontalSpeedCap * horizontalSpeedCap / centerRange;
}

int SpaceController::spawnIntervalMilliseconds() const
{
	const double speedFactor = SmoothSpeedFactor(m_model.currentSpeedLevel());
	return qMax(360, 1260 - static_cast<int>(std::round(speedFactor * 75.0)));
}

} // namespace typegame
