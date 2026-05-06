/* -------------------------------------------------------------------------
//    文件名      ：    audio_service.h
//    创建者      ：    edremy <1104615494@qq.com>
//    创建时间    ：    2026-05-06
//    功能描述    ：    共享 Qt 音频播放服务
// -------------------------------------------------------------------------*/

#ifndef __TYPEGAME_AUDIO_SERVICE_H__
#define __TYPEGAME_AUDIO_SERVICE_H__

#include <QObject>

#include "common/resources/resource_service.h"

class QMediaPlayer;
class QMediaPlaylist;
class QSoundEffect;

namespace typegame {

class AudioService : public QObject
{
	Q_OBJECT

public:
	explicit AudioService(QObject *pParent = nullptr);
	~AudioService() override;

	AudioService(const AudioService &other) = delete;
	AudioService &operator=(const AudioService &other) = delete;

	void setEffect(ResourceId resourceId, qreal volume);
	void setLoopingBackground(ResourceId resourceId, int volume);
	void playEffect();
	void playBackground();
	void pauseBackground();
	void stopBackground();

private:
	QSoundEffect *m_pEffect;
	QMediaPlaylist *m_pBackgroundPlaylist;
	QMediaPlayer *m_pBackgroundPlayer;
};

} // namespace typegame

#endif // __TYPEGAME_AUDIO_SERVICE_H__
