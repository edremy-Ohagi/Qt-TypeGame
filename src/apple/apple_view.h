/* -------------------------------------------------------------------------
//    文件名      ：    apple_view.h
//    创建者      ：    Codex
//    创建时间    ：    2026-05-03
//    功能描述    ：    Apple game widget view
//    版权信息    ：    Copyright (c) 2026
// -------------------------------------------------------------------------*/

#ifndef __TYPEGAME_APPLE_VIEW_H__
#define __TYPEGAME_APPLE_VIEW_H__

#include <QWidget>

#include "apple/apple_model.h"

class QLabel;
class QKeyEvent;
class QMediaPlayer;
class QMediaPlaylist;
class QPaintEvent;
class QResizeEvent;
class QSoundEffect;
class QToolButton;

namespace typegame {

class AppleController;
enum class ResourceId;

class AppleView : public QWidget
{
	Q_OBJECT

public:
	explicit AppleView(QWidget *pParent = nullptr);
	~AppleView() override;

	AppleView(const AppleView &other) = delete;
	AppleView &operator=(const AppleView &other) = delete;

signals:
	void exitRequested();

protected:
	void paintEvent(QPaintEvent *pEvent) override;
	void keyPressEvent(QKeyEvent *pEvent) override;
	void resizeEvent(QResizeEvent *pEvent) override;

private:
	void initUi();
	void initAudio();
	QToolButton *createControlButton(ResourceId imageId, const QString &toolTip);
	void startGameWithPendingSettings();
	void applyPendingSettings();
	AppleSettings settingsForDialog() const;
	void showSettingsDialog();
	void showResultDialog(bool passed);
	void showExitConfirmation();
	void layoutChildren();
	void updateScene();
	void updateStats();
	void updateControls();
	void updateOverlay();
	void updateAudioState();
	void playInputSound();

	AppleController *m_pController;
	QSoundEffect *m_pInputSound;
	QMediaPlayer *m_pBackgroundMusic;
	QMediaPlaylist *m_pBackgroundPlaylist;
	AppleSettings m_pendingSettings;
	bool m_hasPendingSettings;
	QLabel *m_pStatsLabel;
	QLabel *m_pOverlayLabel;
	QToolButton *m_pStartButton;
	QToolButton *m_pSettingsButton;
	QToolButton *m_pPauseButton;
	QToolButton *m_pEndButton;
	QToolButton *m_pExitButton;
};

} // namespace typegame

#endif // __TYPEGAME_APPLE_VIEW_H__
