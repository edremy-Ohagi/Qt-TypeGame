/* -------------------------------------------------------------------------
//    文件名      ：    state_strip_button.h
//    创建者      ：    edremy <1104615494@qq.com>
//    创建时间    ：    2026-05-06
//    功能描述    ：    共享三态图片按钮控件
// -------------------------------------------------------------------------*/

#ifndef __TYPEGAME_STATE_STRIP_BUTTON_H__
#define __TYPEGAME_STATE_STRIP_BUTTON_H__

#include <QPixmap>
#include <QToolButton>

#include "common/resources/resource_service.h"

class QPaintEvent;

namespace typegame {

class StateStripButton : public QToolButton
{
public:
	explicit StateStripButton(ResourceId imageId, const QString &toolTip, QWidget *pParent = nullptr);

	QSize naturalSize() const;

protected:
	void paintEvent(QPaintEvent *pEvent) override;

private:
	QPixmap currentPixmap() const;

	QPixmap m_normalPixmap;
	QPixmap m_hoverPixmap;
	QPixmap m_pressedPixmap;
};

} // namespace typegame

#endif // __TYPEGAME_STATE_STRIP_BUTTON_H__
