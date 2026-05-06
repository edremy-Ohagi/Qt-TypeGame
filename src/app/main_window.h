/* -------------------------------------------------------------------------
//    文件名      ：    main_window.h
//    创建者      ：    edremy <1104615494@qq.com>
//    创建时间    ：    2026-05-03
//    功能描述    ：    主启动窗口框架
// -------------------------------------------------------------------------*/

#ifndef __TYPEGAME_MAIN_WINDOW_H__
#define __TYPEGAME_MAIN_WINDOW_H__

#include <QCoreApplication>
#include <QMainWindow>

class QByteArray;
class QLabel;
class QShowEvent;
class QStackedWidget;
class QToolButton;
class QString;
class QWidget;

namespace typegame {

class AppleView;
class SpaceView;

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
	void showEvent(QShowEvent *pEvent) override;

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
	AppleView *ensureApplePage();
	SpaceView *ensureSpacePage();
	void scheduleDeferredMainMenuImages();
	void loadDeferredMainMenuImages();
	void scheduleDeferredGamePreload();
	void preloadNextGamePixmap(int resourceIndex);

	QStackedWidget *m_pStackedWidget;
	QWidget *m_pMainMenuPage;
	QLabel *m_pHeaderIconLabel;
	QLabel *m_pBrandTitleLabel;
	QLabel *m_pSectionTitleLabel;
	QToolButton *m_pAppleCardButton;
	QToolButton *m_pSpaceCardButton;
	AppleView *m_pApplePage;
	SpaceView *m_pSpacePage;
	bool m_deferredMainMenuImagesScheduled;
	bool m_deferredGamePreloadScheduled;
};

} // namespace typegame

#endif // __TYPEGAME_MAIN_WINDOW_H__
