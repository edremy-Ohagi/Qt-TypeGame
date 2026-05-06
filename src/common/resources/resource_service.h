/* -------------------------------------------------------------------------
//    文件名      ：    resource_service.h
//    创建者      ：    edremy <1104615494@qq.com>
//    创建时间    ：    2026-05-03
//    功能描述    ：    集中式 Qt 资源查找服务
// -------------------------------------------------------------------------*/

#ifndef __TYPEGAME_RESOURCE_SERVICE_H__
#define __TYPEGAME_RESOURCE_SERVICE_H__

#include <QHash>
#include <QIcon>
#include <QPixmap>
#include <QString>

namespace typegame {

enum class ResourceId
{
	AppIcon,
	AppIconMenu,
	CommonCancel,
	CommonDefault,
	CommonMainDialogBackground,
	CommonMainDialogExit,
	CommonMainDialogReplay,
	CommonNo,
	CommonOk,
	CommonPublicEnd,
	CommonPublicExit,
	CommonPublicPause,
	CommonPublicSetup,
	CommonPublicStart,
	CommonSliderBackground,
	CommonSliderHandle,
	CommonYes,
	CommonSoundAnimatedButtonClick,
	CommonSoundAnimatedButtonEnter,
	CommonSoundButtonClick,
	CommonSoundGlide,
	CommonSoundType,
	AppleBackground,
	AppleMenuThumbnail,
	AppleBad,
	AppleBasket,
	AppleDialogBackground,
	AppleDialogEnd,
	AppleDialogNext,
	AppleDialogReplay,
	AppleNormal,
	AppleSetup,
	AppleSmall,
	AppleSoundBackground,
	AppleSoundInput,
	SpaceSetup,
	SpaceCheckboxButton,
	SpaceBackground,
	SpaceBomb,
	SpaceCaptionBack,
	SpaceEnemyAircraft,
	SpaceEnemyMeteor,
	SpaceExit,
	SpaceExplosion,
	SpaceHighScoreBackground,
	SpaceHighScore,
	SpaceLabelLife,
	SpaceLabelScore,
	SpaceLabelTime,
	SpaceLife,
	SpaceLifeOver,
	SpaceMainMenuBackground,
	SpaceMenuThumbnail,
	SpaceOption,
	SpaceReturn,
	SpaceShip,
	SpaceStars,
	SpaceStart,
	SpaceSoundBackground,
	SpaceSoundBlast,
	SpaceSoundPlaneOut,
	SpaceSoundShoot,
	SpaceSoundWordOut,
	SpaceSoundUpgrade
};

enum class ResourceState
{
	Normal,
	Hover,
	Pressed
};

class ResourceService
{
public:
	static const ResourceService &instance();

	ResourceService(const ResourceService &other) = delete;
	ResourceService &operator=(const ResourceService &other) = delete;

	QString path(ResourceId resourceId) const;
	bool exists(ResourceId resourceId) const;
	QPixmap pixmap(ResourceId resourceId) const;
	QPixmap spriteFramePixmap(ResourceId resourceId, int frameCount, int frameIndex) const;
	QPixmap gridSpriteFramePixmap(ResourceId resourceId, int columns, int rows, int frameCount, int frameIndex) const;
	QPixmap statePixmap(ResourceId resourceId, ResourceState state) const;
	QIcon icon(ResourceId resourceId) const;
	void preloadPixmap(ResourceId resourceId) const;
	QPixmap missingPixmap() const;

private:
	ResourceService() = default;
	~ResourceService() = default;

	mutable QHash<int, QPixmap> m_pixmapCache;
	mutable QHash<QString, QPixmap> m_spriteFrameCache;
	mutable QHash<int, QIcon> m_iconCache;
};

} // namespace typegame

#endif // __TYPEGAME_RESOURCE_SERVICE_H__
