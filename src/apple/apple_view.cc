#include "apple/apple_view.h"

#include <QAbstractButton>
#include <QCheckBox>
#include <QColor>
#include <QCoreApplication>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QFont>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QMessageBox>
#include <QPainter>
#include <QPaintEvent>
#include <QPixmap>
#include <QPointF>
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

#include "apple/apple_controller.h"
#include "common/audio/audio_service.h"
#include "common/resources/resource_service.h"
#include "common/ui/scene_geometry.h"
#include "common/ui/settings_dialog_helpers.h"
#include "common/ui/sprite_slider.h"
#include "common/ui/state_strip_button.h"

namespace typegame {
namespace {

constexpr int gs_backgroundWidth = 800;
constexpr int gs_backgroundHeight = 600;
constexpr int gs_statsMargin = 16;
constexpr double gs_basketX = 598.0;
constexpr double gs_basketY = 444.0;
constexpr double gs_basketWidth = 180.0;
constexpr double gs_basketHeight = 135.0;
constexpr double gs_basketAppleSize = 34.0;
constexpr double gs_breakPauseSeconds = 0.20;
constexpr double gs_breakAnimationSeconds = 0.70;

struct ButtonSlot
{
	int x;
	int y;
};

constexpr ButtonSlot gs_startButtonSlot = {198, 523};
constexpr ButtonSlot gs_settingsButtonSlot = {150, 553};
constexpr ButtonSlot gs_pauseButtonSlot = {118, 514};
constexpr ButtonSlot gs_endButtonSlot = {163, 483};
constexpr ButtonSlot gs_exitButtonSlot = {18, 532};

int BasketAppleCount(const AppleModel &model)
{
	const int targetCount = qMax(1, model.settings().targetSuccessCount);
	const int successCount = qMax(0, model.successCount());
	if (successCount <= 0)
	{
		return 0;
	}

	return qBound(1, (successCount * 5 + targetCount - 1) / targetCount, 5);
}

void PaintBasket(QPainter *pPainter, const AppleModel &model, const QRectF &sceneRect, double sceneScale)
{
	if (pPainter == nullptr)
	{
		return;
	}

	const ResourceService &resourceService = ResourceService::instance();
	const QRectF basketRect = SceneGeometry::scaledRect(sceneRect, sceneScale, gs_basketX, gs_basketY,
		gs_basketWidth, gs_basketHeight);
	const int appleCount = BasketAppleCount(model);
	if (appleCount > 0)
	{
		const QPixmap smallApplePixmap = resourceService.pixmap(ResourceId::AppleSmall);
		if (!smallApplePixmap.isNull())
		{
			static const QPointF s_appleSlots[] = {
				QPointF(50.0, 55.0),
				QPointF(76.0, 45.0),
				QPointF(102.0, 55.0),
				QPointF(65.0, 69.0),
				QPointF(92.0, 70.0)
			};
			const QSize appleSize(qMax(1, static_cast<int>(gs_basketAppleSize * sceneScale)),
				qMax(1, static_cast<int>(gs_basketAppleSize * sceneScale)));
			const QPixmap scaledApplePixmap = smallApplePixmap.scaled(appleSize, Qt::KeepAspectRatio,
				Qt::SmoothTransformation);
			const int slotCount = static_cast<int>(sizeof(s_appleSlots) / sizeof(QPointF));
			for (int index = 0; index < appleCount && index < slotCount; ++index)
			{
				const QPointF slot = s_appleSlots[index];
				const QRectF appleRect(basketRect.left() + slot.x() * sceneScale,
					basketRect.top() + slot.y() * sceneScale, scaledApplePixmap.width(), scaledApplePixmap.height());
				pPainter->drawPixmap(appleRect.toRect(), scaledApplePixmap);
			}
		}
	}

	const QPixmap basketPixmap = resourceService.pixmap(ResourceId::AppleBasket);
	if (!basketPixmap.isNull())
	{
		pPainter->drawPixmap(basketRect.toRect(), basketPixmap);
	}
}

class AppleSettingsDialog : public QDialog
{
public:
	Q_DECLARE_TR_FUNCTIONS(typegame::AppleSettingsDialog)

public:
	explicit AppleSettingsDialog(const AppleSettings &settings, QWidget *pParent = nullptr)
		: QDialog(pParent)
		, m_pLevelSlider(nullptr)
		, m_pLevelSpinBox(nullptr)
		, m_pMaxApplesSlider(nullptr)
		, m_pMaxApplesSpinBox(nullptr)
		, m_pTargetSlider(nullptr)
		, m_pTargetSpinBox(nullptr)
		, m_pFailureLimitSlider(nullptr)
		, m_pFailureLimitSpinBox(nullptr)
		, m_pSoundCheckBox(nullptr)
		, m_pOkButton(nullptr)
		, m_pCancelButton(nullptr)
		, m_pDefaultButton(nullptr)
	{
		initUi();
		setControlsFromSettings(settings);
	}

