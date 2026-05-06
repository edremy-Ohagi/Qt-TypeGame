#include "app/main_window.h"

#include <QColor>
#include <QFrame>
#include <QFont>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPalette>
#include <QPainter>
#include <QPaintEvent>
#include <QPen>
#include <QPixmap>
#include <QSize>
#include <QSizePolicy>
#include <QStackedWidget>
#include <QString>
#include <QToolButton>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>
#include <QtGlobal>

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include "apple/apple_view.h"
#include "common/resources/resource_service.h"
#include "space/space_view.h"

namespace typegame {
namespace {

const int MAIN_MENU_PAGE_INDEX = 0;
const int DEFERRED_MAIN_MENU_RESOURCE_DELAY_MS = 225;
const double gs_windowAspectRatio = 4.0 / 3.0;

#ifdef Q_OS_WIN
bool IsLeftSizingEdge(WPARAM edge)
{
	return edge == WMSZ_LEFT || edge == WMSZ_TOPLEFT || edge == WMSZ_BOTTOMLEFT;
}

bool IsTopSizingEdge(WPARAM edge)
{
	return edge == WMSZ_TOP || edge == WMSZ_TOPLEFT || edge == WMSZ_TOPRIGHT;
}

bool IsHorizontalSizingEdge(WPARAM edge)
{
	return edge == WMSZ_LEFT || edge == WMSZ_RIGHT;
}

bool IsVerticalSizingEdge(WPARAM edge)
{
	return edge == WMSZ_TOP || edge == WMSZ_BOTTOM;
}

void ApplyAspectRatioToRect(RECT *pRect, WPARAM edge, int minWidth, int minHeight)
{
	int width = qMax(minWidth, static_cast<int>(pRect->right - pRect->left));
	int height = qMax(minHeight, static_cast<int>(pRect->bottom - pRect->top));

	if (IsHorizontalSizingEdge(edge))
	{
		height = qMax(minHeight, static_cast<int>(static_cast<double>(width) / gs_windowAspectRatio));
	}
	else if (IsVerticalSizingEdge(edge))
	{
		width = qMax(minWidth, static_cast<int>(static_cast<double>(height) * gs_windowAspectRatio));
	}
	else if (static_cast<double>(width) / static_cast<double>(height) > gs_windowAspectRatio)
	{
		width = qMax(minWidth, static_cast<int>(static_cast<double>(height) * gs_windowAspectRatio));
	}
	else
	{
		height = qMax(minHeight, static_cast<int>(static_cast<double>(width) / gs_windowAspectRatio));
	}

	if (IsLeftSizingEdge(edge))
	{
		pRect->left = pRect->right - width;
	}
	else
	{
		pRect->right = pRect->left + width;
	}

	if (IsTopSizingEdge(edge))
	{
		pRect->top = pRect->bottom - height;
	}
	else
	{
		pRect->bottom = pRect->top + height;
	}
}
#endif

class ResourceBackgroundFrame : public QFrame
{
public:
	explicit ResourceBackgroundFrame(ResourceId backgroundId, QWidget *pParent = nullptr)
		: QFrame(pParent)
		, m_backgroundId(backgroundId)
	{
		setMinimumSize(720, 420);
		setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
	}

protected:
	void paintEvent(QPaintEvent *pEvent) override
	{
		Q_UNUSED(pEvent);

		QPainter painter(this);
		painter.fillRect(rect(), QColor(235, 247, 255));

		const QPixmap backgroundPixmap = ResourceService::instance().pixmap(m_backgroundId);
		if (!backgroundPixmap.isNull())
		{
			const QPixmap scaledPixmap = backgroundPixmap.scaled(size(), Qt::KeepAspectRatioByExpanding,
				Qt::SmoothTransformation);
			const int x = (width() - scaledPixmap.width()) / 2;
			const int y = (height() - scaledPixmap.height()) / 2;
			painter.drawPixmap(x, y, scaledPixmap);
		}

		painter.setPen(QPen(QColor(145, 185, 220), 1));
		painter.drawRect(rect().adjusted(0, 0, -1, -1));
	}

private:
	ResourceId m_backgroundId;
};

QLabel *CreateImageLabel(const QSize &targetSize, QWidget *pParent)
{
	QLabel *pImageLabel = new QLabel(pParent);
	pImageLabel->setFixedSize(targetSize);
	pImageLabel->setAlignment(Qt::AlignCenter);
	return pImageLabel;
}

void ApplyWindowColor(QWidget *pWidget, const QColor &color)
{
	if (pWidget == nullptr)
	{
		return;
	}

	QPalette palette = pWidget->palette();
	palette.setColor(QPalette::Window, color);
	pWidget->setPalette(palette);
	pWidget->setAutoFillBackground(true);
}

void ApplyLabelTextColor(QLabel *pLabel, const QColor &color)
{
	if (pLabel == nullptr)
	{
		return;
	}

	QPalette palette = pLabel->palette();
	palette.setColor(QPalette::WindowText, color);
	pLabel->setPalette(palette);
}

void ApplyGameCardStyle(QToolButton *pCardButton)
{
	if (pCardButton == nullptr)
	{
		return;
	}

	pCardButton->setStyleSheet(QStringLiteral(
		"QToolButton {"
		"  background-color: #fbfdff;"
		"  border: 2px solid #d2e5f5;"
		"  border-radius: 4px;"
		"  color: #111111;"
		"  font-size: 16px;"
		"  padding: 8px;"
		"}"
		"QToolButton:hover { border-color: #4c9df0; background-color: #ffffff; }"
		"QToolButton:pressed { background-color: #e8f4ff; }"));
}

void ApplyMainMenuTextStyle(QLabel *pBrandTitleLabel, QLabel *pSectionTitleLabel, QToolButton *pAppleCardButton,
	QToolButton *pSpaceCardButton)
{
	if (pBrandTitleLabel != nullptr)
	{
		QFont titleFont = pBrandTitleLabel->font();
		titleFont.setFamily(QStringLiteral("Microsoft YaHei UI"));
		titleFont.setPixelSize(34);
		titleFont.setWeight(QFont::Medium);
		pBrandTitleLabel->setFont(titleFont);
		ApplyLabelTextColor(pBrandTitleLabel, QColor(255, 255, 255));
	}
	if (pSectionTitleLabel != nullptr)
	{
		QFont sectionFont = pSectionTitleLabel->font();
		sectionFont.setPixelSize(18);
		sectionFont.setBold(true);
		pSectionTitleLabel->setFont(sectionFont);
		ApplyLabelTextColor(pSectionTitleLabel, QColor(17, 17, 17));
	}

	QFont cardFont;
	cardFont.setPixelSize(16);
	if (pAppleCardButton != nullptr)
	{
		pAppleCardButton->setFont(cardFont);
	}
	if (pSpaceCardButton != nullptr)
	{
		pSpaceCardButton->setFont(cardFont);
	}
}

void PreloadDeferredGamePixmaps()
{
	const ResourceService &resourceService = ResourceService::instance();
	resourceService.preloadPixmap(ResourceId::AppleBackground);
	resourceService.preloadPixmap(ResourceId::AppleBasket);
	resourceService.preloadPixmap(ResourceId::AppleNormal);
	resourceService.preloadPixmap(ResourceId::AppleSmall);
	resourceService.preloadPixmap(ResourceId::SpaceBackground);
	resourceService.preloadPixmap(ResourceId::SpaceShip);
	resourceService.preloadPixmap(ResourceId::SpaceEnemyAircraft);
	resourceService.preloadPixmap(ResourceId::SpaceEnemyMeteor);
	resourceService.preloadPixmap(ResourceId::SpaceStart);
	resourceService.preloadPixmap(ResourceId::SpaceOption);
	resourceService.preloadPixmap(ResourceId::SpaceExit);
}

} // namespace

MainWindow::MainWindow(QWidget *pParent)
	: QMainWindow(pParent)
	, m_pStackedWidget(nullptr)
	, m_pMainMenuPage(nullptr)
	, m_pHeaderIconLabel(nullptr)
	, m_pBrandTitleLabel(nullptr)
	, m_pSectionTitleLabel(nullptr)
	, m_pAppleCardButton(nullptr)
	, m_pSpaceCardButton(nullptr)
	, m_pApplePage(nullptr)
	, m_pSpacePage(nullptr)
	, m_deferredMainMenuResourcesScheduled(false)
{
	initUi();
}

MainWindow::~MainWindow() = default;

void MainWindow::initUi()
{
	setWindowTitle(tr("Kingsoft Typewriting Qt"));
	setMinimumSize(800, 600);
	resize(960, 720);

	m_pStackedWidget = new QStackedWidget(this);
	m_pMainMenuPage = createMainMenuPage();

	m_pStackedWidget->addWidget(m_pMainMenuPage);
	m_pStackedWidget->setCurrentIndex(MAIN_MENU_PAGE_INDEX);

	setCentralWidget(m_pStackedWidget);
}

#ifdef Q_OS_WIN
bool MainWindow::nativeEvent(const QByteArray &eventType, void *pMessage, long *pResult)
{
	Q_UNUSED(eventType);

	MSG *pMessageData = static_cast<MSG *>(pMessage);
	if (pMessageData != nullptr && pMessageData->message == WM_SIZING)
	{
		RECT *pRect = reinterpret_cast<RECT *>(pMessageData->lParam);
		if (pRect != nullptr)
		{
			ApplyAspectRatioToRect(pRect, pMessageData->wParam, minimumWidth(), minimumHeight());
			*pResult = TRUE;
			return true;
		}
	}

	return QMainWindow::nativeEvent(eventType, pMessage, pResult);
}
#endif

void MainWindow::showEvent(QShowEvent *pEvent)
{
	QMainWindow::showEvent(pEvent);
	scheduleDeferredMainMenuResources();
}

QWidget *MainWindow::createMainMenuPage()
{
	QWidget *pPage = new QWidget(this);
	pPage->setObjectName(QStringLiteral("mainMenuPage"));
	ApplyWindowColor(pPage, QColor(237, 247, 255));

	QVBoxLayout *pPageLayout = new QVBoxLayout(pPage);
	pPageLayout->setContentsMargins(0, 0, 0, 0);
	pPageLayout->setSpacing(0);
	pPageLayout->addWidget(createHeader(pPage));

	QWidget *pContentWidget = new QWidget(pPage);
	QVBoxLayout *pContentLayout = new QVBoxLayout(pContentWidget);
	pContentLayout->setContentsMargins(32, 34, 32, 28);
	pContentLayout->setSpacing(24);

	m_pSectionTitleLabel = new QLabel(tr("> Classic Games"), pContentWidget);
	m_pSectionTitleLabel->setObjectName(QStringLiteral("sectionTitle"));
	ApplyLabelTextColor(m_pSectionTitleLabel, QColor(17, 17, 17));

	QGridLayout *pGameGridLayout = new QGridLayout();
	pGameGridLayout->setHorizontalSpacing(34);
	pGameGridLayout->setVerticalSpacing(24);
	pGameGridLayout->setContentsMargins(32, 0, 0, 0);

	m_pAppleCardButton = createGameCard(tr("Apple"), pContentWidget);
	m_pSpaceCardButton = createGameCard(tr("Space"), pContentWidget);
	connect(m_pAppleCardButton, &QToolButton::clicked, this, [this]()
	{
		showApplePage();
	});
	connect(m_pSpaceCardButton, &QToolButton::clicked, this, [this]()
	{
		showSpacePage();
	});

	pGameGridLayout->addWidget(m_pAppleCardButton, 0, 0);
	pGameGridLayout->addWidget(m_pSpaceCardButton, 0, 1);
	pGameGridLayout->setColumnStretch(2, 1);

	pContentLayout->addWidget(m_pSectionTitleLabel);
	pContentLayout->addLayout(pGameGridLayout);
	pContentLayout->addStretch(1);

	pPageLayout->addWidget(pContentWidget, 1);

	return pPage;
}

QWidget *MainWindow::createHeader(QWidget *pParent)
{
	QFrame *pHeaderFrame = new QFrame(pParent);
	pHeaderFrame->setObjectName(QStringLiteral("mainHeader"));
	pHeaderFrame->setFixedHeight(132);
	ApplyWindowColor(pHeaderFrame, QColor(47, 137, 244));

	QHBoxLayout *pHeaderLayout = new QHBoxLayout(pHeaderFrame);
	pHeaderLayout->setContentsMargins(56, 18, 48, 18);
	pHeaderLayout->setSpacing(26);

	m_pHeaderIconLabel = CreateImageLabel(QSize(82, 82), pHeaderFrame);
	pHeaderLayout->addWidget(m_pHeaderIconLabel);

	m_pBrandTitleLabel = new QLabel(tr("Kingsoft Typewriting Qt"), pHeaderFrame);
	m_pBrandTitleLabel->setObjectName(QStringLiteral("brandTitle"));
	ApplyLabelTextColor(m_pBrandTitleLabel, QColor(255, 255, 255));
	pHeaderLayout->addWidget(m_pBrandTitleLabel);
	pHeaderLayout->addStretch(1);

	return pHeaderFrame;
}

QWidget *MainWindow::createScenePage(const QString &title, const QString &centerText, ResourceId backgroundId)
{
	QWidget *pPage = new QWidget(this);
	pPage->setObjectName(QStringLiteral("scenePage"));
	pPage->setStyleSheet(QStringLiteral(
		"QWidget#scenePage { background-color: #eaf5ff; }"
		"QLabel#sceneTitle { color: white; font-size: 24px; font-weight: 700; }"
		"QLabel#centerText {"
		"  color: #ffffff;"
		"  font-size: 28px;"
		"  font-weight: 700;"
		"  background-color: rgba(32, 74, 125, 150);"
		"  border-radius: 4px;"
		"  padding: 14px 24px;"
		"}"));

	QVBoxLayout *pPageLayout = new QVBoxLayout(pPage);
	pPageLayout->setContentsMargins(0, 0, 0, 0);
	pPageLayout->setSpacing(0);

	QFrame *pTopBar = new QFrame(pPage);
	pTopBar->setFixedHeight(70);
	pTopBar->setStyleSheet(QStringLiteral("QFrame { background-color: #2f89f4; border-bottom: 1px solid #2f77d6; }"));
	QHBoxLayout *pTopBarLayout = new QHBoxLayout(pTopBar);
	pTopBarLayout->setContentsMargins(20, 10, 28, 10);
	pTopBarLayout->setSpacing(16);
	pTopBarLayout->addWidget(createBackButton(pTopBar));

	QLabel *pTitleLabel = new QLabel(title, pTopBar);
	pTitleLabel->setObjectName(QStringLiteral("sceneTitle"));
	pTopBarLayout->addWidget(pTitleLabel);
	pTopBarLayout->addStretch(1);

	ResourceBackgroundFrame *pSceneFrame = new ResourceBackgroundFrame(backgroundId, pPage);
	QVBoxLayout *pSceneLayout = new QVBoxLayout(pSceneFrame);
	pSceneLayout->setContentsMargins(32, 32, 32, 32);
	pSceneLayout->addStretch(1);

	QLabel *pCenterTextLabel = new QLabel(centerText, pSceneFrame);
	pCenterTextLabel->setObjectName(QStringLiteral("centerText"));
	pCenterTextLabel->setAlignment(Qt::AlignCenter);
	pCenterTextLabel->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Maximum);
	pSceneLayout->addWidget(pCenterTextLabel, 0, Qt::AlignCenter);
	pSceneLayout->addStretch(1);

