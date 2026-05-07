#include "space/space_view.h"

#include <cmath>

#include <QCheckBox>
#include <QColor>
#include <QComboBox>
#include <QCoreApplication>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QFont>
#include <QFontMetricsF>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPainter>
#include <QPaintEvent>
#include <QPen>
#include <QPixmap>
#include <QPushButton>
#include <QRect>
#include <QRectF>
#include <QResizeEvent>
#include <QSize>
#include <QSlider>
#include <QSpinBox>
#include <QString>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>
#include <QtGlobal>

#include "common/audio/audio_service.h"
#include "common/resources/resource_service.h"
#include "common/ui/scene_geometry.h"
#include "common/ui/settings_dialog_helpers.h"
#include "common/ui/sprite_slider.h"
#include "common/ui/state_strip_button.h"
#include "space/space_controller.h"

namespace typegame {
namespace {

constexpr int gs_backgroundWidth = 800;
constexpr int gs_backgroundHeight = 600;
constexpr int gs_hudMargin = 16;
constexpr int gs_spriteColumns = 3;
constexpr int gs_spriteRows = 4;
constexpr int gs_aircraftFrameCount = 11;
constexpr int gs_meteorFrameCount = 12;
constexpr int gs_shipFrameCount = 11;
constexpr int gs_animationTicksPerFrame = 5;
constexpr int gs_animationCycleTicks = gs_animationTicksPerFrame * gs_aircraftFrameCount * gs_meteorFrameCount;
constexpr int gs_explosionColumns = 3;
constexpr int gs_explosionRows = 3;
constexpr int gs_explosionFrameCount = 9;
constexpr double gs_explosionDurationSeconds = 0.56;
constexpr double gs_highScoreTextX = 250.0;
constexpr double gs_highScoreFirstRowY = 153.0;
constexpr double gs_highScoreRowHeight = 36.0;
constexpr double gs_highScoreRowTextHeight = 34.0;
constexpr int gs_enemySpawnSoundCooldownMilliseconds = 5000;
constexpr int gs_audioWarmupInitialDelayMilliseconds = 180;
constexpr int gs_audioWarmupStepDelayMilliseconds = 90;
constexpr int gs_audioWarmupStepCount = 6;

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

QPixmap SpaceSpriteFrame(ResourceId resourceId, int frameCount, int frameIndex)
{
	return ResourceService::instance().gridSpriteFramePixmap(resourceId, gs_spriteColumns, gs_spriteRows,
		frameCount, frameIndex);
}

QPixmap ExplosionFrame(double elapsedSeconds)
{
	const double progress = qBound(0.0, elapsedSeconds / gs_explosionDurationSeconds, 1.0);
	const int frameIndex = qMin(gs_explosionFrameCount - 1, static_cast<int>(progress * gs_explosionFrameCount));
	return ResourceService::instance().gridSpriteFramePixmap(ResourceId::SpaceExplosion, gs_explosionColumns,
		gs_explosionRows, gs_explosionFrameCount, frameIndex);
}

class SpriteCheckBox : public QCheckBox
{
public:
	explicit SpriteCheckBox(const QString &text, QWidget *pParent = nullptr)
		: QCheckBox(text, pParent)
	{
		setCursor(Qt::PointingHandCursor);
		setMouseTracking(true);
		setFixedHeight(30);
	}

protected:
	void paintEvent(QPaintEvent *pEvent) override
	{
		Q_UNUSED(pEvent);

		QPainter painter(this);
		painter.setRenderHint(QPainter::SmoothPixmapTransform, true);

		const int frameCount = 4;
		int frameIndex = isChecked() ? 2 : 0;
		if (underMouse())
		{
			frameIndex += 1;
		}
		const QPixmap frame = ResourceService::instance().spriteFramePixmap(ResourceId::SpaceCheckboxButton,
			frameCount, frameIndex);
		if (!frame.isNull())
		{
			painter.drawPixmap(QRect(0, 5, frame.width(), frame.height()), frame);
		}

		painter.setPen(QColor(0, 0, 0));
		QFont checkFont = font();
		checkFont.setPointSize(12);
		painter.setFont(checkFont);
		painter.drawText(QRect(30, 0, width() - 30, height()), Qt::AlignLeft | Qt::AlignVCenter, text());
	}

};

class SpaceSettingsDialog : public QDialog
{
public:
	Q_DECLARE_TR_FUNCTIONS(typegame::SpaceSettingsDialog)

public:
	explicit SpaceSettingsDialog(const SpaceSettings &settings, QWidget *pParent = nullptr)
		: QDialog(pParent)
		, m_baseSettings(settings)
		, m_pMaxEnemiesSlider(nullptr)
		, m_pMaxEnemiesSpinBox(nullptr)
		, m_pSpeedLevelSlider(nullptr)
		, m_pSpeedLevelSpinBox(nullptr)
		, m_pUpgradeIntervalSlider(nullptr)
		, m_pUpgradeIntervalSpinBox(nullptr)
		, m_pRewardModeCheckBox(nullptr)
		, m_pRewardDomainComboBox(nullptr)
		, m_pOkButton(nullptr)
		, m_pCancelButton(nullptr)
		, m_pDefaultButton(nullptr)
	{
		initUi();
		setControlsFromSettings(settings);
	}