	AppleSettings settings() const
	{
		AppleSettings settings;
		settings.level = m_pLevelSpinBox->value();
		settings.maxVisibleApples = m_pMaxApplesSpinBox->value();
		settings.targetSuccessCount = m_pTargetSpinBox->value();
		settings.failureLimit = m_pFailureLimitSpinBox->value();
		settings.soundEnabled = m_pSoundCheckBox->isChecked();
		settings.normalize();
		return settings;
	}

private:
	void paintEvent(QPaintEvent *pEvent) override
	{
		Q_UNUSED(pEvent);

		QPainter painter(this);
		painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
		painter.drawPixmap(rect(), ResourceService::instance().pixmap(ResourceId::AppleSetup));
	}

	void initUi()
	{
		setWindowTitle(tr("Apple Settings"));
		setModal(true);
		setFixedSize(SettingsDialogHelpers::referenceDialogSize());
		setWindowFlags(windowFlags() | Qt::FramelessWindowHint);
		setAttribute(Qt::WA_StyledBackground, false);

		m_pLevelSlider = new SpriteSlider(Qt::Horizontal, this);
		m_pLevelSlider->setRange(1, 10);
		m_pLevelSpinBox = new QSpinBox(this);
		m_pLevelSpinBox->setRange(1, 10);

		m_pMaxApplesSlider = new SpriteSlider(Qt::Horizontal, this);
		m_pMaxApplesSlider->setRange(1, 5);
		m_pMaxApplesSpinBox = new QSpinBox(this);
		m_pMaxApplesSpinBox->setRange(1, 5);

		m_pTargetSlider = new SpriteSlider(Qt::Horizontal, this);
		m_pTargetSlider->setRange(10, 1000);
		m_pTargetSpinBox = new QSpinBox(this);
		m_pTargetSpinBox->setRange(10, 1000);

		m_pFailureLimitSlider = new SpriteSlider(Qt::Horizontal, this);
		m_pFailureLimitSlider->setRange(5, 50);
		m_pFailureLimitSpinBox = new QSpinBox(this);
		m_pFailureLimitSpinBox->setRange(5, 50);

		m_pSoundCheckBox = new QCheckBox(tr("Sound Enabled"), this);
		m_pSoundCheckBox->setObjectName(QStringLiteral("appleSettingsCheckBox"));

		SettingsDialogHelpers::initSlider(m_pLevelSlider);
		SettingsDialogHelpers::initSlider(m_pMaxApplesSlider);
		SettingsDialogHelpers::initSlider(m_pTargetSlider);
		SettingsDialogHelpers::initSlider(m_pFailureLimitSlider);
		SettingsDialogHelpers::initSpinBox(m_pLevelSpinBox);
		SettingsDialogHelpers::initSpinBox(m_pMaxApplesSpinBox);
		SettingsDialogHelpers::initSpinBox(m_pTargetSpinBox);
		SettingsDialogHelpers::initSpinBox(m_pFailureLimitSpinBox);

		SettingsDialogHelpers::createSliderSpinBoxRow(this, tr("Level"), 72, m_pLevelSlider, m_pLevelSpinBox);
		SettingsDialogHelpers::createSliderSpinBoxRow(this, tr("Max Visible Apples"), 108, m_pMaxApplesSlider,
			m_pMaxApplesSpinBox);
		SettingsDialogHelpers::createSliderSpinBoxRow(this, tr("Target Success Count"), 144, m_pTargetSlider,
			m_pTargetSpinBox);
		SettingsDialogHelpers::createSliderSpinBoxRow(this, tr("Failure Limit"), 180, m_pFailureLimitSlider,
			m_pFailureLimitSpinBox);
		m_pSoundCheckBox->setGeometry(214, 217, 190, 24);

		const SettingsDialogButtons buttons = SettingsDialogHelpers::createStandardButtons(this, tr("OK"),
			tr("Cancel"), tr("Default"));
		m_pOkButton = buttons.pOkButton;
		m_pCancelButton = buttons.pCancelButton;
		m_pDefaultButton = buttons.pDefaultButton;

		setStyleSheet(QStringLiteral(
			"AppleSettingsDialog, QLabel { background: transparent; color: #000000; font-size: 13px; }"
			"QCheckBox#appleSettingsCheckBox { background: transparent; color: #000000; font-size: 13px; }"
			"QSpinBox { background: transparent; border: none; color: #000000; font-size: 12px; }"));

		connect(m_pLevelSlider, &QSlider::valueChanged, m_pLevelSpinBox, &QSpinBox::setValue);
		connect(m_pLevelSpinBox, QOverload<int>::of(&QSpinBox::valueChanged), m_pLevelSlider, &QSlider::setValue);
		connect(m_pMaxApplesSlider, &QSlider::valueChanged, m_pMaxApplesSpinBox, &QSpinBox::setValue);
		connect(m_pMaxApplesSpinBox, QOverload<int>::of(&QSpinBox::valueChanged), m_pMaxApplesSlider,
			&QSlider::setValue);
		connect(m_pTargetSlider, &QSlider::valueChanged, m_pTargetSpinBox, &QSpinBox::setValue);
		connect(m_pTargetSpinBox, QOverload<int>::of(&QSpinBox::valueChanged), m_pTargetSlider, &QSlider::setValue);
		connect(m_pFailureLimitSlider, &QSlider::valueChanged, m_pFailureLimitSpinBox, &QSpinBox::setValue);
		connect(m_pFailureLimitSpinBox, QOverload<int>::of(&QSpinBox::valueChanged), m_pFailureLimitSlider,
			&QSlider::setValue);
		connect(m_pOkButton, &QToolButton::clicked, this, &QDialog::accept);
		connect(m_pCancelButton, &QToolButton::clicked, this, &QDialog::reject);
		connect(m_pDefaultButton, &QToolButton::clicked, this, [this]()
		{
			setControlsFromSettings(AppleSettings::defaults());
		});
	}