	pPageLayout->addWidget(pTopBar);
	pPageLayout->addWidget(pSceneFrame, 1);

	return pPage;
}

QToolButton *MainWindow::createGameCard(const QString &title, QWidget *pParent)
{
	QToolButton *pCardButton = new QToolButton(pParent);
	pCardButton->setText(title);
	pCardButton->setIconSize(QSize(190, 116));
	pCardButton->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
	pCardButton->setCursor(Qt::PointingHandCursor);
	pCardButton->setFixedSize(220, 170);
	pCardButton->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);

	return pCardButton;
}

QToolButton *MainWindow::createBackButton(QWidget *pParent)
{
	QToolButton *pBackButton = new QToolButton(pParent);
	pBackButton->setText(tr("Back"));
	pBackButton->setCursor(Qt::PointingHandCursor);
	pBackButton->setMinimumHeight(40);
	pBackButton->setStyleSheet(QStringLiteral(
		"QToolButton {"
		"  color: white;"
		"  background-color: rgba(255, 255, 255, 35);"
		"  border: 1px solid rgba(255, 255, 255, 90);"
		"  border-radius: 4px;"
		"  padding: 6px 12px;"
		"  font-size: 14px;"
		"}"
		"QToolButton:hover { background-color: rgba(255, 255, 255, 60); }"));

	connect(pBackButton, &QToolButton::clicked, this, [this]()
	{
		showMainMenuPage();
	});

	return pBackButton;
}

