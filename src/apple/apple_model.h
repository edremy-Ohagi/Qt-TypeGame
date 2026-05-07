/* -------------------------------------------------------------------------
//    文件名      ：    apple_model.h
//    创建者      ：    edremy <1104615494@qq.com>
//    创建时间    ：    2026-05-03
//    功能描述    ：    拯救苹果游戏状态与规则模型
// -------------------------------------------------------------------------*/

#ifndef __TYPEGAME_APPLE_MODEL_H__
#define __TYPEGAME_APPLE_MODEL_H__

#include <QChar>
#include <QVector>

#include "common/core/game_lifecycle.h"

namespace typegame {

enum class AppleGameState
{
	Idle,
	Playing,
	Paused,
	End
};

enum class AppleEntityState
{
	Falling,
	Breaking
};

struct AppleSettings
{
	int level = 3;
	int maxVisibleApples = 3;
	int targetSuccessCount = 100;
	int failureLimit = 10;
	bool soundEnabled = true;

	static AppleSettings defaults();
	void normalize();
	bool operator==(const AppleSettings &other) const;
	bool operator!=(const AppleSettings &other) const;
};

struct AppleEntity
{
	int id = 0;
	double x = 0.0;
	double y = 0.0;
	double speed = 0.0;
	double breakElapsedSeconds = 0.0;
	QChar letter;
	AppleEntityState state = AppleEntityState::Falling;
};

class AppleModel
{
public:
	AppleModel();
	explicit AppleModel(const AppleSettings &settings);

	void setSettings(const AppleSettings &settings);
	const AppleSettings &settings() const;

	void reset();
	void start();
	void pause();
	void resume();
	void end();

	AppleGameState state() const;
	const QVector<AppleEntity> &apples() const;
	int successCount() const;
	int failureCount() const;
	int totalInputCount() const;
	double accuracy() const;
	double failureThreshold(int sceneHeight) const;

	bool canSpawn() const;
	QVector<QChar> availableLetters() const;
	bool spawnApple(double x, double y, double speed, QChar letter);
	bool matchLetter(QChar letter);
	bool advance(double elapsedSeconds, int sceneHeight);

private:
	bool hasActiveLetter(QChar letter) const;

	AppleSettings m_settings;
	GameLifecycle m_lifecycle;
	QVector<AppleEntity> m_apples;
	int m_successCount;
	int m_failureCount;
	int m_totalInputCount;
	int m_nextAppleId;
};

} // namespace typegame

#endif // __TYPEGAME_APPLE_MODEL_H__
