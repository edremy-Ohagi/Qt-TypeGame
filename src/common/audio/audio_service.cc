#include "common/audio/audio_service.h"

#include <QDebug>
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
	, m_effects()
	, m_defaultEffectId(ResourceId::AppIcon)
	, m_hasDefaultEffect(false)
	, m_pBackgroundPlaylist(nullptr)
	, m_pBackgroundPlayer(nullptr)
{
}

AudioService::~AudioService() = default;

void AudioService::setEffect(ResourceId resourceId, qreal volume)
{
	registerEffect(resourceId, volume);
	m_defaultEffectId = resourceId;
	m_hasDefaultEffect = true;
}

void AudioService::registerEffect(ResourceId resourceId, qreal volume)
{
	(void)effect(resourceId, volume);
}

void AudioService::setLoopingBackground(ResourceId resourceId, int volume)
{
	if (!ResourceService::instance().exists(resourceId))
	{
		qWarning() << "Missing sound resource" << static_cast<int>(resourceId)
			<< ResourceService::instance().path(resourceId);
		return;
	}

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
	if (!m_hasDefaultEffect)
	{
		return;
	}

	playEffect(m_defaultEffectId);
}

void AudioService::playEffect(ResourceId resourceId)
{
	const int key = static_cast<int>(resourceId);
	const auto cachedEffect = m_effects.constFind(key);
	if (cachedEffect != m_effects.constEnd())
	{
		if (cachedEffect.value()->isLoaded())
		{
			cachedEffect.value()->play();
		}
		return;
	}

	playEffect(resourceId, 0.70);
}

void AudioService::playEffect(ResourceId resourceId, qreal volume)
{
	QSoundEffect *pEffect = effect(resourceId, volume);
	if (pEffect != nullptr && pEffect->isLoaded())
	{
		pEffect->play();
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

QSoundEffect *AudioService::effect(ResourceId resourceId, qreal volume)
{
	const int key = static_cast<int>(resourceId);
	const auto cachedEffect = m_effects.constFind(key);
	if (cachedEffect != m_effects.constEnd())
	{
		cachedEffect.value()->setVolume(volume);
		return cachedEffect.value();
	}

	if (!ResourceService::instance().exists(resourceId))
	{
		qWarning() << "Missing sound resource" << key << ResourceService::instance().path(resourceId);
		return nullptr;
	}

	QSoundEffect *pEffect = new QSoundEffect(this);
	pEffect->setLoopCount(1);
	pEffect->setSource(ResourceUrl(resourceId));
	pEffect->setVolume(volume);
	m_effects.insert(key, pEffect);
	return pEffect;
}

} // namespace typegame