	SpaceSettings settings() const
	{
		SpaceSettings settings = m_baseSettings;
		settings.maxVisibleEnemies = m_pMaxEnemiesSpinBox->value();
		settings.speedLevel = m_pSpeedLevelSpinBox->value();
		settings.upgradeIntervalSeconds = m_pUpgradeIntervalSpinBox->value();
		settings.rewardEnabled = m_pRewardModeCheckBox->isChecked();
		settings.rewardDomain = m_pRewardDomainComboBox->currentData().toString();
		settings.normalize();
		return settings;
	}

private:
	void paintEvent(QPaintEvent *pEvent) override
	{
		Q_UNUSED(pEvent);

		QPainter painter(this);
		painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
		painter.drawPixmap(rect(), ResourceService::instance().pixmap(ResourceId::SpaceSetup));
	}

	void initUi()
	{
		setWindowTitle(tr("Space Settings"));
		setModal(true);
		setFixedSize(SettingsDialogHelpers::referenceDialogSize());
		setWindowFlags(windowFlags() | Qt::FramelessWindowHint);
		setAttribute(Qt::WA_StyledBackground, false);

		m_pMaxEnemiesSlider = new SpriteSlider(Qt::Horizontal, this);
		m_pMaxEnemiesSlider->setRange(1, 10);
		m_pMaxEnemiesSpinBox = new QSpinBox(this);
		m_pMaxEnemiesSpinBox->setRange(1, 10);

		m_pSpeedLevelSlider = new SpriteSlider(Qt::Horizontal, this);
		m_pSpeedLevelSlider->setRange(1, 10);
		m_pSpeedLevelSpinBox = new QSpinBox(this);
		m_pSpeedLevelSpinBox->setRange(1, 10);

		m_pUpgradeIntervalSlider = new SpriteSlider(Qt::Horizontal, this);
		m_pUpgradeIntervalSlider->setRange(5, 120);
		m_pUpgradeIntervalSpinBox = new QSpinBox(this);
		m_pUpgradeIntervalSpinBox->setRange(5, 120);
		m_pUpgradeIntervalSpinBox->setSuffix(tr(" s"));

		SettingsDialogHelpers::initSlider(m_pMaxEnemiesSlider);
		SettingsDialogHelpers::initSlider(m_pSpeedLevelSlider);
		SettingsDialogHelpers::initSlider(m_pUpgradeIntervalSlider);
		SettingsDialogHelpers::initSpinBox(m_pMaxEnemiesSpinBox);
		SettingsDialogHelpers::initSpinBox(m_pSpeedLevelSpinBox);
		SettingsDialogHelpers::initSpinBox(m_pUpgradeIntervalSpinBox);

		SettingsDialogHelpers::createSliderSpinBoxRow(this, tr("Max Visible Enemies"), 72, m_pMaxEnemiesSlider,
			m_pMaxEnemiesSpinBox);
		SettingsDialogHelpers::createSliderSpinBoxRow(this, tr("Enemy Speed Level"), 111, m_pSpeedLevelSlider,
			m_pSpeedLevelSpinBox);
		SettingsDialogHelpers::createSliderSpinBoxRow(this, tr("Upgrade Interval"), 150, m_pUpgradeIntervalSlider,
			m_pUpgradeIntervalSpinBox);

		m_pRewardModeCheckBox = new SpriteCheckBox(tr("Reward Mode Enabled"), this);
		m_pRewardModeCheckBox->setGeometry(120, 187, 270, 30);

		m_pRewardDomainComboBox = new QComboBox(this);
		m_pRewardDomainComboBox->addItem(tr("Random"), QStringLiteral("random"));
		m_pRewardDomainComboBox->addItem(tr("Finance"), QStringLiteral("finance"));
		m_pRewardDomainComboBox->addItem(tr("Medicine"), QStringLiteral("medicine"));
		m_pRewardDomainComboBox->addItem(tr("Science"), QStringLiteral("science"));
		m_pRewardDomainComboBox->addItem(tr("Technology"), QStringLiteral("technology"));
		m_pRewardDomainComboBox->addItem(tr("Travel"), QStringLiteral("travel"));
		m_pRewardDomainComboBox->addItem(tr("Culture"), QStringLiteral("culture"));
		m_pRewardDomainComboBox->addItem(tr("History"), QStringLiteral("history"));
		m_pRewardDomainComboBox->addItem(tr("Food"), QStringLiteral("food"));
		m_pRewardDomainComboBox->addItem(tr("Environment"), QStringLiteral("environment"));
		m_pRewardDomainComboBox->addItem(tr("Art"), QStringLiteral("art"));
		m_pRewardDomainComboBox->setGeometry(230, 224, 160, 24);
		QLabel *pDomainLabel = new QLabel(tr("Reward Domain"), this);
		pDomainLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
		pDomainLabel->setGeometry(70, 224, 152, 24);

		const SettingsDialogButtons buttons = SettingsDialogHelpers::createStandardButtons(this, tr("OK"),
			tr("Cancel"), tr("Default"));
		m_pOkButton = buttons.pOkButton;
		m_pCancelButton = buttons.pCancelButton;
		m_pDefaultButton = buttons.pDefaultButton;

		setStyleSheet(QStringLiteral(
			"SpaceSettingsDialog, QLabel { background: transparent; color: #000000; font-size: 13px; }"
			"QSpinBox { background: transparent; border: none; color: #000000; font-size: 12px; }"
			"QComboBox { background: rgba(255, 255, 255, 185); color: #000000; border: 1px solid #a9aaa3;"
			" padding: 1px 4px; }"));

		connect(m_pMaxEnemiesSlider, &QSlider::valueChanged, m_pMaxEnemiesSpinBox, &QSpinBox::setValue);
		connect(m_pMaxEnemiesSpinBox, QOverload<int>::of(&QSpinBox::valueChanged), m_pMaxEnemiesSlider,
			&QSlider::setValue);
		connect(m_pSpeedLevelSlider, &QSlider::valueChanged, m_pSpeedLevelSpinBox, &QSpinBox::setValue);
		connect(m_pSpeedLevelSpinBox, QOverload<int>::of(&QSpinBox::valueChanged), m_pSpeedLevelSlider,
			&QSlider::setValue);
		connect(m_pUpgradeIntervalSlider, &QSlider::valueChanged, m_pUpgradeIntervalSpinBox, &QSpinBox::setValue);
		connect(m_pUpgradeIntervalSpinBox, QOverload<int>::of(&QSpinBox::valueChanged), m_pUpgradeIntervalSlider,
			&QSlider::setValue);
		connect(m_pOkButton, &QToolButton::clicked, this, &QDialog::accept);
		connect(m_pCancelButton, &QToolButton::clicked, this, &QDialog::reject);
		connect(m_pDefaultButton, &QToolButton::clicked, this, [this]()
		{
			setControlsFromSettings(SpaceSettings::defaults());
		});
	}

