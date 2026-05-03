#include "space/space_view.h"

#include <cmath>

#include <QColor>
#include <QFont>
#include <QKeyEvent>
#include <QLabel>
#include <QPainter>
#include <QPaintEvent>
#include <QPen>
#include <QPixmap>
#include <QRect>
#include <QRectF>
#include <QResizeEvent>
#include <QSize>
#include <QSizeF>
#include <QString>
#include <QToolButton>
#include <QtGlobal>

#include "common/resources/resource_service.h"
#include "space/space_controller.h"

namespace typegame {
namespace {

const int gs_backgroundWidth = 800;
const int gs_backgroundHeight = 600;
const int gs_hudMargin = 16;
const int gs_spriteColumns = 3;
const int gs_spriteRows = 4;
const int gs_aircraftFrameCount = 11;
const int gs_meteorFrameCount = 12;
const int gs_shipFrameCount = 11;
const int gs_animationTicksPerFrame = 5;
const int gs_animationCycleTicks = gs_animationTicksPerFrame * gs_aircraftFrameCount * gs_meteorFrameCount;

QRectF SceneRectForSize(const QSize &size)
{
	QSizeF backgroundSize(gs_backgroundWidth, gs_backgroundHeight);
	backgroundSize.scale(QSizeF(size), Qt::KeepAspectRatio);
	return QRectF((static_cast<double>(size.width()) - backgroundSize.width()) / 2.0,
		(static_cast<double>(size.height()) - backgroundSize.height()) / 2.0,
		backgroundSize.width(), backgroundSize.height());
}

double SceneScaleForSize(const QSize &size)
{
	return SceneRectForSize(size).width() / static_cast<double>(gs_backgroundWidth);
}

QRectF ScaledSceneRect(const QRectF &sceneRect, double sceneScale, double x, double y, double width, double height)
{
	return QRectF(sceneRect.left() + x * sceneScale, sceneRect.top() + y * sceneScale, width * sceneScale,
		height * sceneScale);
}

void DrawScaledPixmap(QPainter *pPainter, ResourceId resourceId, const QRectF &targetRect)
{
	if (pPainter == nullptr)
	{
		return;
	}

	const QPixmap pixmap = ResourceService::instance().pixmap(resourceId);
	if (!pixmap.isNull())
	{
		pPainter->drawPixmap(targetRect.toRect(), pixmap);
	}
}

QPixmap SpriteFrame(const QPixmap &spriteSheet, int frameCount, int frameIndex)
{
	if (spriteSheet.isNull() || frameCount <= 0)
	{
		return QPixmap();
	}

	const int frameWidth = spriteSheet.width() / gs_spriteColumns;
	const int frameHeight = spriteSheet.height() / gs_spriteRows;
	if (frameWidth <= 0 || frameHeight <= 0)
	{
		return QPixmap();
	}

	const int normalizedFrameIndex = qBound(0, frameIndex % frameCount, frameCount - 1);
	const int column = normalizedFrameIndex % gs_spriteColumns;
	const int row = normalizedFrameIndex / gs_spriteColumns;
	return spriteSheet.copy(column * frameWidth, row * frameHeight, frameWidth, frameHeight);
}

} // namespace

SpaceView::SpaceView(QWidget *pParent)
	: QWidget(pParent)
	, m_pController(new SpaceController(this))
	, m_pScoreLabel(nullptr)
	, m_pLifeLabel(nullptr)
	, m_pCountdownLabel(nullptr)
	, m_pOverlayLabel(nullptr)
	, m_pStartButton(nullptr)
	, m_pExitButton(nullptr)
	, m_animationFrame(0)
{
	initUi();
}

SpaceView::~SpaceView() = default;

void SpaceView::paintEvent(QPaintEvent *pEvent)
{
	Q_UNUSED(pEvent);

	QPainter painter(this);
	painter.setRenderHint(QPainter::Antialiasing, true);
	painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
	painter.fillRect(rect(), QColor(5, 10, 28));

	const QRectF sceneRect = SceneRectForSize(size());
	const double sceneScale = SceneScaleForSize(size());
	DrawScaledPixmap(&painter, ResourceId::SpaceBackground, sceneRect);

	const SpaceModel &model = m_pController->model();
	const QRectF lifeBarRect(sceneRect.center().x() - 106.0 * sceneScale,
		sceneRect.top() + 18.0 * sceneScale, 212.0 * sceneScale, 18.0 * sceneScale);
	painter.setPen(QPen(QColor(190, 216, 255, 180), 1));
	painter.setBrush(QColor(10, 20, 45, 170));
	painter.drawRoundedRect(lifeBarRect, 4.0 * sceneScale, 4.0 * sceneScale);
	const double lifeRatio = qBound(0.0, static_cast<double>(model.life()) / static_cast<double>(model.maxLife()), 1.0);
	const QRectF lifeFillRect = lifeBarRect.adjusted(2.0 * sceneScale, 2.0 * sceneScale,
		-2.0 * sceneScale, -2.0 * sceneScale);
	painter.setPen(Qt::NoPen);
	painter.setBrush(QColor(54, 198, 118, 215));
	painter.drawRoundedRect(QRectF(lifeFillRect.left(), lifeFillRect.top(), lifeFillRect.width() * lifeRatio,
		lifeFillRect.height()), 3.0 * sceneScale, 3.0 * sceneScale);

	const QPixmap aircraftPixmap = ResourceService::instance().pixmap(ResourceId::SpaceEnemyAircraft);
	const QPixmap meteorPixmap = ResourceService::instance().pixmap(ResourceId::SpaceEnemyMeteor);
	const QPixmap shipPixmap = ResourceService::instance().pixmap(ResourceId::SpaceShip);
	const int spriteFrameIndex = m_animationFrame / gs_animationTicksPerFrame;

	QFont letterFont = font();
	letterFont.setPointSize(qMax(12, static_cast<int>(18.0 * sceneScale)));
	letterFont.setBold(true);
	painter.setFont(letterFont);

	for (const SpaceEnemy &enemy : model.enemies())
	{
		const QRectF enemyRect = ScaledSceneRect(sceneRect, sceneScale, enemy.x, enemy.y, enemy.width, enemy.height);
		const bool isAircraft = enemy.type == SpaceEnemyType::Aircraft;
		const QPixmap enemyFrame = isAircraft
			? SpriteFrame(aircraftPixmap, gs_aircraftFrameCount, spriteFrameIndex + enemy.id)
			: SpriteFrame(meteorPixmap, gs_meteorFrameCount, spriteFrameIndex + enemy.id);
		if (!enemyFrame.isNull())
		{
			painter.drawPixmap(enemyRect.toRect(), enemyFrame);
		}

		const double labelSize = qMax(22.0, 26.0 * sceneScale);
		QRectF letterRect(enemyRect.center().x() - labelSize / 2.0,
			qMax(sceneRect.top() + 44.0 * sceneScale, enemyRect.top() - labelSize * 0.30), labelSize, labelSize);
		if (enemy.type == SpaceEnemyType::Meteor)
		{
			letterRect.moveCenter(enemyRect.center());
		}

		painter.setPen(QPen(QColor(255, 255, 255, 210), 1));
		painter.setBrush(QColor(19, 42, 84, 205));
		painter.drawRoundedRect(letterRect, 4.0 * sceneScale, 4.0 * sceneScale);
		painter.setPen(QColor(255, 242, 112));
		painter.drawText(letterRect.toRect(), Qt::AlignCenter, QString(enemy.letter));
	}

	const SpacePlayerShip &ship = model.playerShip();
	const QRectF shipRect = ScaledSceneRect(sceneRect, sceneScale, ship.x, ship.y, ship.width, ship.height);
	const QPixmap shipFrame = SpriteFrame(shipPixmap, gs_shipFrameCount, spriteFrameIndex);
	if (!shipFrame.isNull())
	{
		painter.drawPixmap(shipRect.toRect(), shipFrame);
	}
}

void SpaceView::keyPressEvent(QKeyEvent *pEvent)
{
	if (pEvent->key() == Qt::Key_Escape)
	{
		m_pController->resetGame();
		emit exitRequested();
		pEvent->accept();
		return;
	}

	QWidget::keyPressEvent(pEvent);
}

void SpaceView::resizeEvent(QResizeEvent *pEvent)
{
	QWidget::resizeEvent(pEvent);
	Q_UNUSED(pEvent);
	m_pController->setSceneSize(QSize(gs_backgroundWidth, gs_backgroundHeight));
	layoutChildren();
	update();
}

void SpaceView::initUi()
{
	setObjectName(QStringLiteral("spaceView"));
	setFocusPolicy(Qt::StrongFocus);
	setMinimumSize(800, 600);
	setStyleSheet(QStringLiteral(
		"QLabel#spaceHudLabel {"
		"  color: #ffffff;"
		"  background-color: rgba(8, 18, 42, 178);"
		"  border: 1px solid rgba(142, 190, 255, 150);"
		"  border-radius: 4px;"
		"  padding: 5px 10px;"
		"  font-size: 14px;"
		"  font-weight: 700;"
		"}"
		"QLabel#spaceOverlayLabel {"
		"  color: #ffffff;"
		"  background-color: rgba(8, 18, 42, 188);"
		"  border: 1px solid rgba(142, 190, 255, 150);"
		"  border-radius: 6px;"
		"  padding: 14px 22px;"
		"  font-size: 24px;"
		"  font-weight: 700;"
		"}"
		"QToolButton#spaceMenuButton {"
		"  color: #ffffff;"
		"  background-color: rgba(39, 107, 215, 210);"
		"  border: 1px solid rgba(205, 228, 255, 190);"
		"  border-radius: 4px;"
		"  padding: 8px 18px;"
		"  font-size: 16px;"
		"  font-weight: 700;"
		"}"
		"QToolButton#spaceMenuButton:hover { background-color: rgba(64, 137, 234, 230); }"
		"QToolButton#spaceMenuButton:pressed { background-color: rgba(29, 82, 172, 230); }"));

	m_pController->setSceneSize(QSize(gs_backgroundWidth, gs_backgroundHeight));

	m_pScoreLabel = new QLabel(this);
	m_pScoreLabel->setObjectName(QStringLiteral("spaceHudLabel"));
	m_pScoreLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);

