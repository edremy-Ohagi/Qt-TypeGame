#include "space/space_model.h"

#include <cmath>

#include <QtGlobal>

#include "space/word_provider.h"

namespace typegame {
namespace {

constexpr int gs_minimumUpgradeIntervalSeconds = 5;
constexpr int gs_maximumUpgradeIntervalSeconds = 120;
constexpr int gs_initialLife = 18;
constexpr int gs_maximumDifficultyLevel = 10;
constexpr double gs_shipBottomMargin = 24.0;
constexpr double gs_explosionDurationSeconds = 0.56;
constexpr double gs_collisionInsetRatio = 0.18;
constexpr double gs_bulletSpawnShipHeightRatio = 0.18;
constexpr double gs_bulletHitRadius = 16.0;
constexpr double gs_bulletEscapeMargin = 160.0;
constexpr double gs_bulletSpeedLevelBonus = 36.0;
constexpr double gs_bulletTurnAccelerationLevelBonus = 430.0;
constexpr double gs_maximumAdvanceStepSeconds = 0.05;
constexpr double gs_aircraftCenterRangeRatio = 0.26;
constexpr double gs_aircraftMinimumCenterRange = 130.0;
constexpr double gs_aircraftMaximumCenterRange = 220.0;
constexpr double gs_aircraftDampingRatio = 0.04;
constexpr double gs_verticalSpeedUpgradeRatio = 0.20;
constexpr double gs_horizontalSpeedUpgradeRatio = 0.17;
constexpr double gs_horizontalAccelerationUpgradeRatio = 0.22;
constexpr int gs_minimumRewardIntervalSeconds = 3;
constexpr int gs_maximumRewardIntervalSeconds = 120;
constexpr int gs_minimumRewardWordMaximumLength = 3;
constexpr int gs_maximumRewardWordMaximumLength = 12;
constexpr int gs_minimumRewardWordSpeed = 40;
constexpr int gs_maximumRewardWordSpeed = 320;
constexpr double gs_rewardWordHeight = 34.0;
constexpr double gs_rewardWordTopRatio = 0.17;
constexpr double gs_rewardWordMinimumY = 72.0;
constexpr double gs_rewardWordRightMargin = 18.0;
constexpr double gs_rewardWordCharacterWidth = 22.0;
constexpr double gs_rewardWordHorizontalPadding = 28.0;

SpaceGameState SpaceStateFromLifecycle(GameLifecycleState state)
{
	switch (state)
	{
	case GameLifecycleState::Initial:
		return SpaceGameState::Initial;
	case GameLifecycleState::Idle:
		return SpaceGameState::Initial;
	case GameLifecycleState::Playing:
		return SpaceGameState::Playing;
	case GameLifecycleState::Paused:
		return SpaceGameState::Paused;
	case GameLifecycleState::End:
		return SpaceGameState::End;
	}

	return SpaceGameState::Initial;
}

double ClampSpeed(double speed, double speedCap)
{
	const double safeSpeedCap = qMax(0.0, speedCap);
	return qBound(-safeSpeedCap, speed, safeSpeedCap);
}

double VectorLength(double x, double y)
{
	return std::sqrt(x * x + y * y);
}

void NormalizeVector(double *pX, double *pY)
{
	if (pX == nullptr || pY == nullptr)
	{
		return;
	}

	const double length = VectorLength(*pX, *pY);
	if (length <= 0.0001)
	{
		*pX = 0.0;
		*pY = -1.0;
		return;
	}

	*pX /= length;
	*pY /= length;
}

bool RangesIntersect(double leftA, double rightA, double leftB, double rightB)
{
	return leftA <= rightB && rightA >= leftB;
}

bool IsGameLetter(QChar letter)
{
	const ushort code = letter.toUpper().unicode();
	return code >= 'A' && code <= 'Z';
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
	hitScoreBase = qBound(1, hitScoreBase, 1000);
	hitScoreDifficultyBonus = qBound(0, hitScoreDifficultyBonus, 1000);
	wrongInputPenalty = qBound(0, wrongInputPenalty, 1000);
	rewardIntervalSeconds = qBound(gs_minimumRewardIntervalSeconds, rewardIntervalSeconds,
		gs_maximumRewardIntervalSeconds);
	rewardWordMaximumLength = qBound(gs_minimumRewardWordMaximumLength, rewardWordMaximumLength,
		gs_maximumRewardWordMaximumLength);
	rewardWordSpeed = qBound(gs_minimumRewardWordSpeed, rewardWordSpeed, gs_maximumRewardWordSpeed);
	rewardDomain = NormalizeRewardDomain(rewardDomain);
}

bool SpaceSettings::operator==(const SpaceSettings &other) const
{
	return maxVisibleEnemies == other.maxVisibleEnemies
		&& speedLevel == other.speedLevel
		&& upgradeIntervalSeconds == other.upgradeIntervalSeconds
		&& rewardEnabled == other.rewardEnabled
		&& hitScoreBase == other.hitScoreBase
		&& hitScoreDifficultyBonus == other.hitScoreDifficultyBonus
		&& wrongInputPenalty == other.wrongInputPenalty
		&& rewardIntervalSeconds == other.rewardIntervalSeconds
		&& rewardWordMaximumLength == other.rewardWordMaximumLength
		&& rewardWordSpeed == other.rewardWordSpeed
		&& rewardDomain == other.rewardDomain;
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
	, m_lifecycle(GameLifecycleState::Initial)
	, m_enemies()
	, m_bullets()
	, m_playerShip()
	, m_rewardWord()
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
	if (!m_settings.rewardEnabled || m_rewardWord.word.size() > m_settings.rewardWordMaximumLength)
	{
		clearRewardWord();
	}
}

const SpaceSettings &SpaceModel::settings() const
{
	return m_settings;
}

void SpaceModel::reset(int sceneWidth, int sceneHeight)
{
	m_lifecycle.reset();
	m_enemies.clear();
	m_bullets.clear();
	clearRewardWord();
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
	m_lifecycle.start();
}

void SpaceModel::pause()
{
	m_lifecycle.pause();
}

void SpaceModel::resume()
{
	m_lifecycle.resume();
}

void SpaceModel::end()
{
	m_lifecycle.end();
	m_enemies.clear();
	m_bullets.clear();
	clearRewardWord();
}

SpaceGameState SpaceModel::state() const
{
	return SpaceStateFromLifecycle(m_lifecycle.state());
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

const SpaceRewardWord &SpaceModel::rewardWord() const
{
	return m_rewardWord;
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
	return state() == SpaceGameState::Playing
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
		if (!hasVisibleEnemyLetter(letter))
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
	if (!IsGameLetter(normalizedLetter) || hasVisibleEnemyLetter(normalizedLetter))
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

bool SpaceModel::spawnRewardWord(const QString &word, int sceneWidth, int sceneHeight)
{
	if (state() != SpaceGameState::Playing || !m_settings.rewardEnabled || m_rewardWord.active)
	{
		return false;
	}

	const QString normalizedWord = NormalizeRewardWord(word, m_settings.rewardWordMaximumLength);
	if (normalizedWord.isEmpty())
	{
		return false;
	}

	const int safeSceneWidth = qMax(1, sceneWidth);
	const int safeSceneHeight = qMax(1, sceneHeight);
	m_rewardWord.word = normalizedWord;
	m_rewardWord.typedLength = 0;
	m_rewardWord.height = gs_rewardWordHeight;
	m_rewardWord.width = gs_rewardWordHorizontalPadding
		+ static_cast<double>(normalizedWord.size()) * gs_rewardWordCharacterWidth;
	m_rewardWord.x = static_cast<double>(safeSceneWidth) + gs_rewardWordRightMargin;
	m_rewardWord.y = qMax(gs_rewardWordMinimumY, static_cast<double>(safeSceneHeight) * gs_rewardWordTopRatio);
	m_rewardWord.vx = -static_cast<double>(m_settings.rewardWordSpeed);
	m_rewardWord.active = true;
	return true;
}

void SpaceModel::clearRewardWord()
{
	m_rewardWord = SpaceRewardWord();
}

SpaceInputResult SpaceModel::handleKey(QChar letter)
{
	SpaceInputResult result;
	if (state() != SpaceGameState::Playing)
	{
		return result;
	}

	const QChar normalizedLetter = letter.toUpper();
	if (!normalizedLetter.isLetter())
	{
		return result;
	}

	bool completedRewardWord = false;
	result.advancedRewardWord = advanceRewardWord(normalizedLetter, &completedRewardWord);
	result.completedRewardWord = completedRewardWord;

	const int enemyIndex = activeEnemyIndexByLetter(normalizedLetter);
	if (enemyIndex >= 0)
	{
		result.matchedEnemy = true;
		const int enemyId = m_enemies.at(enemyIndex).id;
		if (!hasActiveBulletForTarget(enemyId))
		{
			launchBullet(m_enemies.at(enemyIndex));
			result.bulletFired = true;
		}
		return result;
	}

	if (result.advancedRewardWord)
	{
		result.suppressedWrongInput = true;
		return result;
	}

	result.wrongInput = true;
	const int previousScore = m_score;
	m_score -= m_settings.wrongInputPenalty;
	result.scoreDelta = m_score - previousScore;
	return result;
}

bool SpaceModel::advance(double elapsedSeconds, int sceneWidth, int sceneHeight)
{
	if (state() != SpaceGameState::Playing)
	{
		return false;
	}

	const double safeElapsedSeconds = qMax(0.0, elapsedSeconds);
	if (safeElapsedSeconds <= 0.0)
	{
		return false;
	}

	bool changed = false;
	double remainingSeconds = safeElapsedSeconds;
	while (remainingSeconds > 0.0001 && state() == SpaceGameState::Playing)
	{
		const double stepSeconds = qMin(gs_maximumAdvanceStepSeconds, remainingSeconds);
		changed = advanceStep(stepSeconds, sceneWidth, sceneHeight) || changed;
		remainingSeconds -= stepSeconds;
	}

	return changed;
}

bool SpaceModel::advanceStep(double elapsedSeconds, int sceneWidth, int sceneHeight)
{
	bool changed = updateUpgradeCountdown(elapsedSeconds);
	movePlayerShip(elapsedSeconds, sceneWidth, sceneHeight);
	changed = moveRewardWord(elapsedSeconds, sceneWidth) || changed;
	changed = true;

	QVector<SpaceEnemy> activeEnemies;
	activeEnemies.reserve(m_enemies.size());

	for (SpaceEnemy enemy : m_enemies)
	{
		if (enemy.state == SpaceEnemyState::Exploding)
		{
			enemy.explosionElapsedSeconds += elapsedSeconds;
			if (enemy.explosionElapsedSeconds >= gs_explosionDurationSeconds)
			{
				if (enemy.awardsScoreOnExplosion)
				{
					m_score += scoreForDestroyedEnemy();
				}
				changed = true;
				continue;
			}

			activeEnemies.append(enemy);
			changed = true;
			continue;
		}

		if (enemy.type == SpaceEnemyType::Aircraft)
		{
			moveAircraft(&enemy, elapsedSeconds, sceneWidth);
		}
		else
		{
			moveMeteor(&enemy, elapsedSeconds);
		}

		if (enemyCollidesWithPlayer(enemy))
		{
			applyLifeDamage(1);
			if (state() == SpaceGameState::End)
			{
				changed = true;
				break;
			}

			enemy.state = SpaceEnemyState::Exploding;
			enemy.vx = 0.0;
			enemy.vy = 0.0;
			enemy.explosionElapsedSeconds = 0.0;
			enemy.awardsScoreOnExplosion = false;
			activeEnemies.append(enemy);
			changed = true;
		}
		else if (enemyEscaped(enemy, sceneHeight))
		{
			applyLifeDamage(1);
			changed = true;
			if (state() == SpaceGameState::End)
			{
				break;
			}
		}
		else
		{
			activeEnemies.append(enemy);
			changed = true;
		}
	}

	m_enemies = activeEnemies;

	if (state() == SpaceGameState::End)
	{
		clearForGameOver();
		return true;
	}

	updateBullets(elapsedSeconds, sceneWidth, sceneHeight);
	if (state() == SpaceGameState::End)
	{
		clearForGameOver();
		return true;
	}

	return changed;
}

bool SpaceModel::hasVisibleEnemyLetter(QChar letter) const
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

int SpaceModel::activeEnemyIndexByLetter(QChar letter) const
{
	const QChar normalizedLetter = letter.toUpper();
	for (int index = 0; index < m_enemies.size(); ++index)
	{
		const SpaceEnemy &enemy = m_enemies.at(index);
		if (enemy.state == SpaceEnemyState::Active && enemy.letter == normalizedLetter)
		{
			return index;
		}
	}

	return -1;
}

int SpaceModel::activeEnemyIndexById(int enemyId) const
{
	for (int index = 0; index < m_enemies.size(); ++index)
	{
		const SpaceEnemy &enemy = m_enemies.at(index);
		if (enemy.state == SpaceEnemyState::Active && enemy.id == enemyId)
		{
			return index;
		}
	}

	return -1;
}

bool SpaceModel::hasActiveBulletForTarget(int enemyId) const
{
	for (const SpaceBullet &bullet : m_bullets)
	{
		if (bullet.active && bullet.targetEnemyId == enemyId)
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

	const double safeSceneWidth = static_cast<double>(qMax(1, sceneWidth));
	const double centerX = safeSceneWidth / 2.0;
	const double boundedCenterRange = qBound(gs_aircraftMinimumCenterRange,
		safeSceneWidth * gs_aircraftCenterRangeRatio, gs_aircraftMaximumCenterRange);
	const double maximumRangeForScene = qMax(1.0, centerX - pEnemy->width / 2.0 - 8.0);
	const double centerRange = qMin(boundedCenterRange, maximumRangeForScene);
	const double enemyCenterX = pEnemy->x + pEnemy->width / 2.0;
	const double offset = enemyCenterX - centerX;
	const double naturalAcceleration = qMax(pEnemy->horizontalAcceleration,
		pEnemy->horizontalSpeedCap * pEnemy->horizontalSpeedCap / centerRange);
	const double angularVelocity = std::sqrt(naturalAcceleration / centerRange);
	const double acceleration = -naturalAcceleration * offset / centerRange
		- 2.0 * gs_aircraftDampingRatio * angularVelocity * pEnemy->vx;

	pEnemy->vx = ClampSpeed(pEnemy->vx + acceleration * elapsedSeconds, pEnemy->horizontalSpeedCap);
	pEnemy->x += pEnemy->vx * elapsedSeconds;
	pEnemy->y += pEnemy->vy * elapsedSeconds;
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

bool SpaceModel::moveRewardWord(double elapsedSeconds, int sceneWidth)
{
	Q_UNUSED(sceneWidth);

	if (!m_rewardWord.active)
	{
		return false;
	}

	m_rewardWord.x += m_rewardWord.vx * elapsedSeconds;
	if (m_rewardWord.x + m_rewardWord.width < 0.0)
	{
		clearRewardWord();
	}

	return true;
}

void SpaceModel::launchBullet(const SpaceEnemy &targetEnemy)
{
	SpaceBullet bullet;
	bullet.id = m_nextBulletId++;
	bullet.targetEnemyId = targetEnemy.id;
	bullet.x = m_playerShip.x + m_playerShip.width / 2.0 - bullet.width / 2.0;
	bullet.y = m_playerShip.y + m_playerShip.height * gs_bulletSpawnShipHeightRatio - bullet.height / 2.0;
	const double speedBonus = static_cast<double>(qMax(0, currentSpeedLevel() - 1));
	bullet.speed += speedBonus * gs_bulletSpeedLevelBonus;
	bullet.turnAcceleration += speedBonus * gs_bulletTurnAccelerationLevelBonus;
	bullet.active = true;

	double directionX = targetEnemy.x + targetEnemy.width / 2.0 - (bullet.x + bullet.width / 2.0);
	double directionY = targetEnemy.y + targetEnemy.height / 2.0 - (bullet.y + bullet.height / 2.0);
	NormalizeVector(&directionX, &directionY);
	bullet.vx = directionX * bullet.speed;
	bullet.vy = directionY * bullet.speed;
	m_bullets.append(bullet);
}

void SpaceModel::updateBullets(double elapsedSeconds, int sceneWidth, int sceneHeight)
{
	QVector<SpaceBullet> activeBullets;
	activeBullets.reserve(m_bullets.size());

	for (SpaceBullet bullet : m_bullets)
	{
		if (!bullet.active)
		{
			continue;
		}

		const int enemyIndex = activeEnemyIndexById(bullet.targetEnemyId);
		if (enemyIndex < 0)
		{
			continue;
		}

		updateBulletVelocity(&bullet, m_enemies.at(enemyIndex), elapsedSeconds);
		bullet.x += bullet.vx * elapsedSeconds;
		bullet.y += bullet.vy * elapsedSeconds;

		if (bulletHitsEnemy(bullet, m_enemies.at(enemyIndex)))
		{
			startEnemyExplosion(enemyIndex, true);
			continue;
		}

		if (!bulletEscaped(bullet, sceneWidth, sceneHeight))
		{
			activeBullets.append(bullet);
		}
	}

	m_bullets = activeBullets;
}

void SpaceModel::updateBulletVelocity(SpaceBullet *pBullet, const SpaceEnemy &targetEnemy, double elapsedSeconds) const
{
	if (pBullet == nullptr)
	{
		return;
	}

	double directionX = targetEnemy.x + targetEnemy.width / 2.0 - (pBullet->x + pBullet->width / 2.0);
	double directionY = targetEnemy.y + targetEnemy.height / 2.0 - (pBullet->y + pBullet->height / 2.0);
	NormalizeVector(&directionX, &directionY);

	const double desiredVx = directionX * pBullet->speed;
	const double desiredVy = directionY * pBullet->speed;
	const double maxVelocityChange = pBullet->turnAcceleration * elapsedSeconds;
	const double deltaVx = desiredVx - pBullet->vx;
	const double deltaVy = desiredVy - pBullet->vy;
	const double deltaLength = VectorLength(deltaVx, deltaVy);
	if (deltaLength <= maxVelocityChange || deltaLength <= 0.0001)
	{
		pBullet->vx = desiredVx;
		pBullet->vy = desiredVy;
	}
	else
	{
		pBullet->vx += deltaVx / deltaLength * maxVelocityChange;
		pBullet->vy += deltaVy / deltaLength * maxVelocityChange;
	}

	double normalizedVx = pBullet->vx;
	double normalizedVy = pBullet->vy;
	NormalizeVector(&normalizedVx, &normalizedVy);
	pBullet->vx = normalizedVx * pBullet->speed;
	pBullet->vy = normalizedVy * pBullet->speed;
}

bool SpaceModel::bulletHitsEnemy(const SpaceBullet &bullet, const SpaceEnemy &enemy) const
{
	const double bulletCenterX = bullet.x + bullet.width / 2.0;
	const double bulletCenterY = bullet.y + bullet.height / 2.0;
	const double enemyCenterX = enemy.x + enemy.width / 2.0;
	const double enemyCenterY = enemy.y + enemy.height / 2.0;
	const double distance = VectorLength(bulletCenterX - enemyCenterX, bulletCenterY - enemyCenterY);
	const double enemyRadius = qMin(enemy.width, enemy.height) * 0.42;
	return distance <= qMax(gs_bulletHitRadius, enemyRadius);
}

bool SpaceModel::bulletEscaped(const SpaceBullet &bullet, int sceneWidth, int sceneHeight) const
{
	return bullet.x + bullet.width < -gs_bulletEscapeMargin
		|| bullet.x > static_cast<double>(sceneWidth) + gs_bulletEscapeMargin
		|| bullet.y + bullet.height < -gs_bulletEscapeMargin
		|| bullet.y > static_cast<double>(sceneHeight) + gs_bulletEscapeMargin;
}

void SpaceModel::startEnemyExplosion(int enemyIndex, bool awardsScore)
{
	if (enemyIndex < 0 || enemyIndex >= m_enemies.size())
	{
		return;
	}

	SpaceEnemy &enemy = m_enemies[enemyIndex];
	if (enemy.state != SpaceEnemyState::Active)
	{
		return;
	}

	enemy.state = SpaceEnemyState::Exploding;
	enemy.vx = 0.0;
	enemy.vy = 0.0;
	enemy.explosionElapsedSeconds = 0.0;
	enemy.awardsScoreOnExplosion = awardsScore;
}

bool SpaceModel::enemyCollidesWithPlayer(const SpaceEnemy &enemy) const
{
	const double enemyInsetX = enemy.width * gs_collisionInsetRatio;
	const double enemyInsetY = enemy.height * gs_collisionInsetRatio;
	const double shipInsetX = m_playerShip.width * gs_collisionInsetRatio;
	const double shipInsetY = m_playerShip.height * gs_collisionInsetRatio;

	const double enemyLeft = enemy.x + enemyInsetX;
	const double enemyRight = enemy.x + enemy.width - enemyInsetX;
	const double enemyTop = enemy.y + enemyInsetY;
	const double enemyBottom = enemy.y + enemy.height - enemyInsetY;
	const double shipLeft = m_playerShip.x + shipInsetX;
	const double shipRight = m_playerShip.x + m_playerShip.width - shipInsetX;
	const double shipTop = m_playerShip.y + shipInsetY;
	const double shipBottom = m_playerShip.y + m_playerShip.height - shipInsetY;

	return RangesIntersect(enemyLeft, enemyRight, shipLeft, shipRight)
		&& RangesIntersect(enemyTop, enemyBottom, shipTop, shipBottom);
}

bool SpaceModel::updateUpgradeCountdown(double elapsedSeconds)
{
	m_upgradeCountdownSeconds -= elapsedSeconds;
	bool upgraded = false;
	while (m_upgradeCountdownSeconds <= 0.0 && m_life > 0)
	{
		const int previousSpeedLevel = currentSpeedLevel();
		m_difficultyLevel = qMin(gs_maximumDifficultyLevel, m_difficultyLevel + 1);
		applySpeedUpgradeToActiveEnemies(previousSpeedLevel, currentSpeedLevel());
		m_upgradeCountdownSeconds += static_cast<double>(m_settings.upgradeIntervalSeconds);
		upgraded = true;
	}

	return upgraded;
}

void SpaceModel::applySpeedUpgradeToActiveEnemies(int previousSpeedLevel, int newSpeedLevel)
{
	const int speedLevelDelta = qMax(0, newSpeedLevel - previousSpeedLevel);
	if (speedLevelDelta <= 0)
	{
		return;
	}

	const double verticalRatio = 1.0 + gs_verticalSpeedUpgradeRatio * static_cast<double>(speedLevelDelta);
	const double horizontalRatio = 1.0 + gs_horizontalSpeedUpgradeRatio * static_cast<double>(speedLevelDelta);
	const double accelerationRatio = 1.0 + gs_horizontalAccelerationUpgradeRatio * static_cast<double>(speedLevelDelta);
	for (SpaceEnemy &enemy : m_enemies)
	{
		if (enemy.state != SpaceEnemyState::Active)
		{
			continue;
		}

		enemy.vy *= verticalRatio;
		if (enemy.type == SpaceEnemyType::Aircraft)
		{
			enemy.horizontalSpeedCap *= horizontalRatio;
			enemy.horizontalAcceleration *= accelerationRatio;
			enemy.vx = ClampSpeed(enemy.vx * horizontalRatio, enemy.horizontalSpeedCap);
		}
	}
}

bool SpaceModel::enemyEscaped(const SpaceEnemy &enemy, int sceneHeight) const
{
	return enemy.y > static_cast<double>(sceneHeight) + enemy.height;
}

void SpaceModel::applyLifeDamage(int damage)
{
	if (damage <= 0 || state() == SpaceGameState::End)
	{
		return;
	}

	m_life = qMax(0, m_life - damage);
	if (m_life <= 0)
	{
		m_lifecycle.end();
	}
}

bool SpaceModel::advanceRewardWord(QChar letter, bool *pCompleted)
{
	if (pCompleted != nullptr)
	{
		*pCompleted = false;
	}

	if (!m_rewardWord.active || m_rewardWord.typedLength < 0 || m_rewardWord.typedLength >= m_rewardWord.word.size())
	{
		return false;
	}

	const QChar expectedLetter = m_rewardWord.word.at(m_rewardWord.typedLength).toUpper();
	if (letter.toUpper() != expectedLetter)
	{
		return false;
	}

	++m_rewardWord.typedLength;
	if (m_rewardWord.typedLength >= m_rewardWord.word.size())
	{
		m_life = gs_initialLife;
		clearRewardWord();
		if (pCompleted != nullptr)
		{
			*pCompleted = true;
		}
	}

	return true;
}

void SpaceModel::clearForGameOver()
{
	m_enemies.clear();
	m_bullets.clear();
	clearRewardWord();
}

int SpaceModel::scoreForDestroyedEnemy() const
{
	return m_settings.hitScoreBase + (m_difficultyLevel - 1) * m_settings.hitScoreDifficultyBonus;
}

} // namespace typegame
