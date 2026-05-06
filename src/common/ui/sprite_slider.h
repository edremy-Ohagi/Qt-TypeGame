/* -------------------------------------------------------------------------
//    文件名      ：    sprite_slider.h
//    创建者      ：    edremy <1104615494@qq.com>
//    创建时间    ：    2026-05-06
//    功能描述    ：    使用精灵图手柄绘制的通用滑块控件
// -------------------------------------------------------------------------*/

#ifndef __TYPEGAME_SPRITE_SLIDER_H__
#define __TYPEGAME_SPRITE_SLIDER_H__

#include <QPixmap>
#include <QSize>
#include <QSlider>

class QPaintEvent;

namespace typegame {

class SpriteSlider : public QSlider
{
public:
	explicit SpriteSlider(Qt::Orientation orientation, QWidget *pParent = nullptr);

	QSize sizeHint() const override;
	QSize minimumSizeHint() const override;

protected:
	void paintEvent(QPaintEvent *pEvent) override;

private:
	QPixmap handlePixmap(bool pressed) const;
	QRect grooveRect() const;
	QRect handleRect() const;
	QSize handleSize() const;
};

} // namespace typegame

#endif // __TYPEGAME_SPRITE_SLIDER_H__
