/* -------------------------------------------------------------------------
//    文件名      ：    space_controller.h
//    创建者      ：    edremy <1104615494@qq.com>
//    创建时间    ：    2026-05-03
//    功能描述    ：    太空大战生成与运动计时控制器
// -------------------------------------------------------------------------*/

#ifndef __TYPEGAME_SPACE_CONTROLLER_H__
#define __TYPEGAME_SPACE_CONTROLLER_H__

#include <QElapsedTimer>
#include <QObject>
#include <QSize>
#include <QStringList>

#include "common/core/letter_deck.h"
#include "common/core/spawn_lane_deck.h"
#include "common/core/weighted_deck.h"
#include "space/space_model.h"
#include "space/word_provider.h"

class QTimer;

namespace typegame {

class SpaceController : public QObject
{
	Q_OBJECT

public:
	explicit SpaceController(QObject *pParent = nullptr);
	~SpaceController() override;

	SpaceController(const SpaceController &other) = delete;
	SpaceController &operator=(const SpaceController &other) = delete;

	const SpaceModel &model() const;
	int aircraftDrawWidth() const;
	int aircraftDrawHeight() const;
	int meteorDrawSize() const;
	int shipDrawWidth() const;
	int shipDrawHeight() const;
	void setSceneSize(const QSize &sceneSize);
	void setSettings(const SpaceSettings &settings);

	void startGame();
	void resetGame();
	void pauseGame();
	void resumeGame();
	void endGame();
	SpaceInputResult handleKey(QChar letter);

signals:
	void sceneChanged();
	void gameFinished();
	void enemySpawned(SpaceEnemyType type);
	void bulletFired();
	void enemyExplosionStarted();
	void rewardWordSpawned();
	void difficultyUpgraded();

private:
	void startTimers();
	void stopTimers();
	void updateFrame();
	void spawnEnemy(bool notifyView = true);
	void requestRewardWord();
	void requestLocalRewardWord();
	void prefetchRewardWords();
	void scheduleRewardProviderWarmup(int delayMilliseconds);
	void warmUpRewardProviders();
	bool ensureRemoteWordProvider();
	bool ensureLocalWordProvider();
	bool spawnCachedRewardWord();
	void clearRewardWordCache();
	void rememberRewardWord(const QString &word);
	QStringList rewardWordExclusions() const;
	bool rewardPrefetchRequestStillMatchesSettings() const;
	void handleRemoteRewardWordReady(const QString &word);
	void handleRemoteRewardWordFailed(const QString &reason);
	void handleLocalRewardWordReady(const QString &word);
	void handleLocalRewardWordFailed(const QString &reason);
	WordProviderRequest rewardWordRequest();
	QString concreteRewardDomainForRequest();
	QChar nextSpawnLetter();
	SpaceEnemyType nextEnemyType();
	double aircraftVerticalSpeed() const;
	double meteorVerticalSpeed() const;
	double aircraftHorizontalSpeedCap() const;
	double aircraftHorizontalAcceleration() const;
	int spawnIntervalMilliseconds() const;

	SpaceModel m_model;
	QTimer *m_pFrameTimer;
	QTimer *m_pSpawnTimer;
	QTimer *m_pRewardTimer;
	QTimer *m_pRewardProviderWarmupTimer;
	SiliconFlowWordProvider *m_pRemoteWordProvider;
	LocalWordProvider *m_pLocalWordProvider;
	QElapsedTimer m_elapsedTimer;
	QSize m_sceneSize;
	LetterDeck m_letterDeck;
	SpawnLaneDeck m_spawnLaneDeck;
	WeightedDeck<SpaceEnemyType> m_enemyTypeDeck;
	WeightedDeck<QString> m_rewardDomainDeck;
	int m_spawnCount;
	bool m_wordRequestPending;
	bool m_prefetchRequestPending;
	WordProviderRequest m_pendingWordRequest;
	WordProviderRequest m_pendingPrefetchRequest;
	QStringList m_cachedRemoteRewardWords;
	QStringList m_recentRewardWords;
};

} // namespace typegame

#endif // __TYPEGAME_SPACE_CONTROLLER_H__
