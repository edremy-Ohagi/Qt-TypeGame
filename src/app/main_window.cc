#include "app/main_window.h"

#include <QColor>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPaintEvent>
#include <QPen>
#include <QPixmap>
#include <QSize>
#include <QSizePolicy>
#include <QStackedWidget>
#include <QString>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWidget>

#include "common/resources/resource_service.h"

namespace typegame {
namespace {

const int MAIN_MENU_PAGE_INDEX = 0;
const int APPLE_PAGE_INDEX = 1;
const int SPACE_PAGE_INDEX = 2;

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

QLabel *CreateImageLabel(ResourceId imageId, const QSize &targetSize, QWidget *pParent)
{
	QLabel *pImageLabel = new QLabel(pParent);
	const QPixmap pixmap = ResourceService::instance().pixmap(imageId);
	pImageLabel->setPixmap(pixmap.scaled(targetSize, Qt::KeepAspectRatio, Qt::SmoothTransformation));
	pImageLabel->setFixedSize(targetSize);
	pImageLabel->setAlignment(Qt::AlignCenter);
	return pImageLabel;
}

} // namespace

MainWindow::MainWindow(QWidget *pParent)
	: QMainWindow(pParent)
	, m_pStackedWidget(nullptr)
	, m_pMainMenuPage(nullptr)
	, m_pApplePage(nullptr)
	, m_pSpacePage(nullptr)
{
	initUi();
}

MainWindow::~MainWindow() = default;

void MainWindow::initUi()
{
	const ResourceService &resourceService = ResourceService::instance();

	setWindowTitle(tr("TypeGame 2026"));
	setWindowIcon(resourceService.icon(ResourceId::CommonPublicStart));
	setMinimumSize(960, 640);
	resize(1160, 760);

	m_pStackedWidget = new QStackedWidget(this);
	m_pMainMenuPage = createMainMenuPage();
	m_pApplePage = createScenePage(tr("Apple"), tr("Ready"), ResourceId::AppleBackground);
	m_pSpacePage = createScenePage(tr("Space"), tr("Coming Soon"), ResourceId::SpaceMainMenuBackground);

	m_pStackedWidget->addWidget(m_pMainMenuPage);
	m_pStackedWidget->addWidget(m_pApplePage);
	m_pStackedWidget->addWidget(m_pSpacePage);
	m_pStackedWidget->setCurrentIndex(MAIN_MENU_PAGE_INDEX);

	setCentralWidget(m_pStackedWidget);
}

QWidget *MainWindow::createMainMenuPage()
{
	QWidget *pPage = new QWidget(this);
	pPage->setObjectName(QStringLiteral("mainMenuPage"));
	pPage->setStyleSheet(QStringLiteral(
		"QWidget#mainMenuPage { background-color: #edf7ff; }"
		"QLabel#sectionTitle { color: #111111; font-size: 18px; font-weight: 700; }"));

	QVBoxLayout *pPageLayout = new QVBoxLayout(pPage);
	pPageLayout->setContentsMargins(0, 0, 0, 0);
	pPageLayout->setSpacing(0);
	pPageLayout->addWidget(createHeader(pPage));

	QWidget *pContentWidget = new QWidget(pPage);
	QVBoxLayout *pContentLayout = new QVBoxLayout(pContentWidget);
	pContentLayout->setContentsMargins(32, 34, 32, 28);
	pContentLayout->setSpacing(24);

	QLabel *pSectionTitle = new QLabel(tr("> Classic Games"), pContentWidget);
	pSectionTitle->setObjectName(QStringLiteral("sectionTitle"));

	QGridLayout *pGameGridLayout = new QGridLayout();
	pGameGridLayout->setHorizontalSpacing(34);
	pGameGridLayout->setVerticalSpacing(24);
	pGameGridLayout->setContentsMargins(32, 0, 0, 0);

	QToolButton *pAppleCard = createGameCard(ResourceId::AppleBackground, tr("Apple"), pContentWidget);
	QToolButton *pSpaceCard = createGameCard(ResourceId::SpaceMainMenuBackground, tr("Space"), pContentWidget);
	connect(pAppleCard, &QToolButton::clicked, this, [this]()
	{
		showApplePage();
	});
	connect(pSpaceCard, &QToolButton::clicked, this, [this]()
	{
		showSpacePage();
	});

	pGameGridLayout->addWidget(pAppleCard, 0, 0);
	pGameGridLayout->addWidget(pSpaceCard, 0, 1);
	pGameGridLayout->setColumnStretch(2, 1);

	pContentLayout->addWidget(pSectionTitle);
	pContentLayout->addLayout(pGameGridLayout);
	pContentLayout->addStretch(1);

	pPageLayout->addWidget(pContentWidget, 1);

	return pPage;
}

QWidget *MainWindow::createHeader(QWidget *pParent)
{
	QFrame *pHeaderFrame = new QFrame(pParent);
	pHeaderFrame->setFixedHeight(132);
	pHeaderFrame->setStyleSheet(QStringLiteral(
		"QFrame {"
		"  background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 #2f89f4, stop:1 #65b5ff);"
		"  border-bottom: 1px solid #2f77d6;"
		"}"
		"QLabel#brandTitle { color: white; font-size: 34px; font-weight: 300; }"
		"QLabel#letterDecor { color: rgba(255, 255, 255, 90); font-size: 44px; font-weight: 700; }"));

	QHBoxLayout *pHeaderLayout = new QHBoxLayout(pHeaderFrame);
	pHeaderLayout->setContentsMargins(56, 18, 48, 18);
	pHeaderLayout->setSpacing(26);

	pHeaderLayout->addWidget(CreateImageLabel(ResourceId::AppleSmall, QSize(82, 82), pHeaderFrame));

	QLabel *pTitleLabel = new QLabel(tr("TypeGame 2026"), pHeaderFrame);
	pTitleLabel->setObjectName(QStringLiteral("brandTitle"));
	pHeaderLayout->addWidget(pTitleLabel);
	pHeaderLayout->addStretch(1);

	QLabel *pLetterDecorLabel = new QLabel(tr("ABC"), pHeaderFrame);
	pLetterDecorLabel->setObjectName(QStringLiteral("letterDecor"));
	pHeaderLayout->addWidget(pLetterDecorLabel);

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

QToolButton *MainWindow::createGameCard(ResourceId imageId, const QString &title, QWidget *pParent)
{
	QToolButton *pCardButton = new QToolButton(pParent);
	pCardButton->setText(title);
	pCardButton->setIcon(ResourceService::instance().icon(imageId));
	pCardButton->setIconSize(QSize(190, 116));
	pCardButton->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
	pCardButton->setCursor(Qt::PointingHandCursor);
	pCardButton->setFixedSize(220, 170);
	pCardButton->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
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

	return pCardButton;
}

QToolButton *MainWindow::createBackButton(QWidget *pParent)
{
	QToolButton *pBackButton = new QToolButton(pParent);
	pBackButton->setText(tr("Back"));
	pBackButton->setIcon(ResourceService::instance().icon(ResourceId::CommonPublicExit));
	pBackButton->setIconSize(QSize(22, 22));
	pBackButton->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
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
	m_pStackedWidget->setCurrentIndex(APPLE_PAGE_INDEX);
}

void MainWindow::showSpacePage()
{
	m_pStackedWidget->setCurrentIndex(SPACE_PAGE_INDEX);
}

} // namespace typegame