	void setControlsFromSettings(const AppleSettings &settings)
	{
		AppleSettings normalizedSettings = settings;
		normalizedSettings.normalize();
		m_pLevelSlider->setValue(normalizedSettings.level);
		m_pLevelSpinBox->setValue(normalizedSettings.level);
		m_pMaxApplesSlider->setValue(normalizedSettings.maxVisibleApples);
		m_pMaxApplesSpinBox->setValue(normalizedSettings.maxVisibleApples);
		m_pTargetSlider->setValue(normalizedSettings.targetSuccessCount);
		m_pTargetSpinBox->setValue(normalizedSettings.targetSuccessCount);
		m_pFailureLimitSlider->setValue(normalizedSettings.failureLimit);
		m_pFailureLimitSpinBox->setValue(normalizedSettings.failureLimit);
		m_pSoundCheckBox->setChecked(normalizedSettings.soundEnabled);
	}

	QSlider *m_pLevelSlider;
	QSpinBox *m_pLevelSpinBox;
	QSlider *m_pMaxApplesSlider;
	QSpinBox *m_pMaxApplesSpinBox;
	QSlider *m_pTargetSlider;
	QSpinBox *m_pTargetSpinBox;
	QSlider *m_pFailureLimitSlider;
	QSpinBox *m_pFailureLimitSpinBox;
	QCheckBox *m_pSoundCheckBox;
	StateStripButton *m_pOkButton;
	StateStripButton *m_pCancelButton;
	StateStripButton *m_pDefaultButton;
};

} // namespace

AppleView::AppleView(QWidget *pParent)
	: QWidget(pParent)
	, m_pController(new AppleController(this))
	, m_pAudioService(nullptr)
	, m_pendingSettings(AppleSettings::defaults())
	, m_hasPendingSettings(false)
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

