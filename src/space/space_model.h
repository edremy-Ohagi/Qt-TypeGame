/* -------------------------------------------------------------------------
//    文件名      ：    space_model.h
//    创建者      ：    edremy <1104615494@qq.com>
//    创建时间    ：    2026-05-03
//    功能描述    ：    太空大战游戏状态与运动规则模型
// -------------------------------------------------------------------------*/

#ifndef __TYPEGAME_SPACE_MODEL_H__
#define __TYPEGAME_SPACE_MODEL_H__

#include <QChar>
#include <QString>
#include <QVector>

#include "common/core/game_lifecycle.h"

namespace typegame {

enum class SpaceGameState
{
	Initial,
	Playing,
	Paused,
	End
};

enum class SpaceEnemyType
{
	Aircraft,
	Meteor
};

enum class SpaceEnemyState
{
	Active,
	Exploding
};

struct SpaceSettings
{
	int maxVisibleEnemies = 3;
	int speedLevel = 3;
	int upgradeIntervalSeconds = 30;
	bool rewardEnabled = true;
	int hitScoreBase = 10;
	int hitScoreDifficultyBonus = 4;
	int wrongInputPenalty = 5;
	int rewardIntervalSeconds = 10;
	int rewardWordMaximumLength = 10;
	int rewardWordSpeed = 132;
	QString rewardDomain = QStringLiteral("random");

	static SpaceSettings defaults();
	void normalize();
	bool operator==(const SpaceSettings &other) const;
	bool operator!=(const SpaceSettings &other) const;
};

struct SpaceEnemy
{
	int id = 0;
	SpaceEnemyType type = SpaceEnemyType::Aircraft;
	SpaceEnemyState state = SpaceEnemyState::Active;
	double x = 0.0;
	double y = 0.0;
	double width = 64.0;
	double height = 64.0;
	double vx = 0.0;
	double vy = 0.0;
	double horizontalSpeedCap = 0.0;
	double horizontalAcceleration = 0.0;
	double explosionElapsedSeconds = 0.0;
	bool awardsScoreOnExplosion = false;
	QChar letter;
};

struct SpaceBullet
{
	int id = 0;
	int targetEnemyId = 0;
	double x = 0.0;
	double y = 0.0;
	double width = 14.0;
	double height = 14.0;
	double vx = 0.0;
	double vy = 0.0;
	double speed = 720.0;
	double turnAcceleration = 4800.0;
	bool active = false;
};

struct SpacePlayerShip
{
	double x = 0.0;
	double y = 0.0;
	double width = 82.0;
	double height = 62.0;
	double vx = 120.0;
};

struct SpaceRewardWord
{
	QString word;
	int typedLength = 0;
	double x = 0.0;
	double y = 0.0;
	double width = 0.0;
	double height = 34.0;
	double vx = -118.0;
	bool active = false;
};

struct SpaceInputResult
{
	bool matchedEnemy = false;
	bool bulletFired = false;
	bool advancedRewardWord = false;
	bool completedRewardWord = false;
	bool wrongInput = false;
	bool suppressedWrongInput = false;
	int scoreDelta = 0;
};

class SpaceModel
{
public:
	SpaceModel();
	explicit SpaceModel(const SpaceSettings &settings);

	void setSettings(const SpaceSettings &settings);
	const SpaceSettings &settings() const;

	void reset(int sceneWidth, int sceneHeight);
	void start();
	void pause();
	void resume();
	void end();

	SpaceGameState state() const;
	const QVector<SpaceEnemy> &enemies() const;
	const QVector<SpaceBullet> &bullets() const;
	const SpacePlayerShip &playerShip() const;
	const SpaceRewardWord &rewardWord() const;
	int score() const;
	int life() const;
	int maxLife() const;
	int difficultyLevel() const;
	int currentSpeedLevel() const;
	double upgradeCountdownSeconds() const;

	bool canSpawnEnemy() const;
	QVector<QChar> availableLetters() const;
	bool spawnEnemy(SpaceEnemyType type, double x, double y, double width, double height, double verticalSpeed,
		double horizontalVelocity, double horizontalSpeedCap, double horizontalAcceleration, QChar letter);
	bool spawnRewardWord(const QString &word, int sceneWidth, int sceneHeight);
	void clearRewardWord();
	SpaceInputResult handleKey(QChar letter);
	bool advance(double elapsedSeconds, int sceneWidth, int sceneHeight);

private:
	bool advanceStep(double elapsedSeconds, int sceneWidth, int sceneHeight);
	bool hasVisibleEnemyLetter(QChar letter) const;
	int activeEnemyIndexByLetter(QChar letter) const;
	int activeEnemyIndexById(int enemyId) const;
	bool hasActiveBulletForTarget(int enemyId) const;
	void resetPlayerShip(int sceneWidth, int sceneHeight);
	void moveAircraft(SpaceEnemy *pEnemy, double elapsedSeconds, int sceneWidth) const;
	void moveMeteor(SpaceEnemy *pEnemy, double elapsedSeconds) const;
	void movePlayerShip(double elapsedSeconds, int sceneWidth, int sceneHeight);
	bool moveRewardWord(double elapsedSeconds, int sceneWidth);
	void launchBullet(const SpaceEnemy &targetEnemy);
	void updateBullets(double elapsedSeconds, int sceneWidth, int sceneHeight);
	void updateBulletVelocity(SpaceBullet *pBullet, const SpaceEnemy &targetEnemy, double elapsedSeconds) const;
	bool bulletHitsEnemy(const SpaceBullet &bullet, const SpaceEnemy &enemy) const;
	bool bulletEscaped(const SpaceBullet &bullet, int sceneWidth, int sceneHeight) const;
	void startEnemyExplosion(int enemyIndex, bool awardsScore);
	bool enemyCollidesWithPlayer(const SpaceEnemy &enemy) const;
	bool updateUpgradeCountdown(double elapsedSeconds);
	void applySpeedUpgradeToActiveEnemies(int previousSpeedLevel, int newSpeedLevel);
	bool enemyEscaped(const SpaceEnemy &enemy, int sceneHeight) const;
	void applyLifeDamage(int damage);
	bool advanceRewardWord(QChar letter, bool *pCompleted);
	void clearForGameOver();
	int scoreForDestroyedEnemy() const;

	SpaceSettings m_settings;
	GameLifecycle m_lifecycle;
	QVector<SpaceEnemy> m_enemies;
	QVector<SpaceBullet> m_bullets;
	SpacePlayerShip m_playerShip;
	SpaceRewardWord m_rewardWord;
	int m_score;
	int m_life;
	int m_difficultyLevel;
	int m_nextEnemyId;
	int m_nextBulletId;
	double m_upgradeCountdownSeconds;
};

} // namespace typegame

#endif // __TYPEGAME_SPACE_MODEL_H__
