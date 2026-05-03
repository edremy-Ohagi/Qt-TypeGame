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

class QByteArray;
class QStackedWidget;
class QToolButton;
class QString;
class QWidget;

namespace typegame {

class AppleView;

} // namespace typegame

namespace typegame {

enum class ResourceId;

} // namespace typegame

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

protected:
#ifdef Q_OS_WIN
	bool nativeEvent(const QByteArray &eventType, void *pMessage, long *pResult) override;
#endif

private:
	void initUi();
	QWidget *createMainMenuPage();
	QWidget *createHeader(QWidget *pParent);
	QWidget *createScenePage(const QString &title, const QString &centerText, ResourceId backgroundId);
	QToolButton *createGameCard(ResourceId imageId, const QString &title, QWidget *pParent);
	QToolButton *createBackButton(QWidget *pParent);
	void showMainMenuPage();
	void showApplePage();
	void showSpacePage();

	QStackedWidget *m_pStackedWidget;
	QWidget *m_pMainMenuPage;
	AppleView *m_pApplePage;
	QWidget *m_pSpacePage;
};

} // namespace typegame

#endif // __TYPEGAME_MAIN_WINDOW_H__
