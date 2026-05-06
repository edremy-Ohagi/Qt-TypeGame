#include "common/audio/audio_service.h"

#include <QMediaPlayer>
#include <QMediaPlaylist>
#include <QSoundEffect>
#include <QUrl>

namespace typegame {
namespace {

QUrl ResourceUrl(ResourceId resourceId)
{
	QString resourcePath = ResourceService::instance().path(resourceId);
	if (resourcePath.startsWith(QStringLiteral(":/")))
	{
		resourcePath.replace(0, 2, QStringLiteral("qrc:/"));
	}

	return QUrl(resourcePath);
}

} // namespace

AudioService::AudioService(QObject *pParent)
	: QObject(pParent)
	, m_pEffect(nullptr)
	, m_pBackgroundPlaylist(nullptr)
	, m_pBackgroundPlayer(nullptr)
{
}

AudioService::~AudioService() = default;

void AudioService::setEffect(ResourceId resourceId, qreal volume)
{
	if (m_pEffect == nullptr)
	{
		m_pEffect = new QSoundEffect(this);
		m_pEffect->setLoopCount(1);
	}

	m_pEffect->setSource(ResourceUrl(resourceId));
	m_pEffect->setVolume(volume);
}

void AudioService::setLoopingBackground(ResourceId resourceId, int volume)
{
	if (m_pBackgroundPlaylist == nullptr)
	{
		m_pBackgroundPlaylist = new QMediaPlaylist(this);
		m_pBackgroundPlaylist->setPlaybackMode(QMediaPlaylist::Loop);
	}
	m_pBackgroundPlaylist->clear();
	m_pBackgroundPlaylist->addMedia(ResourceUrl(resourceId));

	if (m_pBackgroundPlayer == nullptr)
	{
		m_pBackgroundPlayer = new QMediaPlayer(this);
		m_pBackgroundPlayer->setPlaylist(m_pBackgroundPlaylist);
	}
	m_pBackgroundPlayer->setVolume(volume);
}

void AudioService::playEffect()
{
	if (m_pEffect != nullptr && m_pEffect->isLoaded())
	{
		m_pEffect->play();
	}
}

void AudioService::playBackground()
{
	if (m_pBackgroundPlayer != nullptr && m_pBackgroundPlayer->state() != QMediaPlayer::PlayingState)
	{
		m_pBackgroundPlayer->play();
	}
}

void AudioService::pauseBackground()
{
	if (m_pBackgroundPlayer != nullptr && m_pBackgroundPlayer->state() == QMediaPlayer::PlayingState)
	{
		m_pBackgroundPlayer->pause();
	}
}

void AudioService::stopBackground()
{
	if (m_pBackgroundPlayer != nullptr && m_pBackgroundPlayer->state() != QMediaPlayer::StoppedState)
	{
		m_pBackgroundPlayer->stop();
	}
}

} // namespace typegame
