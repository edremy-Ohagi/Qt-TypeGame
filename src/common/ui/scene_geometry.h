/* -------------------------------------------------------------------------
//    文件名      ：    scene_geometry.h
//    创建者      ：    edremy <1104615494@qq.com>
//    创建时间    ：    2026-05-06
//    功能描述    ：    背景场景等比缩放坐标计算工具
// -------------------------------------------------------------------------*/

#ifndef __TYPEGAME_SCENE_GEOMETRY_H__
#define __TYPEGAME_SCENE_GEOMETRY_H__

#include <QRectF>
#include <QSize>

namespace typegame {

class SceneGeometry
{
public:
	SceneGeometry() = delete;

	static QRectF sceneRectForSize(const QSize &size, const QSize &referenceSize);
	static double sceneScaleForRect(const QRectF &sceneRect, double referenceWidth);
	static double sceneScaleForSize(const QSize &size, const QSize &referenceSize);
	static QRectF scaledRect(const QRectF &sceneRect, double sceneScale, double x, double y, double width, double height);
};

} // namespace typegame

#endif // __TYPEGAME_SCENE_GEOMETRY_H__
