/* -------------------------------------------------------------------------
//    文件名      ：    main_window.h
//    创建者      ：    Codex
//    创建时间    ：    2026-05-03
//    功能描述    ：    Main launcher window shell
//    版权信息    ：    Copyright (c) 2026
// -------------------------------------------------------------------------*/

#ifndef __TYPEGAME_MAIN_WINDOW_H__
#define __TYPEGAME_MAIN_WINDOW_H__

#include <QCoreApplication>
#include <QMainWindow>

class QLabel;
class QString;
class QWidget;

namespace typegame {

class MainWindow : public QMainWindow
{
public:
	Q_DECLARE_TR_FUNCTIONS(typegame::MainWindow)

public:
	explicit MainWindow(QWidget *pParent = nullptr);
	~MainWindow() override;

	MainWindow(const MainWindow &other) = delete;
	MainWindow &operator=(const MainWindow &other) = delete;

private:
	void initUi();
	void setStatusMessage(const QString &message);

	QLabel *m_statusLabel;
};

} // namespace typegame

#endif // __TYPEGAME_MAIN_WINDOW_H__
