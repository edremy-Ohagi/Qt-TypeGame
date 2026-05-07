#include "apple/apple_controller.h"

#include <QTimer>
#include <QtGlobal>

#include "common/core/random_source.h"

namespace typegame {
namespace {

constexpr int gs_frameIntervalMilliseconds = 16;
constexpr int gs_appleDrawSize = 72;
constexpr int gs_minimumSpawnMargin = 20;

} // namespace

AppleController::AppleController(QObject *pParent)
	: QObject(pParent)
	, m_model()
	, m_pFrameTimer(new QTimer(this))
	, m_pSpawnTimer(new QTimer(this))
	, m_elapsedTimer()
	, m_sceneSize()
	, m_letterDeck()
	, m_spawnLaneDeck(7, 3)
	, m_spawnCount(0)
{
	m_pFrameTimer->setInterval(gs_frameIntervalMilliseconds);
	m_pFrameTimer->setTimerType(Qt::PreciseTimer);
	connect(m_pFrameTimer, &QTimer::timeout, this, [this]()
	{
		updateFrame();
	});

	connect(m_pSpawnTimer, &QTimer::timeout, this, [this]()
	{
		spawnApple();
	});
}

AppleController::~AppleController() = default;

const AppleModel &AppleController::model() const
{
	return m_model;
}

int AppleController::appleDrawSize() const
{
	return gs_appleDrawSize;
}

void AppleController::setSceneSize(const QSize &sceneSize)
{
	m_sceneSize = sceneSize;
}

void AppleController::setSettings(const AppleSettings &settings)
{
	m_model.setSettings(settings);
	emit sceneChanged();
}

void AppleController::startGame()
{
	stopTimers();
	m_model.reset();
	m_model.start();
	m_letterDeck.reset();
	m_spawnLaneDeck.reset();
	m_spawnCount = 0;
	startTimers();
	spawnApple();
	emit sceneChanged();
}

void AppleController::resetGame()
{
	stopTimers();
	m_model.reset();
	m_letterDeck.reset();
	m_spawnLaneDeck.reset();
	emit sceneChanged();
}

void AppleController::togglePause()
{
	if (m_model.state() == AppleGameState::Playing)
	{
		pauseGame();
	}
	else if (m_model.state() == AppleGameState::Paused)
	{
		resumeGame();
	}
}

void AppleController::pauseGame()
{
	if (m_model.state() != AppleGameState::Playing)
	{
		return;
	}

	stopTimers();
	m_model.pause();
	emit sceneChanged();
}

void AppleController::resumeGame()
{
	if (m_model.state() != AppleGameState::Paused)
	{
		return;
	}

	m_model.resume();
	startTimers();
	emit sceneChanged();
}

void AppleController::endGame()
{
	stopTimers();
	m_model.end();
	emit sceneChanged();
}

bool AppleController::handleKey(QChar letter)
{
	const int previousInputCount = m_model.totalInputCount();
	const bool matched = m_model.matchLetter(letter);
	if (matched && m_model.state() == AppleGameState::End)
	{
		stopTimers();
		emit sceneChanged();
		emit gameFinished(true);
		return matched;
	}

	if (matched || m_model.totalInputCount() != previousInputCount)
	{
		emit sceneChanged();
	}

	return matched;
}

void AppleController::startTimers()
{
	m_elapsedTimer.restart();
	m_pFrameTimer->start();
	m_pSpawnTimer->start(spawnIntervalMilliseconds());
}

void AppleController::stopTimers()
{
	m_pFrameTimer->stop();
	m_pSpawnTimer->stop();
}

void AppleController::updateFrame()
{
	if (m_model.state() != AppleGameState::Playing)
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

	m_model.advance(elapsedSeconds, m_sceneSize.height());
	if (m_model.state() == AppleGameState::End)
	{
		stopTimers();
		emit sceneChanged();
		emit gameFinished(false);
		return;
	}

	emit sceneChanged();
}

void AppleController::spawnApple()
{
	if (!m_model.canSpawn() || m_sceneSize.width() <= 0 || m_sceneSize.height() <= 0)
	{
		return;
	}

	const QChar letter = nextSpawnLetter();
	if (letter.isNull())
	{
		return;
	}

	const int minX = gs_minimumSpawnMargin;
	const int maxX = qMax(minX, m_sceneSize.width() - gs_appleDrawSize - gs_minimumSpawnMargin);
	const int x = (maxX == minX) ? minX : m_spawnLaneDeck.nextPosition(minX, maxX,
		RandomSource::generate(), RandomSource::generate());
	const double y = -static_cast<double>(gs_appleDrawSize);
	const double speed = randomFallSpeed();

	if (m_model.spawnApple(static_cast<double>(x), y, speed, letter))
	{
		++m_spawnCount;
		emit sceneChanged();
	}
}

QChar AppleController::nextSpawnLetter()
{
	return m_letterDeck.takeNext(m_model.availableLetters(), RandomSource::generate());
}

double AppleController::baseFallSpeed() const
{
	return 84.0 + static_cast<double>(m_model.settings().level) * 18.0;
}

double AppleController::randomFallSpeed() const
{
	const int randomPercent = RandomSource::boundedInt(75, 126);
	return baseFallSpeed() * static_cast<double>(randomPercent) / 100.0;
}

int AppleController::spawnIntervalMilliseconds() const
{
	return qMax(450, 1400 - m_model.settings().level * 85);
}

} // namespace typegame