void MainWindow::showMainMenuPage()
{
	m_pStackedWidget->setCurrentIndex(MAIN_MENU_PAGE_INDEX);
}

void MainWindow::showApplePage()
{
	AppleView *pApplePage = ensureApplePage();
	m_pStackedWidget->setCurrentWidget(pApplePage);
	pApplePage->setFocus();
}

void MainWindow::showSpacePage()
{
	SpaceView *pSpacePage = ensureSpacePage();
	m_pStackedWidget->setCurrentWidget(pSpacePage);
	pSpacePage->setFocus();
}

void MainWindow::scheduleDeferredMainMenuResources()
{
	if (m_deferredMainMenuResourcesScheduled)
	{
		return;
	}

	m_deferredMainMenuResourcesScheduled = true;
	QTimer::singleShot(DEFERRED_MAIN_MENU_RESOURCE_DELAY_MS, this, [this]()
	{
		loadDeferredMainMenuResources();
	});
}

void MainWindow::loadDeferredMainMenuResources()
{
	const ResourceService &resourceService = ResourceService::instance();

	ApplyMainMenuTextStyle(m_pBrandTitleLabel, m_pSectionTitleLabel, m_pAppleCardButton, m_pSpaceCardButton);
	setWindowIcon(resourceService.icon(ResourceId::AppIconMenu));
	if (m_pHeaderIconLabel != nullptr)
	{
		m_pHeaderIconLabel->setPixmap(resourceService.pixmap(ResourceId::AppIconMenu));
	}
	if (m_pAppleCardButton != nullptr)
	{
		m_pAppleCardButton->setIcon(resourceService.icon(ResourceId::AppleMenuThumbnail));
		ApplyGameCardStyle(m_pAppleCardButton);
	}
	if (m_pSpaceCardButton != nullptr)
	{
		m_pSpaceCardButton->setIcon(resourceService.icon(ResourceId::SpaceMenuThumbnail));
		ApplyGameCardStyle(m_pSpaceCardButton);
	}

	QTimer::singleShot(0, this, []()
	{
		PreloadDeferredGamePixmaps();
	});
}

AppleView *MainWindow::ensureApplePage()
{
	if (m_pApplePage == nullptr)
	{
		m_pApplePage = new AppleView(this);
		connect(m_pApplePage, &AppleView::exitRequested, this, [this]()
		{
			showMainMenuPage();
		});
		m_pStackedWidget->addWidget(m_pApplePage);
	}

	return m_pApplePage;
}

SpaceView *MainWindow::ensureSpacePage()
{
	if (m_pSpacePage == nullptr)
	{
		m_pSpacePage = new SpaceView(this);
		connect(m_pSpacePage, &SpaceView::exitRequested, this, [this]()
		{
			showMainMenuPage();
		});
		m_pStackedWidget->addWidget(m_pSpacePage);
	}

	return m_pSpacePage;
}

} // namespace typegame
