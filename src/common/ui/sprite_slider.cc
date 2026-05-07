#include "common/ui/sprite_slider.h"

#include <QColor>
#include <QPainter>
#include <QPaintEvent>
#include <QRect>
#include <QtGlobal>

#include "common/resources/resource_service.h"

namespace typegame {
namespace {

constexpr int gs_sliderHandleFrameCount = 2;
constexpr int gs_sliderNormalFrame = 0;
constexpr int gs_sliderPressedFrame = 1;
constexpr int gs_minimumHorizontalWidth = 120;
const QSize gs_fallbackHandleSize(11, 23);

} // namespace

SpriteSlider::SpriteSlider(Qt::Orientation orientation, QWidget *pParent)
	: QSlider(orientation, pParent)
{
	setMouseTracking(true);
	setFixedHeight(qMax(24, handleSize().height() + 1));
}

QSize SpriteSlider::sizeHint() const
{
	QSize hint = QSlider::sizeHint();
	if (orientation() == Qt::Horizontal)
	{
		hint.setWidth(qMax(gs_minimumHorizontalWidth, hint.width()));
		hint.setHeight(qMax(24, handleSize().height() + 1));
	}
	return hint;
}

QSize SpriteSlider::minimumSizeHint() const
{
	QSize hint = QSlider::minimumSizeHint();
	if (orientation() == Qt::Horizontal)
	{
		hint.setWidth(qMax(80, hint.width()));
		hint.setHeight(qMax(24, handleSize().height() + 1));
	}
	return hint;
}

void SpriteSlider::paintEvent(QPaintEvent *pEvent)
{
	if (orientation() != Qt::Horizontal)
	{
		QSlider::paintEvent(pEvent);
		return;
	}

	Q_UNUSED(pEvent);

	QPainter painter(this);
	painter.setRenderHint(QPainter::SmoothPixmapTransform, true);

	const QRect trackRect = grooveRect();
	const ResourceService &resourceService = ResourceService::instance();
	if (resourceService.exists(ResourceId::CommonSliderBackground))
	{
		painter.drawTiledPixmap(trackRect, resourceService.pixmap(ResourceId::CommonSliderBackground));
	}
	else
	{
		painter.fillRect(trackRect, QColor(169, 170, 163));
	}

	const QRect knobRect = handleRect();
	const QPixmap knobPixmap = handlePixmap(isSliderDown());
	if (!knobPixmap.isNull())
	{
		painter.drawPixmap(knobRect, knobPixmap);
	}
	else
	{
		painter.setPen(QColor(90, 90, 90));
		painter.setBrush(QColor(240, 240, 240));
		painter.drawRoundedRect(knobRect, 2, 2);
	}
}

QPixmap SpriteSlider::handlePixmap(bool pressed) const
{
	const int frameIndex = pressed ? gs_sliderPressedFrame : gs_sliderNormalFrame;
	const QPixmap frame = ResourceService::instance().spriteFramePixmap(ResourceId::CommonSliderHandle,
		gs_sliderHandleFrameCount, frameIndex);
	return frame.scaled(handleSize(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
}

QRect SpriteSlider::grooveRect() const
{
	const int trackHeight = 4;
	return QRect(0, height() / 2 - trackHeight / 2, width(), trackHeight);
}

QRect SpriteSlider::handleRect() const
{
	const QSize knobSize = handleSize();
	const int availableWidth = qMax(0, width() - knobSize.width());
	int x = 0;
	if (maximum() > minimum())
	{
		const double ratio = static_cast<double>(value() - minimum()) / static_cast<double>(maximum() - minimum());
		x = qBound(0, static_cast<int>(ratio * static_cast<double>(availableWidth) + 0.5), availableWidth);
	}

	return QRect(x, height() / 2 - knobSize.height() / 2, knobSize.width(), knobSize.height());
}

QSize SpriteSlider::handleSize() const
{
	const ResourceService &resourceService = ResourceService::instance();
	if (resourceService.exists(ResourceId::CommonSliderHandle))
	{
		const QPixmap strip(resourceService.path(ResourceId::CommonSliderHandle));
		const int frameWidth = strip.width() / gs_sliderHandleFrameCount;
		if (!strip.isNull() && frameWidth > 0 && strip.height() > 0)
		{
			return QSize(frameWidth, strip.height());
		}
	}

	return gs_fallbackHandleSize;
}

} // namespace typegame
