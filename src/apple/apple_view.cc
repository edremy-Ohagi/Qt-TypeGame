#include "apple/apple_view.h"

#include <QColor>
#include <QFont>
#include <QKeyEvent>
#include <QLabel>
#include <QPainter>
#include <QPaintEvent>
#include <QPen>
#include <QPixmap>
#include <QRect>
#include <QResizeEvent>
#include <QSize>
#include <QString>
#include <QToolButton>

#include "apple/apple_controller.h"
#include "common/resources/resource_service.h"

namespace typegame {
namespace {

const int gs_controlMargin = 18;
const int gs_controlHeight = 38;
const int gs_controlWidth = 92;
const int gs_controlSpacing = 8;
const int gs_statsMargin = 16;

} // namespace

AppleView::AppleView(QWidget *pParent)
	: QWidget(pParent)
	, m_pController(new AppleController(this))
	, m_pStatsLabel(nullptr)
	, m_pOverlayLabel(nullptr)
	, m_pStartButton(nullptr)
	, m_pSettingsButton(nullptr)
	, m_pPauseButton(nullptr)
	, m_pEndButton(nullptr)
	, m_pExitButton(nullptr)
{
	initUi();
}

AppleView::~AppleView() = default;

void AppleView::paintEvent(QPaintEvent *pEvent)
{
	Q_UNUSED(pEvent);

	QPainter painter(this);
	painter.fillRect(rect(), QColor(235, 247, 255));

	const QPixmap backgroundPixmap = ResourceService::instance().pixmap(ResourceId::AppleBackground);
	if (!backgroundPixmap.isNull())
	{
		const QPixmap scaledBackground = backgroundPixmap.scaled(size(), Qt::KeepAspectRatioByExpanding,
			Qt::SmoothTransformation);
		const int backgroundX = (width() - scaledBackground.width()) / 2;
		const int backgroundY = (height() - scaledBackground.height()) / 2;
		painter.drawPixmap(backgroundX, backgroundY, scaledBackground);
	}

	const AppleModel &model = m_pController->model();
	if (model.state() == AppleGameState::Playing || model.state() == AppleGameState::Paused)
	{
		const int thresholdY = static_cast<int>(model.failureThreshold(height()));
		painter.setPen(QPen(QColor(215, 64, 55, 180), 2, Qt::DashLine));
		painter.drawLine(0, thresholdY, width(), thresholdY);
	}

	if (model.state() != AppleGameState::Playing)
	{
		return;
	}

	const int appleSize = m_pController->appleDrawSize();
	const QPixmap applePixmap = ResourceService::instance().pixmap(ResourceId::AppleNormal)
		.scaled(QSize(appleSize, appleSize), Qt::KeepAspectRatio, Qt::SmoothTransformation);

	QFont letterFont = font();
	letterFont.setPointSize(22);
	letterFont.setBold(true);
	painter.setFont(letterFont);
	painter.setPen(QColor(255, 255, 255));

	for (const AppleEntity &apple : model.apples())
	{
		const QRect appleRect(static_cast<int>(apple.x), static_cast<int>(apple.y), appleSize, appleSize);
		painter.drawPixmap(appleRect, applePixmap);
		painter.drawText(appleRect.adjusted(0, 6, 0, 0), Qt::AlignCenter, QString(apple.letter));
	}
}

void AppleView::keyPressEvent(QKeyEvent *pEvent)
{
	if (pEvent->isAutoRepeat())
	{
		pEvent->ignore();
		return;
	}

	const QString text = pEvent->text();
	if (text.size() == 1 && text.at(0).isLetter())
	{
		m_pController->handleKey(text.at(0));
		pEvent->accept();
		return;
	}

	QWidget::keyPressEvent(pEvent);
}

void AppleView::resizeEvent(QResizeEvent *pEvent)
{
	QWidget::resizeEvent(pEvent);
	m_pController->setSceneSize(pEvent->size());
	layoutChildren();
	update();
}

void AppleView::initUi()
{
	setObjectName(QStringLiteral("appleView"));
	setFocusPolicy(Qt::StrongFocus);
	setMinimumSize(720, 420);
	setStyleSheet(QStringLiteral(
		"QLabel#appleStatsLabel {"
		"  color: #ffffff;"
		"  background-color: rgba(27, 54, 80, 170);"
		"  border-radius: 4px;"
		"  padding: 8px 12px;"
		"  font-size: 15px;"
		"  font-weight: 600;"
		"}"
		"QLabel#appleOverlayLabel {"
		"  color: #ffffff;"
		"  background-color: rgba(34, 70, 105, 175);"
		"  border-radius: 6px;"
		"  padding: 16px 24px;"
		"  font-size: 26px;"
		"  font-weight: 700;"
		"}"
		"QToolButton {"
		"  color: #17324a;"
		"  background-color: rgba(255, 255, 255, 220);"
		"  border: 1px solid rgba(74, 122, 156, 180);"
		"  border-radius: 4px;"
		"  font-size: 14px;"
		"  font-weight: 600;"
		"}"
		"QToolButton:hover { background-color: rgba(255, 255, 255, 245); border-color: #2f89f4; }"
		"QToolButton:pressed { background-color: rgba(214, 238, 255, 245); }"
		"QToolButton:disabled { color: rgba(23, 50, 74, 115); background-color: rgba(230, 238, 244, 185); }"));

	m_pStatsLabel = new QLabel(this);
	m_pStatsLabel->setObjectName(QStringLiteral("appleStatsLabel"));
	m_pStatsLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);