	void setControlsFromSettings(const SpaceSettings &settings)
	{
		SpaceSettings normalizedSettings = settings;
		normalizedSettings.normalize();
		m_pMaxEnemiesSlider->setValue(normalizedSettings.maxVisibleEnemies);
		m_pMaxEnemiesSpinBox->setValue(normalizedSettings.maxVisibleEnemies);
		m_pSpeedLevelSlider->setValue(normalizedSettings.speedLevel);
		m_pSpeedLevelSpinBox->setValue(normalizedSettings.speedLevel);
		m_pUpgradeIntervalSlider->setValue(normalizedSettings.upgradeIntervalSeconds);
		m_pUpgradeIntervalSpinBox->setValue(normalizedSettings.upgradeIntervalSeconds);
		m_pRewardModeCheckBox->setChecked(normalizedSettings.rewardEnabled);
		const int domainIndex = m_pRewardDomainComboBox->findData(normalizedSettings.rewardDomain);
		m_pRewardDomainComboBox->setCurrentIndex(domainIndex >= 0 ? domainIndex : 0);
	}

	SpaceSettings m_baseSettings;
	QSlider *m_pMaxEnemiesSlider;
	QSpinBox *m_pMaxEnemiesSpinBox;
	QSlider *m_pSpeedLevelSlider;
	QSpinBox *m_pSpeedLevelSpinBox;
	QSlider *m_pUpgradeIntervalSlider;
	QSpinBox *m_pUpgradeIntervalSpinBox;
	QCheckBox *m_pRewardModeCheckBox;
	QComboBox *m_pRewardDomainComboBox;
	StateStripButton *m_pOkButton;
	StateStripButton *m_pCancelButton;
	StateStripButton *m_pDefaultButton;
};

} // namespace

SpaceView::SpaceView(QWidget *pParent)
	: QWidget(pParent)
	, m_pController(new SpaceController(this))
	, m_pAudioService(nullptr)
	, m_pScoreLabel(nullptr)
	, m_pLifeLabel(nullptr)
	, m_pCountdownLabel(nullptr)
	, m_pOverlayLabel(nullptr)
	, m_pendingSettings(SpaceSettings::defaults())
	, m_hasPendingSettings(false)
	, m_highScoreBoard()
	, m_showHighScore(false)
	, m_highScoreReturnState(SpaceGameState::Initial)
	, m_pStartButton(nullptr)
	, m_pReturnButton(nullptr)
	, m_pHighScoreButton(nullptr)
	, m_pSettingsButton(nullptr)
	, m_pExitButton(nullptr)
	, m_enemySpawnSoundTimer()
	, m_audioWarmupScheduled(false)
	, m_backgroundAudioPrepared(false)
	, m_audioWarmupStep(0)
	, m_preparedAudioEffects()
	, m_animationFrame(0)
{
	initUi();
	scheduleAudioWarmup(gs_audioWarmupInitialDelayMilliseconds);
}

SpaceView::~SpaceView() = default;

void SpaceView::paintEvent(QPaintEvent *pEvent)
{
	Q_UNUSED(pEvent);

	QPainter painter(this);
	painter.setRenderHint(QPainter::Antialiasing, true);
	painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
	painter.fillRect(rect(), QColor(5, 10, 28));

	const QSize referenceSize(gs_backgroundWidth, gs_backgroundHeight);
	const QRectF sceneRect = SceneGeometry::sceneRectForSize(size(), referenceSize);
	const double sceneScale = SceneGeometry::sceneScaleForRect(sceneRect, gs_backgroundWidth);
	const SpaceModel &model = m_pController->model();
	if (m_showHighScore)
	{
		DrawScaledPixmap(&painter, ResourceId::SpaceHighScoreBackground, sceneRect);
		paintHighScoreBoard(&painter, sceneRect, sceneScale);
		return;
	}

	const bool isMenuScene = model.state() == SpaceGameState::Initial || model.state() == SpaceGameState::Paused;
	const bool isGameOverScene = model.state() == SpaceGameState::End;
	DrawScaledPixmap(&painter, isMenuScene ? ResourceId::SpaceMainMenuBackground : ResourceId::SpaceBackground,
		sceneRect);
	if (isMenuScene)
	{
		return;
	}
	if (isGameOverScene)
	{
		QFont gameOverFont = font();
		gameOverFont.setPointSize(qMax(28, static_cast<int>(40.0 * sceneScale)));
		gameOverFont.setBold(true);
		painter.setFont(gameOverFont);
		painter.setPen(QColor(255, 28, 28));
		const QRectF gameOverRect(sceneRect.left(), sceneRect.center().y() - 44.0 * sceneScale,
			sceneRect.width(), 52.0 * sceneScale);
		painter.drawText(gameOverRect.toRect(), Qt::AlignCenter, tr("GameOver"));

		QFont hintFont = font();
		hintFont.setPointSize(qMax(10, static_cast<int>(13.0 * sceneScale)));
		painter.setFont(hintFont);
		painter.setPen(QColor(255, 255, 255));
		const QRectF hintRect(sceneRect.left(), gameOverRect.bottom() + 2.0 * sceneScale,
			sceneRect.width(), 28.0 * sceneScale);
		painter.drawText(hintRect.toRect(), Qt::AlignCenter, tr("Press any key to return to title"));
		return;
	}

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

	const SpaceRewardWord &rewardWord = model.rewardWord();
	if (rewardWord.active)
	{
		const QRectF rewardRect = SceneGeometry::scaledRect(sceneRect, sceneScale, rewardWord.x, rewardWord.y,
			rewardWord.width, rewardWord.height);
		QFont rewardFont = font();
		rewardFont.setPointSize(qMax(14, static_cast<int>(24.0 * sceneScale)));
		rewardFont.setBold(true);
		painter.setFont(rewardFont);
		const QFontMetricsF rewardMetrics(rewardFont);
		const QString typedText = rewardWord.word.left(rewardWord.typedLength);
		const QString pendingText = rewardWord.word.mid(rewardWord.typedLength);
		const QPointF textPoint(rewardRect.left(),
			rewardRect.top() + (rewardRect.height() + rewardMetrics.ascent() - rewardMetrics.descent()) / 2.0);
		const double typedWidth = rewardMetrics.horizontalAdvance(typedText);

		painter.setPen(QColor(0, 0, 0, 180));
		painter.drawText(textPoint + QPointF(2.0 * sceneScale, 2.0 * sceneScale), typedText + pendingText);
		painter.setPen(QColor(244, 55, 62));
		painter.drawText(textPoint, typedText);
		painter.setPen(QColor(82, 166, 255));
		painter.drawText(QPointF(textPoint.x() + typedWidth, textPoint.y()), pendingText);
	}

	const QPixmap bulletPixmap = ResourceService::instance().pixmap(ResourceId::SpaceBomb);
	const int spriteFrameIndex = m_animationFrame / gs_animationTicksPerFrame;

	QFont letterFont = font();
	letterFont.setPointSize(qMax(12, static_cast<int>(18.0 * sceneScale)));
	letterFont.setBold(true);
	painter.setFont(letterFont);

	for (const SpaceEnemy &enemy : model.enemies())
	{
		const QRectF enemyRect = SceneGeometry::scaledRect(sceneRect, sceneScale, enemy.x, enemy.y,
			enemy.width, enemy.height);
		if (enemy.state == SpaceEnemyState::Exploding)
		{
			const QPixmap explosionFrame = ExplosionFrame(enemy.explosionElapsedSeconds);
			const QRectF explosionRect = enemyRect.adjusted(-enemyRect.width() * 0.22, -enemyRect.height() * 0.22,
				enemyRect.width() * 0.22, enemyRect.height() * 0.22);
			if (!explosionFrame.isNull())
			{
				painter.drawPixmap(explosionRect.toRect(), explosionFrame);
			}
			continue;
		}

		const bool isAircraft = enemy.type == SpaceEnemyType::Aircraft;
		const QPixmap enemyFrame = isAircraft
			? SpaceSpriteFrame(ResourceId::SpaceEnemyAircraft, gs_aircraftFrameCount, spriteFrameIndex + enemy.id)
			: SpaceSpriteFrame(ResourceId::SpaceEnemyMeteor, gs_meteorFrameCount, spriteFrameIndex + enemy.id);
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

	for (const SpaceBullet &bullet : model.bullets())
	{
		if (!bullet.active)
		{
			continue;
		}

		const QRectF bulletRect = SceneGeometry::scaledRect(sceneRect, sceneScale, bullet.x, bullet.y,
			bullet.width, bullet.height);
		if (!bulletPixmap.isNull())
		{
			painter.drawPixmap(bulletRect.toRect(), bulletPixmap);
		}
	}

	const SpacePlayerShip &ship = model.playerShip();
	const QRectF shipRect = SceneGeometry::scaledRect(sceneRect, sceneScale, ship.x, ship.y, ship.width, ship.height);
	const QPixmap shipFrame = SpaceSpriteFrame(ResourceId::SpaceShip, gs_shipFrameCount, spriteFrameIndex);
	if (!shipFrame.isNull())
	{
		painter.drawPixmap(shipRect.toRect(), shipFrame);
	}
}

void SpaceView::keyPressEvent(QKeyEvent *pEvent)
{
	if (m_showHighScore)
	{
		if (!pEvent->isAutoRepeat()
			&& (pEvent->key() == Qt::Key_Escape || pEvent->key() == Qt::Key_Return
				|| pEvent->key() == Qt::Key_Enter))
		{
			closeHighScoreBoard();
		}
		pEvent->accept();
		return;
	}

	if (m_pController->model().state() == SpaceGameState::End && !pEvent->isAutoRepeat())
	{
		m_pController->resetGame();
		pEvent->accept();
		return;
	}

	if (pEvent->key() == Qt::Key_Escape)
	{
		if (!pEvent->isAutoRepeat())
		{
			switch (m_pController->model().state())
			{
			case SpaceGameState::Initial:
				m_pController->resetGame();
				emit exitRequested();
				break;
			case SpaceGameState::Playing:
				m_pController->pauseGame();
				break;
			case SpaceGameState::Paused:
				m_pController->resumeGame();
				break;
			case SpaceGameState::End:
				break;
			}
		}
		pEvent->accept();
		return;
	}

	if (!pEvent->isAutoRepeat())
	{
		const QString text = pEvent->text();
		if (text.size() == 1 && text.at(0).isLetter())
		{
			m_pController->handleKey(text.at(0));
			pEvent->accept();
			return;
		}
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

	m_pStartButton = createMenuButton(ResourceId::SpaceStart, tr("Start Game"));
	m_pReturnButton = createMenuButton(ResourceId::SpaceReturn, tr("Return"));
	m_pHighScoreButton = createMenuButton(ResourceId::SpaceHighScore, tr("High Score"));
	m_pSettingsButton = createMenuButton(ResourceId::SpaceOption, tr("Option"));
	m_pExitButton = createMenuButton(ResourceId::SpaceExit, tr("Exit"));

	connect(m_pStartButton, &QToolButton::clicked, this, [this]()
	{
		startGameWithPendingSettings();
		setFocus();
	});
	connect(m_pReturnButton, &QToolButton::clicked, this, [this]()
	{
		if (m_showHighScore)
		{
			closeHighScoreBoard();
			setFocus();
			return;
		}

		m_pController->resumeGame();
		setFocus();
	});
	connect(m_pHighScoreButton, &QToolButton::clicked, this, [this]()
	{
		showHighScoreBoard();
		setFocus();
	});
	connect(m_pSettingsButton, &QToolButton::clicked, this, [this]()
	{
		showSettingsDialog();
		setFocus();
	});
	connect(m_pExitButton, &QToolButton::clicked, this, [this]()
	{
		if (m_pController->model().state() == SpaceGameState::Paused)
		{
			m_pController->resetGame();
			setFocus();
			return;
		}

		if (m_pController->model().state() == SpaceGameState::Initial)
		{
			m_pController->resetGame();
			emit exitRequested();
		}
	});
	connect(m_pController, &SpaceController::sceneChanged, this, [this]()
	{
		updateScene();
	});
	connect(m_pController, &SpaceController::gameFinished, this, [this]()
	{
		maybePromptHighScore();
		updateScene();
	});

	updateScene();
}

QToolButton *SpaceView::createMenuButton(ResourceId imageId, const QString &toolTip)
{
	StateStripButton *pButton = new StateStripButton(imageId, toolTip, this);
	pButton->setObjectName(QStringLiteral("spaceMenuButton"));
	const QSize naturalSize = pButton->naturalSize();
	pButton->setMinimumSize(naturalSize);
	pButton->resize(naturalSize);
	return pButton;
}

void SpaceView::startGameWithPendingSettings()
{
	applyPendingSettings();
	m_pController->startGame();
}

void SpaceView::applyPendingSettings()
{
	if (!m_hasPendingSettings)
	{
		return;
	}

	m_pController->setSettings(m_pendingSettings);
	m_hasPendingSettings = false;
}

SpaceSettings SpaceView::settingsForDialog() const
{
	if (m_hasPendingSettings)
	{
		return m_pendingSettings;
	}

	return m_pController->model().settings();
}

void SpaceView::showSettingsDialog()
{
	const SpaceGameState previousState = m_pController->model().state();
	const bool shouldResumeAfterDialog = previousState == SpaceGameState::Playing;
	const bool hasActiveRound = previousState == SpaceGameState::Playing || previousState == SpaceGameState::Paused;
	if (shouldResumeAfterDialog)
	{
		m_pController->pauseGame();
	}

	const SpaceSettings dialogSettings = settingsForDialog();
	SpaceSettingsDialog dialog(dialogSettings, this);
	if (dialog.exec() != QDialog::Accepted)
	{
		if (shouldResumeAfterDialog)
		{
			m_pController->resumeGame();
		}
		setFocus();
		return;
	}

	const SpaceSettings newSettings = dialog.settings();
	SettingsDialogHelpers::handleAcceptedSettings(this, newSettings, dialogSettings, hasActiveRound,
		shouldResumeAfterDialog, tr("Restart Game"),
		tr("Settings changed. Restart now?\nChoose Cancel to apply these settings to the next game."),
		[this](const SpaceSettings &settings)
		{
			m_pendingSettings = settings;
			m_hasPendingSettings = true;
		},
		[this]() { applyPendingSettings(); },
		[this]() { startGameWithPendingSettings(); },
		[this]() { m_pController->resumeGame(); });

	setFocus();
}

void SpaceView::showHighScoreBoard()
{
	m_highScoreBoard.load();
	m_highScoreReturnState = m_pController->model().state();
	m_showHighScore = true;
	updateScene();
}

void SpaceView::closeHighScoreBoard()
{
	m_showHighScore = false;
	if (m_highScoreReturnState == SpaceGameState::Initial && m_pController->model().state() == SpaceGameState::End)
	{
		m_pController->resetGame();
	}
	updateScene();
}

void SpaceView::maybePromptHighScore()
{
	m_highScoreBoard.load();
	const int score = m_pController->model().score();
	if (!m_highScoreBoard.canRecord(score))
	{
		return;
	}

	bool accepted = false;
	const QString name = QInputDialog::getText(this, tr("High Score Hero"), tr("Please enter your name"),
		QLineEdit::Normal, tr("anonymous"), &accepted);
	if (!accepted)
	{
		return;
	}

	const QString recordedName = name.trimmed().isEmpty() ? tr("anonymous") : name;
	if (m_highScoreBoard.addEntry(recordedName, score))
	{
		m_highScoreBoard.save();
	}
}

void SpaceView::layoutChildren()
{
	const QSize referenceSize(gs_backgroundWidth, gs_backgroundHeight);
	const QRectF sceneRect = SceneGeometry::sceneRectForSize(size(), referenceSize);
	const double sceneScale = SceneGeometry::sceneScaleForRect(sceneRect, gs_backgroundWidth);
	const int margin = static_cast<int>(gs_hudMargin * sceneScale);
	const SpaceGameState state = m_pController->model().state();

	m_pScoreLabel->adjustSize();
	m_pScoreLabel->setGeometry(static_cast<int>(sceneRect.left()) + margin, static_cast<int>(sceneRect.top()) + margin,
		qMax(130, m_pScoreLabel->sizeHint().width()), m_pScoreLabel->sizeHint().height());

	m_pLifeLabel->adjustSize();
	const int lifeLabelWidth = qMax(160, m_pLifeLabel->sizeHint().width());
	m_pLifeLabel->setGeometry(static_cast<int>(sceneRect.center().x()) - lifeLabelWidth / 2,
		static_cast<int>(sceneRect.top()) + margin + 22, lifeLabelWidth, m_pLifeLabel->sizeHint().height());

	m_pCountdownLabel->adjustSize();
	const int countdownWidth = qMax(220, m_pCountdownLabel->sizeHint().width());
	m_pCountdownLabel->setGeometry(static_cast<int>(sceneRect.right()) - margin - countdownWidth,
		static_cast<int>(sceneRect.top()) + margin, countdownWidth, m_pCountdownLabel->sizeHint().height());

	m_pOverlayLabel->setMaximumWidth(qMax(240, static_cast<int>(sceneRect.width() - 80.0 * sceneScale)));
	m_pOverlayLabel->adjustSize();
	const QSize overlaySize = m_pOverlayLabel->sizeHint();
	m_pOverlayLabel->setGeometry(static_cast<int>(sceneRect.center().x() - static_cast<double>(overlaySize.width()) / 2.0),
		static_cast<int>(sceneRect.center().y() - static_cast<double>(overlaySize.height()) / 2.0) - 46,
		overlaySize.width(), overlaySize.height());

	const QSize menuButtonSize = m_pStartButton->minimumSize();
	const int menuButtonWidth = qMax(1, static_cast<int>(static_cast<double>(menuButtonSize.width()) * sceneScale));
	const int menuButtonHeight = qMax(1, static_cast<int>(static_cast<double>(menuButtonSize.height()) * sceneScale));
	auto setMenuButtonGeometry = [&](QToolButton *pButton, double sceneX, double sceneY)
	{
		if (pButton == nullptr)
		{
			return;
		}
		pButton->setGeometry(static_cast<int>(sceneRect.left() + sceneX * sceneScale),
			static_cast<int>(sceneRect.top() + sceneY * sceneScale), menuButtonWidth, menuButtonHeight);
	};

	if (m_showHighScore)
	{
		setMenuButtonGeometry(m_pReturnButton, 500.0, 521.0);
		return;
	}

	if (state == SpaceGameState::Initial || state == SpaceGameState::Paused)
	{
		const double menuX = 256.0;
		const double firstMenuY = 287.0;
		const double menuGapY = 45.0;
		setMenuButtonGeometry(state == SpaceGameState::Initial ? m_pStartButton : m_pReturnButton, menuX, firstMenuY);
		setMenuButtonGeometry(m_pHighScoreButton, menuX, firstMenuY + menuGapY);
		setMenuButtonGeometry(m_pSettingsButton, menuX, firstMenuY + menuGapY * 2.0);
		setMenuButtonGeometry(m_pExitButton, menuX, firstMenuY + menuGapY * 3.0);
		return;
	}

	const double menuX = (static_cast<double>(gs_backgroundWidth) - static_cast<double>(menuButtonSize.width())) / 2.0;
	const double firstMenuY = static_cast<double>(gs_backgroundHeight) / 2.0 + 16.0;
	const double menuGapY = 52.0;
	setMenuButtonGeometry(m_pStartButton, menuX, firstMenuY);
	setMenuButtonGeometry(m_pSettingsButton, menuX, firstMenuY + menuGapY);
	setMenuButtonGeometry(m_pExitButton, menuX, firstMenuY + menuGapY * 2.0);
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
	updateAudioState();
	layoutChildren();
	update();
}

void SpaceView::updateHud()
{
	const SpaceModel &model = m_pController->model();
	m_pScoreLabel->setText(tr("Score: %1").arg(model.score()));
	m_pLifeLabel->setText(tr("Life: %1/%2").arg(model.life()).arg(model.maxLife()));
	m_pCountdownLabel->setText(tr("Level: %1  Upgrade: %2s")
		.arg(model.currentSpeedLevel())
		.arg(qMax(0, static_cast<int>(std::ceil(model.upgradeCountdownSeconds())))));

	switch (model.state())
	{
	case SpaceGameState::Initial:
		m_pOverlayLabel->clear();
		break;
	case SpaceGameState::Playing:
		m_pOverlayLabel->clear();
		break;
	case SpaceGameState::Paused:
		m_pOverlayLabel->clear();
		break;
	case SpaceGameState::End:
		m_pOverlayLabel->clear();
		break;
	}
}

void SpaceView::paintHighScoreBoard(QPainter *pPainter, const QRectF &sceneRect, double sceneScale)
{
	if (pPainter == nullptr)
	{
		return;
	}

	QFont scoreFont = font();
	scoreFont.setPointSize(qMax(13, static_cast<int>(20.0 * sceneScale)));
	scoreFont.setBold(true);
	pPainter->setFont(scoreFont);
	pPainter->setPen(QColor(0, 255, 66));

	const QVector<SpaceHighScoreEntry> entries = m_highScoreBoard.entries();
	if (entries.isEmpty())
	{
		const QRectF emptyRect = SceneGeometry::scaledRect(sceneRect, sceneScale, gs_highScoreTextX,
			gs_highScoreFirstRowY, 330.0, gs_highScoreRowTextHeight);
		pPainter->drawText(emptyRect.toRect(), Qt::AlignLeft | Qt::AlignVCenter, tr("No high scores yet"));
		return;
	}

	for (int index = 0; index < entries.size(); ++index)
	{
		const SpaceHighScoreEntry &entry = entries.at(index);
		const QRectF rowRect = SceneGeometry::scaledRect(sceneRect, sceneScale, gs_highScoreTextX,
			gs_highScoreFirstRowY + static_cast<double>(index) * gs_highScoreRowHeight, 330.0,
			gs_highScoreRowTextHeight);
		pPainter->drawText(rowRect.toRect(), Qt::AlignLeft | Qt::AlignVCenter,
			QStringLiteral("%1 : %2").arg(entry.name).arg(entry.score));
	}
}

void SpaceView::updateControls()
{
	const SpaceGameState state = m_pController->model().state();
	if (m_showHighScore)
	{
		m_pScoreLabel->setVisible(false);
		m_pLifeLabel->setVisible(false);
		m_pCountdownLabel->setVisible(false);
		m_pOverlayLabel->setVisible(false);
		m_pStartButton->setVisible(false);
		m_pReturnButton->setVisible(true);
		m_pHighScoreButton->setVisible(false);
		m_pSettingsButton->setVisible(false);
		m_pExitButton->setVisible(false);
		return;
	}

	const bool showsBattleHud = state == SpaceGameState::Playing;
	m_pScoreLabel->setVisible(showsBattleHud);
	m_pLifeLabel->setVisible(showsBattleHud);
	m_pCountdownLabel->setVisible(showsBattleHud);
	m_pOverlayLabel->setVisible(!m_pOverlayLabel->text().isEmpty());
	m_pStartButton->setVisible(state == SpaceGameState::Initial);
	m_pReturnButton->setVisible(state == SpaceGameState::Paused);
	m_pHighScoreButton->setVisible(state == SpaceGameState::Initial || state == SpaceGameState::Paused);
	m_pSettingsButton->setVisible(state == SpaceGameState::Initial || state == SpaceGameState::Paused);
	m_pExitButton->setVisible(state == SpaceGameState::Initial || state == SpaceGameState::Paused);
}

void SpaceView::ensureAudio()
{
	if (m_pAudioService != nullptr)
	{
		return;
	}

	m_pAudioService = new AudioService(this);

	connect(m_pController, &SpaceController::bulletFired, this, [this]()
	{
		playSpaceEffect(ResourceId::SpaceSoundShoot);
	});
	connect(m_pController, &SpaceController::enemySpawned, this, [this](SpaceEnemyType type)
	{
		Q_UNUSED(type);
		playEnemySpawnSound();
	});
	connect(m_pController, &SpaceController::enemyExplosionStarted, this, [this]()
	{
		playSpaceEffect(ResourceId::SpaceSoundBlast);
	});
	connect(m_pController, &SpaceController::rewardWordSpawned, this, [this]()
	{
		playSpaceEffect(ResourceId::SpaceSoundWordOut);
	});
	connect(m_pController, &SpaceController::difficultyUpgraded, this, [this]()
	{
		playSpaceEffect(ResourceId::SpaceSoundUpgrade);
	});
}

void SpaceView::scheduleAudioWarmup(int delayMilliseconds)
{
	if (m_audioWarmupScheduled || m_audioWarmupStep >= gs_audioWarmupStepCount
		|| m_pController->model().state() == SpaceGameState::Playing)
	{
		return;
	}

	m_audioWarmupScheduled = true;
	QTimer::singleShot(delayMilliseconds, this, [this]()
	{
		warmupNextAudioResource();
	});
}

void SpaceView::warmupNextAudioResource()
{
	m_audioWarmupScheduled = false;
	if (m_audioWarmupStep >= gs_audioWarmupStepCount
		|| m_pController->model().state() == SpaceGameState::Playing)
	{
		return;
	}

	ensureAudio();
	switch (m_audioWarmupStep)
	{
	case 0:
		m_pAudioService->setLoopingBackground(ResourceId::SpaceSoundBackground, 30);
		m_backgroundAudioPrepared = true;
		break;
	case 1:
		m_pAudioService->registerEffect(ResourceId::SpaceSoundShoot, 0.65);
		m_preparedAudioEffects.insert(static_cast<int>(ResourceId::SpaceSoundShoot));
		break;
	case 2:
		m_pAudioService->registerEffect(ResourceId::SpaceSoundBlast, 0.70);
		m_preparedAudioEffects.insert(static_cast<int>(ResourceId::SpaceSoundBlast));
		break;
	case 3:
		m_pAudioService->registerEffect(ResourceId::SpaceSoundPlaneOut, 0.32);
		m_preparedAudioEffects.insert(static_cast<int>(ResourceId::SpaceSoundPlaneOut));
		break;
	case 4:
		m_pAudioService->registerEffect(ResourceId::SpaceSoundWordOut, 0.70);
		m_preparedAudioEffects.insert(static_cast<int>(ResourceId::SpaceSoundWordOut));
		break;
	case 5:
		m_pAudioService->registerEffect(ResourceId::SpaceSoundUpgrade, 0.75);
		m_preparedAudioEffects.insert(static_cast<int>(ResourceId::SpaceSoundUpgrade));
		break;
	default:
		break;
	}

	++m_audioWarmupStep;
	if (m_audioWarmupStep < gs_audioWarmupStepCount)
	{
		scheduleAudioWarmup(gs_audioWarmupStepDelayMilliseconds);
	}
	updateAudioState();
}

void SpaceView::updateAudioState()
{
	const SpaceGameState state = m_pController->model().state();
	if (state == SpaceGameState::Initial || state == SpaceGameState::End)
	{
		if (m_pAudioService != nullptr)
		{
			m_pAudioService->stopBackground();
		}
		scheduleAudioWarmup(gs_audioWarmupInitialDelayMilliseconds);
		return;
	}

	if (state == SpaceGameState::Paused)
	{
		scheduleAudioWarmup(0);
		if (m_pAudioService != nullptr && m_backgroundAudioPrepared)
		{
			m_pAudioService->pauseBackground();
		}
		return;
	}

	if (m_pAudioService == nullptr || !m_backgroundAudioPrepared)
	{
		return;
	}

	if (m_showHighScore)
	{
		m_pAudioService->pauseBackground();
		return;
	}

	switch (state)
	{
	case SpaceGameState::Playing:
		m_pAudioService->playBackground();
		break;
	case SpaceGameState::Paused:
		m_pAudioService->pauseBackground();
		break;
	case SpaceGameState::Initial:
	case SpaceGameState::End:
		m_pAudioService->stopBackground();
		break;
	}
}

bool SpaceView::playSpaceEffect(ResourceId resourceId)
{
	if (m_pAudioService == nullptr
		|| !m_preparedAudioEffects.contains(static_cast<int>(resourceId)))
	{
		scheduleAudioWarmup(gs_audioWarmupInitialDelayMilliseconds);
		return false;
	}

	m_pAudioService->playEffect(resourceId);
	return true;
}

void SpaceView::playEnemySpawnSound()
{
	if (m_enemySpawnSoundTimer.isValid()
		&& m_enemySpawnSoundTimer.elapsed() < gs_enemySpawnSoundCooldownMilliseconds)
	{
		return;
	}

	if (playSpaceEffect(ResourceId::SpaceSoundPlaneOut))
	{
		m_enemySpawnSoundTimer.restart();
	}
}

} // namespace typegame