	const QSize referenceSize(gs_backgroundWidth, gs_backgroundHeight);
	const QRectF sceneRect = SceneGeometry::sceneRectForSize(size(), referenceSize);
	const QPixmap backgroundPixmap = ResourceService::instance().pixmap(ResourceId::AppleBackground);
	if (!backgroundPixmap.isNull())
	{
		painter.drawPixmap(sceneRect.toRect(), backgroundPixmap);
	}

	const AppleModel &model = m_pController->model();
	const double sceneScale = SceneGeometry::sceneScaleForRect(sceneRect, gs_backgroundWidth);

	if (model.state() != AppleGameState::Playing)
	{
		PaintBasket(&painter, model, sceneRect, sceneScale);
		return;
	}

	const int appleSize = m_pController->appleDrawSize();
	const int scaledAppleSize = qMax(1, static_cast<int>(appleSize * sceneScale));
	const QPixmap applePixmap = ResourceService::instance().pixmap(ResourceId::AppleNormal)
		.scaled(QSize(scaledAppleSize, scaledAppleSize), Qt::KeepAspectRatio, Qt::SmoothTransformation);
	const QPixmap badApplePixmap = ResourceService::instance().pixmap(ResourceId::AppleBad)
		.scaledToHeight(scaledAppleSize, Qt::SmoothTransformation);

	QFont letterFont = font();
	letterFont.setPointSize(qMax(14, static_cast<int>(22.0 * sceneScale)));
	letterFont.setBold(true);
	painter.setFont(letterFont);
	painter.setPen(QColor(255, 255, 255));

	for (const AppleEntity &apple : model.apples())
	{
		const QRectF appleRect = SceneGeometry::scaledRect(sceneRect, sceneScale, apple.x, apple.y,
			appleSize, appleSize);
		if (apple.state == AppleEntityState::Breaking && apple.breakElapsedSeconds >= gs_breakPauseSeconds)
		{
			const double progress = qBound(0.0,
				(apple.breakElapsedSeconds - gs_breakPauseSeconds) / (gs_breakAnimationSeconds - gs_breakPauseSeconds),
				1.0);
			const QSize badSize = badApplePixmap.size() * (1.0 + progress * 0.10);
			const QPointF appleCenter = appleRect.center();
			const QRectF badRect(appleCenter.x() - static_cast<double>(badSize.width()) / 2.0,
				appleCenter.y() - static_cast<double>(badSize.height()) / 2.0, badSize.width(), badSize.height());
			painter.save();
			painter.setOpacity(1.0 - progress * 0.25);
			painter.drawPixmap(badRect.toRect(), badApplePixmap);
			painter.restore();
		}
		else
		{
			painter.drawPixmap(appleRect.toRect(), applePixmap);
			painter.drawText(appleRect.adjusted(0, 6.0 * sceneScale, 0, 0).toRect(), Qt::AlignCenter,
				QString(apple.letter));
		}
	}

	PaintBasket(&painter, model, sceneRect, sceneScale);
}

