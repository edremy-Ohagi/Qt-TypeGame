#include "common/ui/state_strip_button.h"

#include <QPainter>
#include <QPaintEvent>
#include <QSizePolicy>

namespace typegame {

StateStripButton::StateStripButton(ResourceId imageId, const QString &toolTip, QWidget *pParent)
	: QToolButton(pParent)
	, m_normalPixmap(ResourceService::instance().statePixmap(imageId, ResourceState::Normal))
	, m_hoverPixmap(ResourceService::instance().statePixmap(imageId, ResourceState::Hover))
	, m_pressedPixmap(ResourceService::instance().statePixmap(imageId, ResourceState::Pressed))
{
	setToolTip(toolTip);
	setText(toolTip);
	setCursor(Qt::PointingHandCursor);
	setFocusPolicy(Qt::NoFocus);
	setMouseTracking(true);
	setAttribute(Qt::WA_TranslucentBackground, true);
	setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
}

QSize StateStripButton::naturalSize() const
{
	return m_normalPixmap.size();
}

void StateStripButton::paintEvent(QPaintEvent *pEvent)
{
	Q_UNUSED(pEvent);

	QPainter painter(this);
	painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
	if (!isEnabled())
	{
		painter.setOpacity(0.45);
	}
	painter.drawPixmap(rect(), currentPixmap());
}

QPixmap StateStripButton::currentPixmap() const
{
	if (isDown() && !m_pressedPixmap.isNull())
	{
		return m_pressedPixmap;
	}
	if (underMouse() && isEnabled() && !m_hoverPixmap.isNull())
	{
		return m_hoverPixmap;
	}

	return m_normalPixmap;
}

} // namespace typegame
