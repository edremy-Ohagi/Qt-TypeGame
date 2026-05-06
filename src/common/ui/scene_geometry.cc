#include "common/ui/scene_geometry.h"

#include <QSizeF>
#include <QtGlobal>

namespace typegame {

QRectF SceneGeometry::sceneRectForSize(const QSize &size, const QSize &referenceSize)
{
	const int referenceWidth = qMax(1, referenceSize.width());
	const int referenceHeight = qMax(1, referenceSize.height());
	QSizeF backgroundSize(referenceWidth, referenceHeight);
	backgroundSize.scale(QSizeF(size), Qt::KeepAspectRatio);
	return QRectF((static_cast<double>(size.width()) - backgroundSize.width()) / 2.0,
		(static_cast<double>(size.height()) - backgroundSize.height()) / 2.0,
		backgroundSize.width(), backgroundSize.height());
}

double SceneGeometry::sceneScaleForRect(const QRectF &sceneRect, double referenceWidth)
{
	if (referenceWidth <= 0.0)
	{
		return 1.0;
	}

	return sceneRect.width() / referenceWidth;
}

double SceneGeometry::sceneScaleForSize(const QSize &size, const QSize &referenceSize)
{
	return sceneScaleForRect(sceneRectForSize(size, referenceSize), static_cast<double>(referenceSize.width()));
}

QRectF SceneGeometry::scaledRect(const QRectF &sceneRect, double sceneScale, double x, double y, double width,
	double height)
{
	return QRectF(sceneRect.left() + x * sceneScale, sceneRect.top() + y * sceneScale, width * sceneScale,
		height * sceneScale);
}

} // namespace typegame
