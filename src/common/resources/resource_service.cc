#include "common/resources/resource_service.h"

#include <QColor>
#include <QDebug>
#include <QFile>
#include <QPainter>
#include <QPen>
#include <QSize>

namespace typegame {
namespace {

QString ResourcePath(ResourceId resourceId)
{
	switch (resourceId)
	{
	case ResourceId::AppIcon:
		return QStringLiteral(":/app/images/icon.png");
	case ResourceId::AppIconMenu:
		return QStringLiteral(":/app/images/icon_menu.png");
	case ResourceId::CommonCancel:
		return QStringLiteral(":/common/images/cancel.png");
	case ResourceId::CommonDefault:
		return QStringLiteral(":/common/images/default.png");
	case ResourceId::CommonMainDialogBackground:
		return QStringLiteral(":/common/images/main_dlg_bg.png");
	case ResourceId::CommonMainDialogExit:
		return QStringLiteral(":/common/images/main_dlg_exit.png");
	case ResourceId::CommonMainDialogReplay:
		return QStringLiteral(":/common/images/main_dlg_replay.png");
	case ResourceId::CommonNo:
		return QStringLiteral(":/common/images/no.png");
	case ResourceId::CommonOk:
		return QStringLiteral(":/common/images/ok.png");
	case ResourceId::CommonPublicEnd:
		return QStringLiteral(":/common/images/public_end.png");
	case ResourceId::CommonPublicExit:
		return QStringLiteral(":/common/images/public_exit.png");
	case ResourceId::CommonPublicPause:
		return QStringLiteral(":/common/images/public_pause.png");
	case ResourceId::CommonPublicSetup:
		return QStringLiteral(":/common/images/public_setup.png");
	case ResourceId::CommonPublicStart:
		return QStringLiteral(":/common/images/public_start.png");
	case ResourceId::CommonSliderBackground:
		return QStringLiteral(":/common/images/slider_bg.png");
	case ResourceId::CommonSliderHandle:
		return QStringLiteral(":/common/images/slider_slider.png");
	case ResourceId::CommonYes:
		return QStringLiteral(":/common/images/yes.png");
	case ResourceId::CommonSoundAnimatedButtonClick:
		return QStringLiteral(":/common/sounds/anibtn_click.wav");
	case ResourceId::CommonSoundAnimatedButtonEnter:
		return QStringLiteral(":/common/sounds/anibtn_enter.wav");
	case ResourceId::CommonSoundButtonClick:
		return QStringLiteral(":/common/sounds/btn_click.wav");
	case ResourceId::CommonSoundGlide:
		return QStringLiteral(":/common/sounds/glide.wav");
	case ResourceId::CommonSoundType:
		return QStringLiteral(":/common/sounds/type.wav");
	case ResourceId::AppleBackground:
		return QStringLiteral(":/apple/images/apple_background.png");
	case ResourceId::AppleMenuThumbnail:
		return QStringLiteral(":/apple/images/apple_menu_thumb.png");
	case ResourceId::AppleBad:
		return QStringLiteral(":/apple/images/apple_bad.png");
	case ResourceId::AppleBasket:
		return QStringLiteral(":/apple/images/apple_basket.png");
	case ResourceId::AppleDialogBackground:
		return QStringLiteral(":/apple/images/apple_dlg_bg.png");
	case ResourceId::AppleDialogEnd:
		return QStringLiteral(":/apple/images/apple_dlg_end.png");
	case ResourceId::AppleDialogNext:
		return QStringLiteral(":/apple/images/apple_dlg_next.png");
	case ResourceId::AppleDialogReplay:
		return QStringLiteral(":/apple/images/apple_dlg_replay.png");
	case ResourceId::AppleNormal:
		return QStringLiteral(":/apple/images/apple_normal.png");
	case ResourceId::AppleSetup:
		return QStringLiteral(":/apple/images/apple_setup.png");
	case ResourceId::AppleSmall:
		return QStringLiteral(":/apple/images/apple_small.png");
	case ResourceId::AppleSoundBackground:
		return QStringLiteral(":/apple/sounds/apple_bg.wav");
	case ResourceId::AppleSoundInput:
		return QStringLiteral(":/apple/sounds/apple_in.wav");
	case ResourceId::SpaceSetup:
		return QStringLiteral(":/space/images/apple_setup.png");
	case ResourceId::SpaceCheckboxButton:
		return QStringLiteral(":/space/images/checkbox_button.png");
	case ResourceId::SpaceBackground:
		return QStringLiteral(":/space/images/space_background.png");
	case ResourceId::SpaceBomb:
		return QStringLiteral(":/space/images/space_bomb.png");
	case ResourceId::SpaceCaptionBack:
		return QStringLiteral(":/space/images/space_caption_back.png");
	case ResourceId::SpaceEnemyAircraft:
		return QStringLiteral(":/space/images/space_enemy_0.png");
	case ResourceId::SpaceEnemyMeteor:
		return QStringLiteral(":/space/images/space_enemy_4.png");
	case ResourceId::SpaceExit:
		return QStringLiteral(":/space/images/space_exit.png");
	case ResourceId::SpaceExplosion:
		return QStringLiteral(":/space/images/space_explosion_0.png");
	case ResourceId::SpaceHighScoreBackground:
		return QStringLiteral(":/space/images/space_hiscore_bg.png");
	case ResourceId::SpaceHighScore:
		return QStringLiteral(":/space/images/space_hiscore.png");
	case ResourceId::SpaceLabelLife:
		return QStringLiteral(":/space/images/space_label_life.png");
	case ResourceId::SpaceLabelScore:
		return QStringLiteral(":/space/images/space_label_score.png");
	case ResourceId::SpaceLabelTime:
		return QStringLiteral(":/space/images/space_label_time.png");
	case ResourceId::SpaceLife:
		return QStringLiteral(":/space/images/space_life.png");
	case ResourceId::SpaceLifeOver:
		return QStringLiteral(":/space/images/space_life_over.png");
	case ResourceId::SpaceMainMenuBackground:
		return QStringLiteral(":/space/images/space_mainmenu_bg.png");
	case ResourceId::SpaceMenuThumbnail:
		return QStringLiteral(":/space/images/space_menu_thumb.png");
	case ResourceId::SpaceOption:
		return QStringLiteral(":/space/images/space_option.png");
	case ResourceId::SpaceReturn:
		return QStringLiteral(":/space/images/space_return.png");
	case ResourceId::SpaceShip:
		return QStringLiteral(":/space/images/space_ship.png");
	case ResourceId::SpaceStars:
		return QStringLiteral(":/space/images/space_stars.png");
	case ResourceId::SpaceStart:
		return QStringLiteral(":/space/images/space_start.png");
	case ResourceId::SpaceSoundBackground:
		return QStringLiteral(":/space/sounds/space_bg.wav");
	case ResourceId::SpaceSoundBlast:
		return QStringLiteral(":/space/sounds/space_blast.wav");
	case ResourceId::SpaceSoundPlaneOut:
		return QStringLiteral(":/space/sounds/space_planeout.wav");
	case ResourceId::SpaceSoundShoot:
		return QStringLiteral(":/space/sounds/space_shoot.wav");
	case ResourceId::SpaceSoundWordOut:
		return QStringLiteral(":/space/sounds/space_wordout.wav");
	case ResourceId::SpaceSoundUpgrade:
		return QStringLiteral(":/space/sounds/upgrade.wav");
	}

	return QString();
}

int StateFrameIndex(ResourceState state)
{
	switch (state)
	{
	case ResourceState::Normal:
		return 0;
	case ResourceState::Hover:
		return 1;
	case ResourceState::Pressed:
		return 2;
	}

	return 0;
}

} // namespace

const ResourceService &ResourceService::instance()
{
	static const ResourceService s_service;
	return s_service;
}

QString ResourceService::path(ResourceId resourceId) const
{
	return ResourcePath(resourceId);
}

bool ResourceService::exists(ResourceId resourceId) const
{
	const QString resourcePath = path(resourceId);
	return !resourcePath.isEmpty() && QFile::exists(resourcePath);
}

QPixmap ResourceService::pixmap(ResourceId resourceId) const
{
	const int cacheKey = static_cast<int>(resourceId);
	const auto cachedPixmap = m_pixmapCache.constFind(cacheKey);
	if (cachedPixmap != m_pixmapCache.constEnd())
	{
		return cachedPixmap.value();
	}

	const QString resourcePath = path(resourceId);
	QPixmap loadedPixmap(resourcePath);
	if (loadedPixmap.isNull())
	{
		qWarning() << "Missing or invalid pixmap resource" << static_cast<int>(resourceId) << resourcePath;
		loadedPixmap = missingPixmap();
	}

	m_pixmapCache.insert(cacheKey, loadedPixmap);
	return loadedPixmap;
}

QPixmap ResourceService::spriteFramePixmap(ResourceId resourceId, int frameCount, int frameIndex) const
{
	return gridSpriteFramePixmap(resourceId, frameCount, 1, frameCount, frameIndex);
}

QPixmap ResourceService::gridSpriteFramePixmap(ResourceId resourceId, int columns, int rows, int frameCount,
	int frameIndex) const
{
	if (columns <= 0 || rows <= 0 || frameCount <= 0)
	{
		return missingPixmap();
	}

	const int normalizedFrameCount = qMin(frameCount, columns * rows);
	if (normalizedFrameCount <= 0)
	{
		return missingPixmap();
	}

	const int normalizedFrameIndex = ((frameIndex % normalizedFrameCount) + normalizedFrameCount)
		% normalizedFrameCount;
	const QString cacheKey = QStringLiteral("%1:%2:%3:%4:%5")
		.arg(static_cast<int>(resourceId))
		.arg(columns)
		.arg(rows)
		.arg(normalizedFrameCount)
		.arg(normalizedFrameIndex);
	const auto cachedFrame = m_spriteFrameCache.constFind(cacheKey);
	if (cachedFrame != m_spriteFrameCache.constEnd())
	{
		return cachedFrame.value();
	}

	const bool resourceAvailable = exists(resourceId);
	const QPixmap sourcePixmap = pixmap(resourceId);
	if (!resourceAvailable || sourcePixmap.isNull())
	{
		return missingPixmap();
	}

	const int frameWidth = sourcePixmap.width() / columns;
	const int frameHeight = sourcePixmap.height() / rows;
	if (frameWidth <= 0 || frameHeight <= 0)
	{
		return missingPixmap();
	}

	const int column = normalizedFrameIndex % columns;
	const int row = normalizedFrameIndex / columns;
	const QPixmap frame = sourcePixmap.copy(column * frameWidth, row * frameHeight, frameWidth, frameHeight);
	m_spriteFrameCache.insert(cacheKey, frame);
	return frame;
}

QPixmap ResourceService::statePixmap(ResourceId resourceId, ResourceState state) const
{
	const int stateCount = 3;
	return spriteFramePixmap(resourceId, stateCount, StateFrameIndex(state));
}

QIcon ResourceService::icon(ResourceId resourceId) const
{
	const int cacheKey = static_cast<int>(resourceId);
	const auto cachedIcon = m_iconCache.constFind(cacheKey);
	if (cachedIcon != m_iconCache.constEnd())
	{
		return cachedIcon.value();
	}

	QIcon icon;
	if (!exists(resourceId))
	{
		icon = QIcon(missingPixmap());
	}
	else
	{
		icon = QIcon(path(resourceId));
	}

	m_iconCache.insert(cacheKey, icon);
	return icon;
}

void ResourceService::preloadPixmap(ResourceId resourceId) const
{
	(void)pixmap(resourceId);
}

QPixmap ResourceService::missingPixmap() const
{
	QPixmap placeholder(QSize(64, 64));
	placeholder.fill(QColor(240, 240, 240));

	QPainter painter(&placeholder);
	painter.setRenderHint(QPainter::Antialiasing, true);
	painter.setPen(QPen(QColor(180, 40, 40), 3));
	painter.drawLine(12, 12, 52, 52);
	painter.drawLine(52, 12, 12, 52);
	painter.setPen(QPen(QColor(90, 90, 90), 1));
	painter.drawRect(0, 0, 63, 63);

	return placeholder;
}

} // namespace typegame
