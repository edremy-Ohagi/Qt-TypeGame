#include "space/space_model.h"

#include <QtGlobal>

namespace typegame {
namespace {

const int gs_minimumUpgradeIntervalSeconds = 5;
const int gs_maximumUpgradeIntervalSeconds = 120;
const int gs_initialLife = 18;
const int gs_maximumDifficultyLevel = 10;
const double gs_shipBottomMargin = 24.0;

double ClampSpeed(double speed, double speedCap)
{
	const double safeSpeedCap = qMax(0.0, speedCap);
	return qBound(-safeSpeedCap, speed, safeSpeedCap);
}

} // namespace

SpaceSettings SpaceSettings::defaults()
{
	return SpaceSettings();
}

void SpaceSettings::normalize()
{
	maxVisibleEnemies = qBound(1, maxVisibleEnemies, 10);
	speedLevel = qBound(1, speedLevel, 10);
	upgradeIntervalSeconds = qBound(gs_minimumUpgradeIntervalSeconds, upgradeIntervalSeconds,
		gs_maximumUpgradeIntervalSeconds);
}

bool SpaceSettings::operator==(const SpaceSettings &other) const
{
	return maxVisibleEnemies == other.maxVisibleEnemies
		&& speedLevel == other.speedLevel
		&& upgradeIntervalSeconds == other.upgradeIntervalSeconds
		&& rewardEnabled == other.rewardEnabled;
}

bool SpaceSettings::operator!=(const SpaceSettings &other) const
{
	return !(*this == other);
}

SpaceModel::SpaceModel()
	: SpaceModel(SpaceSettings::defaults())
{
}

SpaceModel::SpaceModel(const SpaceSettings &settings)
	: m_settings(settings)
	, m_state(SpaceGameState::Initial)
	, m_enemies()
	, m_bullets()
	, m_playerShip()
	, m_score(0)
	, m_life(gs_initialLife)
	, m_difficultyLevel(1)
	, m_nextEnemyId(1)
	, m_nextBulletId(1)
	, m_upgradeCountdownSeconds(0.0)
{
	m_settings.normalize();
	reset(800, 600);
}

void SpaceModel::setSettings(const SpaceSettings &settings)
{
	m_settings = settings;
	m_settings.normalize();
	if (m_upgradeCountdownSeconds <= 0.0 || m_upgradeCountdownSeconds > static_cast<double>(m_settings.upgradeIntervalSeconds))
	{
		m_upgradeCountdownSeconds = static_cast<double>(m_settings.upgradeIntervalSeconds);
	}
}

const SpaceSettings &SpaceModel::settings() const
{
	return m_settings;
}

void SpaceModel::reset(int sceneWidth, int sceneHeight)
{
	m_state = SpaceGameState::Initial;
	m_enemies.clear();
	m_bullets.clear();
	m_score = 0;
	m_life = gs_initialLife;
	m_difficultyLevel = 1;
	m_nextEnemyId = 1;
	m_nextBulletId = 1;
	m_upgradeCountdownSeconds = static_cast<double>(m_settings.upgradeIntervalSeconds);
	resetPlayerShip(sceneWidth, sceneHeight);
}

void SpaceModel::start()
{
	if (m_state == SpaceGameState::Initial || m_state == SpaceGameState::End)
	{
		m_state = SpaceGameState::Playing;
	}
}

void SpaceModel::pause()
{
	if (m_state == SpaceGameState::Playing)
	{
		m_state = SpaceGameState::Paused;
	}
}

void SpaceModel::resume()
{
	if (m_state == SpaceGameState::Paused)
	{
		m_state = SpaceGameState::Playing;
	}
}

void SpaceModel::end()
{
	m_state = SpaceGameState::End;
	m_enemies.clear();
	m_bullets.clear();
}

SpaceGameState SpaceModel::state() const
{
	return m_state;
}

const QVector<SpaceEnemy> &SpaceModel::enemies() const
{
	return m_enemies;
}

const QVector<SpaceBullet> &SpaceModel::bullets() const
{
	return m_bullets;
}

const SpacePlayerShip &SpaceModel::playerShip() const
{
	return m_playerShip;
}

int SpaceModel::score() const
{
	return m_score;
}

int SpaceModel::life() const
{
	return m_life;
}

int SpaceModel::maxLife() const
{
	return gs_initialLife;
}

int SpaceModel::difficultyLevel() const
{
	return m_difficultyLevel;
}

int SpaceModel::currentSpeedLevel() const
{
	return qBound(1, m_settings.speedLevel + m_difficultyLevel - 1, 10);
}

double SpaceModel::upgradeCountdownSeconds() const
{
	return m_upgradeCountdownSeconds;
}

bool SpaceModel::canSpawnEnemy() const
{
	return m_state == SpaceGameState::Playing
		&& m_life > 0
		&& m_enemies.size() < m_settings.maxVisibleEnemies
		&& !availableLetters().isEmpty();
}

QVector<QChar> SpaceModel::availableLetters() const
{
	QVector<QChar> letters;
	for (ushort code = 'A'; code <= 'Z'; ++code)
	{
		const QChar letter(code);
		if (!hasActiveEnemyLetter(letter))
		{
			letters.append(letter);
		}
	}

	return letters;
}

bool SpaceModel::spawnEnemy(SpaceEnemyType type, double x, double y, double width, double height, double verticalSpeed,
	double horizontalVelocity, double horizontalSpeedCap, double horizontalAcceleration, QChar letter)
{
	if (!canSpawnEnemy())
	{
		return false;
	}

	const QChar normalizedLetter = letter.toUpper();
	if (!normalizedLetter.isLetter() || hasActiveEnemyLetter(normalizedLetter))
	{
		return false;
	}

	SpaceEnemy enemy;
	enemy.id = m_nextEnemyId++;
	enemy.type = type;
	enemy.x = x;
	enemy.y = y;
	enemy.width = qMax(1.0, width);
	enemy.height = qMax(1.0, height);
	enemy.vy = qMax(1.0, verticalSpeed);
	enemy.letter = normalizedLetter;

	if (type == SpaceEnemyType::Aircraft)
	{
		enemy.horizontalSpeedCap = qMax(1.0, horizontalSpeedCap);
		enemy.horizontalAcceleration = qMax(1.0, horizontalAcceleration);
		enemy.vx = ClampSpeed(horizontalVelocity, enemy.horizontalSpeedCap);
	}

	m_enemies.append(enemy);
	return true;
}

bool SpaceModel::advance(double elapsedSeconds, int sceneWidth, int sceneHeight)
{
	if (m_state != SpaceGameState::Playing)
	{
		return false;
	}

	const double safeElapsedSeconds = qMax(0.0, elapsedSeconds);
	if (safeElapsedSeconds <= 0.0)
	{
		return false;
	}

	bool changed = updateUpgradeCountdown(safeElapsedSeconds);
	QVector<SpaceEnemy> activeEnemies;
	activeEnemies.reserve(m_enemies.size());

	int escapedEnemyCount = 0;
	for (SpaceEnemy enemy : m_enemies)
	{
		if (enemy.type == SpaceEnemyType::Aircraft)
		{
			moveAircraft(&enemy, safeElapsedSeconds, sceneWidth);
		}
		else
		{
			moveMeteor(&enemy, safeElapsedSeconds);
		}

		if (enemyEscaped(enemy, sceneHeight))
		{
			++escapedEnemyCount;
		}
		else
		{
			activeEnemies.append(enemy);
		}
		changed = true;
	}

	m_enemies = activeEnemies;
	if (escapedEnemyCount > 0)
	{
		applyEnemyEscapeDamage(escapedEnemyCount);
		changed = true;
	}

	if (m_state == SpaceGameState::Playing)
	{
		movePlayerShip(safeElapsedSeconds, sceneWidth, sceneHeight);
		changed = true;
	}

	return changed;
}

bool SpaceModel::hasActiveEnemyLetter(QChar letter) const
{
	const QChar normalizedLetter = letter.toUpper();
	for (const SpaceEnemy &enemy : m_enemies)
	{
		if (enemy.letter == normalizedLetter)
		{
			return true;
		}
	}

	return false;
}

void SpaceModel::resetPlayerShip(int sceneWidth, int sceneHeight)
{
	const int safeSceneWidth = qMax(1, sceneWidth);
	const int safeSceneHeight = qMax(1, sceneHeight);
	m_playerShip.x = qMax(0.0, (static_cast<double>(safeSceneWidth) - m_playerShip.width) / 2.0);
	m_playerShip.y = qMax(0.0, static_cast<double>(safeSceneHeight) - m_playerShip.height - gs_shipBottomMargin);
	m_playerShip.vx = qAbs(m_playerShip.vx);
}

void SpaceModel::moveAircraft(SpaceEnemy *pEnemy, double elapsedSeconds, int sceneWidth) const
{
	if (pEnemy == nullptr)
	{
		return;
	}

	const double centerX = static_cast<double>(qMax(1, sceneWidth)) / 2.0;
	const double enemyCenterX = pEnemy->x + pEnemy->width / 2.0;
	const double acceleration = (enemyCenterX < centerX)
		? pEnemy->horizontalAcceleration
		: -pEnemy->horizontalAcceleration;

	pEnemy->vx = ClampSpeed(pEnemy->vx + acceleration * elapsedSeconds, pEnemy->horizontalSpeedCap);
	pEnemy->x += pEnemy->vx * elapsedSeconds;
	pEnemy->y += pEnemy->vy * elapsedSeconds;

	if (pEnemy->x < 0.0)
	{
		pEnemy->x = 0.0;
		pEnemy->vx = qAbs(pEnemy->vx);
	}
	else if (pEnemy->x + pEnemy->width > static_cast<double>(sceneWidth))
	{
		pEnemy->x = qMax(0.0, static_cast<double>(sceneWidth) - pEnemy->width);
		pEnemy->vx = -qAbs(pEnemy->vx);
	}
}

void SpaceModel::moveMeteor(SpaceEnemy *pEnemy, double elapsedSeconds) const
{
	if (pEnemy == nullptr)
	{
		return;
	}

	pEnemy->x += pEnemy->vx * elapsedSeconds;
	pEnemy->y += pEnemy->vy * elapsedSeconds;
}

void SpaceModel::movePlayerShip(double elapsedSeconds, int sceneWidth, int sceneHeight)
{
	const double safeSceneWidth = static_cast<double>(qMax(1, sceneWidth));
	m_playerShip.y = qMax(0.0, static_cast<double>(qMax(1, sceneHeight)) - m_playerShip.height - gs_shipBottomMargin);
	m_playerShip.x += m_playerShip.vx * elapsedSeconds;

	if (m_playerShip.x < 0.0)
	{
		m_playerShip.x = 0.0;
		m_playerShip.vx = qAbs(m_playerShip.vx);
	}
	else if (m_playerShip.x + m_playerShip.width > safeSceneWidth)
	{
		m_playerShip.x = qMax(0.0, safeSceneWidth - m_playerShip.width);
		m_playerShip.vx = -qAbs(m_playerShip.vx);
	}
}

bool SpaceModel::updateUpgradeCountdown(double elapsedSeconds)
{
	m_upgradeCountdownSeconds -= elapsedSeconds;
	bool upgraded = false;
	while (m_upgradeCountdownSeconds <= 0.0 && m_life > 0)
	{
		m_difficultyLevel = qMin(gs_maximumDifficultyLevel, m_difficultyLevel + 1);
		m_upgradeCountdownSeconds += static_cast<double>(m_settings.upgradeIntervalSeconds);
		upgraded = true;
	}

	return upgraded;
}

bool SpaceModel::enemyEscaped(const SpaceEnemy &enemy, int sceneHeight) const
{
	return enemy.y > static_cast<double>(sceneHeight) + enemy.height;
}

void SpaceModel::applyEnemyEscapeDamage(int escapedEnemyCount)
{
	m_life = qMax(0, m_life - escapedEnemyCount);
	if (m_life <= 0)
	{
		m_life = 0;
		end();
	}
}

} // namespace typegame