void AppleView::keyPressEvent(QKeyEvent *pEvent)
{
	if (pEvent->isAutoRepeat())
	{
		pEvent->ignore();
		return;
	}

	const QString text = pEvent->text();
	const QChar typedLetter = text.size() == 1 ? text.at(0).toUpper() : QChar();
	const ushort typedCode = typedLetter.unicode();
	if (typedCode >= 'A' && typedCode <= 'Z')
	{
		if (m_pController->handleKey(typedLetter))
		{
			playInputSound();
		}
		pEvent->accept();
		return;
	}

	QWidget::keyPressEvent(pEvent);
}

void AppleView::resizeEvent(QResizeEvent *pEvent)
{
	QWidget::resizeEvent(pEvent);
	Q_UNUSED(pEvent);
	m_pController->setSceneSize(QSize(gs_backgroundWidth, gs_backgroundHeight));
	layoutChildren();
	update();
}

void AppleView::initUi()
{
	setObjectName(QStringLiteral("appleView"));
	setFocusPolicy(Qt::StrongFocus);
	setMinimumSize(800, 600);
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
		"QToolButton { border: none; background: transparent; }"));

	m_pController->setSceneSize(QSize(gs_backgroundWidth, gs_backgroundHeight));

	m_pStatsLabel = new QLabel(this);
	m_pStatsLabel->setObjectName(QStringLiteral("appleStatsLabel"));
	m_pStatsLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);

	m_pOverlayLabel = new QLabel(this);
	m_pOverlayLabel->setObjectName(QStringLiteral("appleOverlayLabel"));
	m_pOverlayLabel->setAlignment(Qt::AlignCenter);

	m_pStartButton = createControlButton(ResourceId::CommonPublicStart, tr("Start"));
	m_pSettingsButton = createControlButton(ResourceId::CommonPublicSetup, tr("Settings"));
	m_pPauseButton = createControlButton(ResourceId::CommonPublicPause, tr("Pause"));
	m_pEndButton = createControlButton(ResourceId::CommonPublicEnd, tr("End"));
	m_pExitButton = createControlButton(ResourceId::CommonPublicExit, tr("Exit"));

	connect(m_pStartButton, &QToolButton::clicked, this, [this]()
	{
		startGameWithPendingSettings();
		setFocus();
	});
	connect(m_pSettingsButton, &QToolButton::clicked, this, [this]()
	{
		showSettingsDialog();
		setFocus();
	});
	connect(m_pPauseButton, &QToolButton::clicked, this, [this]()
	{
		m_pController->togglePause();
		setFocus();
	});
	connect(m_pEndButton, &QToolButton::clicked, this, [this]()
	{
		m_pController->resetGame();
		setFocus();
	});
	connect(m_pExitButton, &QToolButton::clicked, this, [this]()
	{
		showExitConfirmation();
	});
	connect(m_pController, &AppleController::sceneChanged, this, [this]()
	{
		updateScene();
	});
	connect(m_pController, &AppleController::gameFinished, this, [this](bool passed)
	{
		updateScene();
		QTimer::singleShot(0, this, [this, passed]()
		{
			showResultDialog(passed);
		});
	});

	initAudio();
	updateScene();
}

void AppleView::initAudio()
{
	m_pAudioService = new AudioService(this);
	m_pAudioService->setEffect(ResourceId::AppleSoundInput, 0.70);
	m_pAudioService->setLoopingBackground(ResourceId::AppleSoundBackground, 35);
}

QToolButton *AppleView::createControlButton(ResourceId imageId, const QString &toolTip)
{
	return new StateStripButton(imageId, toolTip, this);
}

void AppleView::startGameWithPendingSettings()
{
	applyPendingSettings();
	m_pController->startGame();
}

void AppleView::applyPendingSettings()
{
	if (!m_hasPendingSettings)
	{
		return;
	}

	m_pController->setSettings(m_pendingSettings);
	m_hasPendingSettings = false;
}

AppleSettings AppleView::settingsForDialog() const
{
	if (m_hasPendingSettings)
	{
		return m_pendingSettings;
	}

	return m_pController->model().settings();
}

