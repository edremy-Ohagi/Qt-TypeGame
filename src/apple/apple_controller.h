/* -------------------------------------------------------------------------
//    文件名      ：    apple_controller.h
//    创建者      ：    edremy <1104615494@qq.com>
//    创建时间    ：    2026-05-03
//    功能描述    ：    拯救苹果游戏计时与输入控制器
// -------------------------------------------------------------------------*/

#ifndef __TYPEGAME_APPLE_CONTROLLER_H__
#define __TYPEGAME_APPLE_CONTROLLER_H__

#include <QElapsedTimer>
#include <QObject>
#include <QSize>

#include "apple/apple_model.h"
#include "common/core/letter_deck.h"
#include "common/core/spawn_lane_deck.h"

class QTimer;

namespace typegame {

class AppleController : public QObject
{
	Q_OBJECT

public:
	explicit AppleController(QObject *pParent = nullptr);
	~AppleController() override;

	AppleController(const AppleController &other) = delete;
	AppleController &operator=(const AppleController &other) = delete;

	const AppleModel &model() const;
	int appleDrawSize() const;
	void setSceneSize(const QSize &sceneSize);
	void setSettings(const AppleSettings &settings);

	void startGame();
	void resetGame();
	void togglePause();
	void pauseGame();
	void resumeGame();
	void endGame();
	bool handleKey(QChar letter);

signals:
	void sceneChanged();
	void gameFinished(bool passed);

private:
	void startTimers();
	void stopTimers();
	void updateFrame();
	void spawnApple();
	QChar nextSpawnLetter();
	double baseFallSpeed() const;
	double randomFallSpeed() const;
	int spawnIntervalMilliseconds() const;

	AppleModel m_model;
	QTimer *m_pFrameTimer;
	QTimer *m_pSpawnTimer;
	QElapsedTimer m_elapsedTimer;
	QSize m_sceneSize;
	LetterDeck m_letterDeck;
	SpawnLaneDeck m_spawnLaneDeck;
	int m_spawnCount;
};

} // namespace typegame

#endif // __TYPEGAME_APPLE_CONTROLLER_H__
