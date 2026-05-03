#include "app/main_window.h"

#include <QFont>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSize>
#include <QSizePolicy>
#include <QString>
#include <QVBoxLayout>
#include <QWidget>

#include "common/resources/resource_service.h"

namespace typegame {

MainWindow::MainWindow(QWidget *pParent)
	: QMainWindow(pParent)
	, m_statusLabel(nullptr)
{
	initUi();
}

MainWindow::~MainWindow() = default;

void MainWindow::initUi()
{
	const ResourceService &resourceService = ResourceService::instance();

	setWindowTitle(tr("TypeGame"));
	setWindowIcon(resourceService.icon(ResourceId::CommonPublicStart));
	setMinimumSize(640, 360);

	QWidget *pCentralWidget = new QWidget(this);
	QVBoxLayout *pMainLayout = new QVBoxLayout(pCentralWidget);
	pMainLayout->setContentsMargins(48, 40, 48, 40);
	pMainLayout->setSpacing(20);

	QLabel *pTitleLabel = new QLabel(tr("TypeGame"), pCentralWidget);
	QFont titleFont = pTitleLabel->font();
	titleFont.setPointSize(24);
	titleFont.setBold(true);
	pTitleLabel->setFont(titleFont);
	pTitleLabel->setAlignment(Qt::AlignCenter);

	QLabel *pSubtitleLabel = new QLabel(tr("Choose a game module."), pCentralWidget);
	pSubtitleLabel->setAlignment(Qt::AlignCenter);

	QHBoxLayout *pButtonLayout = new QHBoxLayout();
	pButtonLayout->setSpacing(16);

	QPushButton *pAppleButton = new QPushButton(tr("Apple"), pCentralWidget);
	QPushButton *pSpaceButton = new QPushButton(tr("Space"), pCentralWidget);
	pAppleButton->setIcon(resourceService.icon(ResourceId::AppleNormal));
	pSpaceButton->setIcon(resourceService.icon(ResourceId::SpaceShip));
	pAppleButton->setIconSize(QSize(24, 24));
	pSpaceButton->setIconSize(QSize(24, 24));
	pAppleButton->setMinimumHeight(40);
	pSpaceButton->setMinimumHeight(40);
	pAppleButton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
	pSpaceButton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

	pButtonLayout->addWidget(pAppleButton);
	pButtonLayout->addWidget(pSpaceButton);

	m_statusLabel = new QLabel(tr("Foundation shell"), pCentralWidget);
	m_statusLabel->setAlignment(Qt::AlignCenter);
	m_statusLabel->setWordWrap(true);

	connect(pAppleButton, &QPushButton::clicked, this, [this]()
	{
		setStatusMessage(tr("Apple entry point placeholder."));
	});
	connect(pSpaceButton, &QPushButton::clicked, this, [this]()
	{
		setStatusMessage(tr("Space entry point placeholder."));
	});

	pMainLayout->addStretch(1);
	pMainLayout->addWidget(pTitleLabel);
	pMainLayout->addWidget(pSubtitleLabel);
	pMainLayout->addLayout(pButtonLayout);
	pMainLayout->addWidget(m_statusLabel);
	pMainLayout->addStretch(2);

	setCentralWidget(pCentralWidget);
}

void MainWindow::setStatusMessage(const QString &message)
{
	if (m_statusLabel != nullptr)
	{
		m_statusLabel->setText(message);
	}
}

} // namespace typegame