void AppleView::showSettingsDialog()
{
	const AppleGameState previousState = m_pController->model().state();
	const bool shouldResumeAfterDialog = previousState == AppleGameState::Playing;
	const bool hasActiveRound = previousState == AppleGameState::Playing || previousState == AppleGameState::Paused;
	if (shouldResumeAfterDialog)
	{
		m_pController->pauseGame();
	}

	const AppleSettings dialogSettings = settingsForDialog();
	AppleSettingsDialog dialog(dialogSettings, this);
	if (dialog.exec() != QDialog::Accepted)
	{
		if (shouldResumeAfterDialog)
		{
			m_pController->resumeGame();
		}
		setFocus();
		return;
	}

	const AppleSettings newSettings = dialog.settings();
	SettingsDialogHelpers::handleAcceptedSettings(this, newSettings, dialogSettings, hasActiveRound,
		shouldResumeAfterDialog, tr("Restart Game"),
		tr("Settings changed. Restart now?\nChoose Cancel to apply these settings to the next game."),
		[this](const AppleSettings &settings)
		{
			m_pendingSettings = settings;
			m_hasPendingSettings = true;
		},
		[this]() { applyPendingSettings(); },
		[this]() { startGameWithPendingSettings(); },
		[this]() { m_pController->resumeGame(); });

	setFocus();
}

void AppleView::showResultDialog(bool passed)
{
	const AppleModel &model = m_pController->model();
	QMessageBox dialog(this);
	dialog.setWindowTitle(passed ? tr("Apple Passed") : tr("Apple Failed"));
	dialog.setIcon(passed ? QMessageBox::Information : QMessageBox::Warning);
	dialog.setText(passed ? tr("You passed this level.") : tr("Failure limit reached."));
	dialog.setInformativeText(tr("Success: %1\nFailure: %2\nAccuracy: %3%")
		.arg(model.successCount())
		.arg(model.failureCount())
		.arg(model.accuracy(), 0, 'f', 1));

	QAbstractButton *pNextLevelButton = nullptr;
	if (passed && model.settings().level < 10)
	{
		pNextLevelButton = dialog.addButton(tr("Next Level"), QMessageBox::AcceptRole);
	}
	QAbstractButton *pReplayButton = dialog.addButton(tr("Replay"), QMessageBox::AcceptRole);
	QAbstractButton *pEndButton = dialog.addButton(tr("End"), QMessageBox::RejectRole);
	dialog.setDefaultButton(qobject_cast<QPushButton *>(pNextLevelButton != nullptr ? pNextLevelButton : pReplayButton));

	dialog.exec();
	const QAbstractButton *pClickedButton = dialog.clickedButton();
	if (pClickedButton == pNextLevelButton)
	{
		AppleSettings nextSettings = m_hasPendingSettings ? m_pendingSettings : model.settings();
		nextSettings.level = qMin(10, nextSettings.level + 1);
		m_pController->setSettings(nextSettings);
		m_hasPendingSettings = false;
		m_pController->startGame();
	}
	else if (pClickedButton == pReplayButton)
	{
		startGameWithPendingSettings();
	}
	else
	{
		Q_UNUSED(pEndButton);
		m_pController->resetGame();
	}

	setFocus();
}