	m_pLifeLabel = new QLabel(this);
	m_pLifeLabel->setObjectName(QStringLiteral("spaceHudLabel"));
	m_pLifeLabel->setAlignment(Qt::AlignCenter);

	m_pCountdownLabel = new QLabel(this);
	m_pCountdownLabel->setObjectName(QStringLiteral("spaceHudLabel"));
	m_pCountdownLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

	m_pOverlayLabel = new QLabel(this);
	m_pOverlayLabel->setObjectName(QStringLiteral("spaceOverlayLabel"));
	m_pOverlayLabel->setAlignment(Qt::AlignCenter);

	m_pStartButton = createMenuButton(tr("Start Game"));
	m_pExitButton = createMenuButton(tr("Exit"));

	connect(m_pStartButton, &QToolButton::clicked, this, [this]()
	{
		m_pController->startGame();
		setFocus();
	});
	connect(m_pExitButton, &QToolButton::clicked, this, [this]()
	{
		m_pController->resetGame();
		emit exitRequested();
	});
	connect(m_pController, &SpaceController::sceneChanged, this, [this]()
	{
		updateScene();
	});
	connect(m_pController, &SpaceController::gameFinished, this, [this]()
	{
		updateScene();
	});

	updateScene();
}

QToolButton *SpaceView::createMenuButton(const QString &text)
{
	QToolButton *pButton = new QToolButton(this);
	pButton->setObjectName(QStringLiteral("spaceMenuButton"));
	pButton->setText(text);
	pButton->setCursor(Qt::PointingHandCursor);
	pButton->setFocusPolicy(Qt::NoFocus);
	pButton->setMinimumSize(150, 42);
	return pButton;
}

