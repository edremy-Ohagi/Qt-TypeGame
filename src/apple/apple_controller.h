/* -------------------------------------------------------------------------
//    文件名      ：    apple_controller.h
//    创建者      ：    Codex
//    创建时间    ：    2026-05-03
//    功能描述    ：    Apple game timer and input controller
//    版权信息    ：    Copyright (c) 2026
// -------------------------------------------------------------------------*/

#ifndef __TYPEGAME_APPLE_CONTROLLER_H__
#define __TYPEGAME_APPLE_CONTROLLER_H__

#include <QElapsedTimer>
#include <QObject>
#include <QSize>

#include "apple/apple_letter_deck.h"
#include "apple/apple_model.h"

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
	AppleLetterDeck m_letterDeck;
	int m_spawnCount;
};

} // namespace typegame

#endif // __TYPEGAME_APPLE_CONTROLLER_H__