void AppleView::showExitConfirmation()
{
	const AppleGameState previousState = m_pController->model().state();
	if (previousState == AppleGameState::Playing)
	{
		m_pController->pauseGame();
	}

	const QMessageBox::StandardButton reply = QMessageBox::question(this, tr("Exit Apple"),
		tr("Exit Apple and return to the main menu?"), QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
	if (reply == QMessageBox::Yes)
	{
		m_pController->resetGame();
		emit exitRequested();
		return;
	}

	if (previousState == AppleGameState::Playing)
	{
		m_pController->resumeGame();
	}
	setFocus();
}

void AppleView::layoutChildren()
{
	const QSize referenceSize(gs_backgroundWidth, gs_backgroundHeight);
	const QRectF sceneRect = SceneGeometry::sceneRectForSize(size(), referenceSize);
	const double sceneScale = SceneGeometry::sceneScaleForRect(sceneRect, gs_backgroundWidth);

	m_pStatsLabel->adjustSize();
	m_pStatsLabel->setGeometry(static_cast<int>(sceneRect.left() + gs_statsMargin * sceneScale),
		static_cast<int>(sceneRect.top() + gs_statsMargin * sceneScale), qMax(300, m_pStatsLabel->sizeHint().width()),
		m_pStatsLabel->sizeHint().height());

	struct ButtonPlacement
	{
		QToolButton *pButton;
		ButtonSlot slot;
	};

	const ButtonPlacement placements[] = {
		{m_pStartButton, gs_startButtonSlot},
		{m_pSettingsButton, gs_settingsButtonSlot},
		{m_pPauseButton, gs_pauseButtonSlot},
		{m_pEndButton, gs_endButtonSlot},
		{m_pExitButton, gs_exitButtonSlot}
	};

	for (const ButtonPlacement &placement : placements)
	{
		const StateStripButton *pImageButton = dynamic_cast<const StateStripButton *>(placement.pButton);
		const QSize naturalSize = (pImageButton == nullptr) ? placement.pButton->sizeHint() : pImageButton->naturalSize();
		const int buttonWidth = qMax(1, static_cast<int>(naturalSize.width() * sceneScale));
		const int buttonHeight = qMax(1, static_cast<int>(naturalSize.height() * sceneScale));
		placement.pButton->setGeometry(static_cast<int>(sceneRect.left() + placement.slot.x * sceneScale),
			static_cast<int>(sceneRect.top() + placement.slot.y * sceneScale), buttonWidth, buttonHeight);
	}

	const int overlayMaxWidth = qMax(220, static_cast<int>(sceneRect.width() - 80 * sceneScale));
	m_pOverlayLabel->setMaximumWidth(overlayMaxWidth);
	m_pOverlayLabel->adjustSize();
	const QSize overlaySize = m_pOverlayLabel->sizeHint();
	m_pOverlayLabel->setGeometry(static_cast<int>(sceneRect.center().x() - static_cast<double>(overlaySize.width()) / 2),
		static_cast<int>(sceneRect.center().y() - static_cast<double>(overlaySize.height()) / 2), overlaySize.width(),
		overlaySize.height());
}

void AppleView::updateScene()
{
	updateStats();
	updateControls();
	updateOverlay();
	updateAudioState();
	layoutChildren();
	update();
}

void AppleView::updateStats()
{
	const AppleModel &model = m_pController->model();
	m_pStatsLabel->setText(tr("Success: %1/%2   Failure: %3/%4   Accuracy: %5%")
		.arg(model.successCount())
		.arg(model.settings().targetSuccessCount)
		.arg(model.failureCount())
		.arg(model.settings().failureLimit)
		.arg(model.accuracy(), 0, 'f', 1));
}

void AppleView::updateControls()
{
	const AppleGameState state = m_pController->model().state();
	m_pStartButton->setEnabled(state == AppleGameState::Idle || state == AppleGameState::End);
	m_pPauseButton->setEnabled(state == AppleGameState::Playing || state == AppleGameState::Paused);
	m_pPauseButton->setToolTip(state == AppleGameState::Paused ? tr("Resume") : tr("Pause"));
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

void AppleView::updateAudioState()
{
	if (m_pAudioService == nullptr)
	{
		return;
	}

	const AppleModel &model = m_pController->model();
	if (!model.settings().soundEnabled)
	{
		m_pAudioService->stopBackground();
		return;
	}

	switch (model.state())
	{
	case AppleGameState::Playing:
		m_pAudioService->playBackground();
		break;
	case AppleGameState::Paused:
		m_pAudioService->pauseBackground();
		break;
	case AppleGameState::Idle:
	case AppleGameState::End:
		m_pAudioService->stopBackground();
		break;
	}
}

void AppleView::playInputSound()
{
	if (!m_pController->model().settings().soundEnabled || m_pAudioService == nullptr)
	{
		return;
	}

	m_pAudioService->playEffect();
}

} // namespace typegame