	m_pOverlayLabel = new QLabel(this);
	m_pOverlayLabel->setObjectName(QStringLiteral("appleOverlayLabel"));
	m_pOverlayLabel->setAlignment(Qt::AlignCenter);

	m_pStartButton = createControlButton(tr("Start"));
	m_pSettingsButton = createControlButton(tr("Settings"));
	m_pPauseButton = createControlButton(tr("Pause"));
	m_pEndButton = createControlButton(tr("End"));
	m_pExitButton = createControlButton(tr("Exit"));

	m_pSettingsButton->setEnabled(false);
	m_pSettingsButton->setToolTip(tr("Settings are not available in this MVP."));

	connect(m_pStartButton, &QToolButton::clicked, this, [this]()
	{
		m_pController->startGame();
		setFocus();
	});
	connect(m_pPauseButton, &QToolButton::clicked, this, [this]()
	{
		m_pController->togglePause();
		setFocus();
	});
	connect(m_pEndButton, &QToolButton::clicked, this, [this]()
	{
		m_pController->endGame();
		setFocus();
	});
	connect(m_pExitButton, &QToolButton::clicked, this, [this]()
	{
		m_pController->endGame();
		emit exitRequested();
	});
	connect(m_pController, &AppleController::sceneChanged, this, [this]()
	{
		updateScene();
	});
	connect(m_pController, &AppleController::gameFinished, this, [this](bool passed)
	{
		Q_UNUSED(passed);
		updateScene();
	});

	updateScene();
}

QToolButton *AppleView::createControlButton(const QString &text)
{
	QToolButton *pButton = new QToolButton(this);
	pButton->setText(text);
	pButton->setCursor(Qt::PointingHandCursor);
	pButton->setFocusPolicy(Qt::NoFocus);
	return pButton;
}

void AppleView::layoutChildren()
{
	m_pStatsLabel->adjustSize();
	m_pStatsLabel->setGeometry(gs_statsMargin, gs_statsMargin, qMax(300, m_pStatsLabel->sizeHint().width()),
		m_pStatsLabel->sizeHint().height());

	const int buttonCount = 5;
	const int totalButtonWidth = buttonCount * gs_controlWidth + (buttonCount - 1) * gs_controlSpacing;
	int currentX = gs_controlMargin;
	const int buttonY = qMax(gs_controlMargin, height() - gs_controlMargin - gs_controlHeight);
	if (totalButtonWidth + gs_controlMargin * 2 > width())
	{
		currentX = qMax(0, (width() - totalButtonWidth) / 2);
	}

	QToolButton *buttons[] = {m_pStartButton, m_pSettingsButton, m_pPauseButton, m_pEndButton, m_pExitButton};
	for (QToolButton *pButton : buttons)
	{
		pButton->setGeometry(currentX, buttonY, gs_controlWidth, gs_controlHeight);
		currentX += gs_controlWidth + gs_controlSpacing;
	}

	const int overlayMaxWidth = qMax(220, width() - 80);
	m_pOverlayLabel->setMaximumWidth(overlayMaxWidth);
	m_pOverlayLabel->adjustSize();
	const QSize overlaySize = m_pOverlayLabel->sizeHint();
	m_pOverlayLabel->setGeometry((width() - overlaySize.width()) / 2, (height() - overlaySize.height()) / 2,
		overlaySize.width(), overlaySize.height());
}

void AppleView::updateScene()
{
	updateStats();
	updateControls();
	updateOverlay();
	layoutChildren();
	update();
}

void AppleView::updateStats()
{
	const AppleModel &model = m_pController->model();
	m_pStatsLabel->setText(tr("Success: %1   Failure: %2   Accuracy: %3%")
		.arg(model.successCount())
		.arg(model.failureCount())
		.arg(model.accuracy(), 0, 'f', 1));
}

void AppleView::updateControls()
{
	const AppleGameState state = m_pController->model().state();
	m_pStartButton->setEnabled(state == AppleGameState::Idle || state == AppleGameState::End);
	m_pPauseButton->setEnabled(state == AppleGameState::Playing || state == AppleGameState::Paused);
	m_pPauseButton->setText(state == AppleGameState::Paused ? tr("Resume") : tr("Pause"));
	m_pEndButton->setEnabled(state == AppleGameState::Playing || state == AppleGameState::Paused);
}

void AppleView::updateOverlay()
{
	const AppleModel &model = m_pController->model();
	QString overlayText;
	switch (model.state())
	{
	case AppleGameState::Idle:
		overlayText = tr("Press Start to play");
		break;
	case AppleGameState::Playing:
		break;
	case AppleGameState::Paused:
		overlayText = tr("Paused");
		break;
	case AppleGameState::End:
		if (model.successCount() >= model.settings().targetSuccessCount)
		{
			overlayText = tr("Passed");
		}
		else if (model.failureCount() >= model.settings().failureLimit)
		{
			overlayText = tr("Failed");
		}
		else
		{
			overlayText = tr("Ended");
		}
		break;
	}

	m_pOverlayLabel->setText(overlayText);
	m_pOverlayLabel->setVisible(!overlayText.isEmpty());
}

} // namespace typegame
