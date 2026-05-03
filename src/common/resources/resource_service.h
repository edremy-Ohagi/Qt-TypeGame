/* -------------------------------------------------------------------------
//    文件名      ：    resource_service.h
//    创建者      ：    Codex
//    创建时间    ：    2026-05-03
//    功能描述    ：    Central Qt resource lookup service
//    版权信息    ：    Copyright (c) 2026
// -------------------------------------------------------------------------*/

#ifndef __TYPEGAME_RESOURCE_SERVICE_H__
#define __TYPEGAME_RESOURCE_SERVICE_H__

#include <QIcon>
#include <QPixmap>
#include <QString>

namespace typegame {

enum class ResourceId
{
	AppIcon,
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
	QPixmap statePixmap(ResourceId resourceId, ResourceState state) const;
	QIcon icon(ResourceId resourceId) const;
	QPixmap missingPixmap() const;

private:
	ResourceService() = default;
	~ResourceService() = default;
};

} // namespace typegame

#endif // __TYPEGAME_RESOURCE_SERVICE_H__
