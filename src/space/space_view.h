/* -------------------------------------------------------------------------
//    文件名      ：    space_view.h
//    创建者      ：    edremy <1104615494@qq.com>
//    创建时间    ：    2026-05-03
//    功能描述    ：    太空大战核心战斗视图组件
// -------------------------------------------------------------------------*/

#ifndef __TYPEGAME_SPACE_VIEW_H__
#define __TYPEGAME_SPACE_VIEW_H__

#include <QElapsedTimer>
#include <QSet>
#include <QWidget>

#include "space/space_high_score.h"
#include "space/space_model.h"

class QLabel;
class QKeyEvent;
class QPaintEvent;
class QPainter;
class QRectF;
class QResizeEvent;
class QToolButton;

namespace typegame {

class AudioService;
class SpaceController;
enum class ResourceId;

class SpaceView : public QWidget
{
	Q_OBJECT

public:
	explicit SpaceView(QWidget *pParent = nullptr);
	~SpaceView() override;

	SpaceView(const SpaceView &other) = delete;
	SpaceView &operator=(const SpaceView &other) = delete;

signals:
	void exitRequested();

protected:
	void paintEvent(QPaintEvent *pEvent) override;
	void keyPressEvent(QKeyEvent *pEvent) override;
	void resizeEvent(QResizeEvent *pEvent) override;

private:
	void initUi();
	QToolButton *createMenuButton(ResourceId imageId, const QString &toolTip);
	void startGameWithPendingSettings();
	void applyPendingSettings();
	SpaceSettings settingsForDialog() const;
	void showSettingsDialog();
	void showHighScoreBoard();
	void closeHighScoreBoard();
	void maybePromptHighScore();
	void layoutChildren();
	void updateScene();
	void updateHud();
	void updateControls();
	void ensureAudio();
	void scheduleAudioWarmup(int delayMilliseconds);
	void warmupNextAudioResource();
	void updateAudioState();
	bool playSpaceEffect(ResourceId resourceId);
	void playEnemySpawnSound();
	void paintHighScoreBoard(QPainter *pPainter, const QRectF &sceneRect, double sceneScale);

	SpaceController *m_pController;
	AudioService *m_pAudioService;
	QLabel *m_pScoreLabel;
	QLabel *m_pLifeLabel;
	QLabel *m_pCountdownLabel;
	QLabel *m_pOverlayLabel;
	SpaceSettings m_pendingSettings;
	bool m_hasPendingSettings;
	SpaceHighScoreBoard m_highScoreBoard;
	bool m_showHighScore;
	SpaceGameState m_highScoreReturnState;
	QToolButton *m_pStartButton;
	QToolButton *m_pReturnButton;
	QToolButton *m_pHighScoreButton;
	QToolButton *m_pSettingsButton;
	QToolButton *m_pExitButton;
	QElapsedTimer m_enemySpawnSoundTimer;
	bool m_audioWarmupScheduled;
	bool m_backgroundAudioPrepared;
	int m_audioWarmupStep;
	QSet<int> m_preparedAudioEffects;
	int m_animationFrame;
};

} // namespace typegame

#endif // __TYPEGAME_SPACE_VIEW_H__