void SpaceView::layoutChildren()
{
	const QRectF sceneRect = SceneRectForSize(size());
	const double sceneScale = SceneScaleForSize(size());
	const int margin = static_cast<int>(gs_hudMargin * sceneScale);

	m_pScoreLabel->adjustSize();
	m_pScoreLabel->setGeometry(static_cast<int>(sceneRect.left()) + margin, static_cast<int>(sceneRect.top()) + margin,
		qMax(130, m_pScoreLabel->sizeHint().width()), m_pScoreLabel->sizeHint().height());

	m_pLifeLabel->adjustSize();
	const int lifeLabelWidth = qMax(160, m_pLifeLabel->sizeHint().width());
	m_pLifeLabel->setGeometry(static_cast<int>(sceneRect.center().x()) - lifeLabelWidth / 2,
		static_cast<int>(sceneRect.top()) + margin + 22, lifeLabelWidth, m_pLifeLabel->sizeHint().height());

	m_pCountdownLabel->adjustSize();
	const int countdownWidth = qMax(150, m_pCountdownLabel->sizeHint().width());
	m_pCountdownLabel->setGeometry(static_cast<int>(sceneRect.right()) - margin - countdownWidth,
		static_cast<int>(sceneRect.top()) + margin, countdownWidth, m_pCountdownLabel->sizeHint().height());

	m_pOverlayLabel->setMaximumWidth(qMax(240, static_cast<int>(sceneRect.width() - 80.0 * sceneScale)));
	m_pOverlayLabel->adjustSize();
	const QSize overlaySize = m_pOverlayLabel->sizeHint();
	m_pOverlayLabel->setGeometry(static_cast<int>(sceneRect.center().x() - static_cast<double>(overlaySize.width()) / 2.0),
		static_cast<int>(sceneRect.center().y() - static_cast<double>(overlaySize.height()) / 2.0) - 46,
		overlaySize.width(), overlaySize.height());

	m_pStartButton->adjustSize();
	const QSize startSize(qMax(160, m_pStartButton->sizeHint().width()), qMax(42, m_pStartButton->sizeHint().height()));
	m_pStartButton->setGeometry(static_cast<int>(sceneRect.center().x() - static_cast<double>(startSize.width()) / 2.0),
		static_cast<int>(sceneRect.center().y()) + 12, startSize.width(), startSize.height());

	m_pExitButton->adjustSize();
	const QSize exitSize(qMax(120, m_pExitButton->sizeHint().width()), qMax(38, m_pExitButton->sizeHint().height()));
	m_pExitButton->setGeometry(static_cast<int>(sceneRect.right()) - margin - exitSize.width(),
		static_cast<int>(sceneRect.bottom()) - margin - exitSize.height(), exitSize.width(), exitSize.height());
}

void SpaceView::updateScene()
{
	if (m_pController->model().state() == SpaceGameState::Playing)
	{
		m_animationFrame = (m_animationFrame + 1) % gs_animationCycleTicks;
	}
	else if (m_pController->model().state() == SpaceGameState::Initial)
	{
		m_animationFrame = 0;
	}

	updateHud();
	updateControls();
	layoutChildren();
	update();
}

void SpaceView::updateHud()
{
	const SpaceModel &model = m_pController->model();
	m_pScoreLabel->setText(tr("Score: %1").arg(model.score()));
	m_pLifeLabel->setText(tr("Life: %1/%2").arg(model.life()).arg(model.maxLife()));
	m_pCountdownLabel->setText(tr("Upgrade: %1s")
		.arg(qMax(0, static_cast<int>(std::ceil(model.upgradeCountdownSeconds())))));

	switch (model.state())
	{
	case SpaceGameState::Initial:
		m_pOverlayLabel->setText(tr("Press Start to play"));
		break;
	case SpaceGameState::Playing:
		m_pOverlayLabel->clear();
		break;
	case SpaceGameState::Paused:
		m_pOverlayLabel->setText(tr("Paused"));
		break;
	case SpaceGameState::End:
		m_pOverlayLabel->setText(tr("Game Over"));
		break;
	}
}

void SpaceView::updateControls()
{
	const SpaceGameState state = m_pController->model().state();
	m_pOverlayLabel->setVisible(!m_pOverlayLabel->text().isEmpty());
	m_pStartButton->setVisible(state == SpaceGameState::Initial || state == SpaceGameState::End);
	m_pExitButton->setVisible(true);
}

} // namespace typegame
