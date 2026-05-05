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
#include <QMediaPlayer>
#include <QMediaPlaylist>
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
#include <QSizePolicy>
#include <QSizeF>
#include <QSlider>
#include <QSoundEffect>
#include <QSpinBox>
#include <QString>
#include <QTimer>
#include <QToolButton>
#include <QUrl>
#include <QVBoxLayout>
#include <QtGlobal>

#include "apple/apple_controller.h"
#include "common/resources/resource_service.h"

namespace typegame {
namespace {

const int gs_backgroundWidth = 800;
const int gs_backgroundHeight = 600;
const int gs_statsMargin = 16;
const double gs_breakPauseSeconds = 0.20;
const double gs_breakAnimationSeconds = 0.70;

struct ButtonSlot
{
	int x;
	int y;
};

const ButtonSlot gs_startButtonSlot = {198, 523};
const ButtonSlot gs_settingsButtonSlot = {150, 553};
const ButtonSlot gs_pauseButtonSlot = {118, 514};
const ButtonSlot gs_endButtonSlot = {163, 483};
const ButtonSlot gs_exitButtonSlot = {18, 532};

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

QUrl ResourceUrl(ResourceId resourceId)
{
	QString resourcePath = ResourceService::instance().path(resourceId);
	if (resourcePath.startsWith(QStringLiteral(":/")))
	{
		resourcePath.replace(0, 2, QStringLiteral("qrc:/"));
	}

	return QUrl(resourcePath);
}

class DialogImageButton : public QToolButton
{
public:
	explicit DialogImageButton(ResourceId imageId, const QString &toolTip, QWidget *pParent = nullptr)
		: QToolButton(pParent)
		, m_normalPixmap(ResourceService::instance().statePixmap(imageId, ResourceState::Normal))
		, m_hoverPixmap(ResourceService::instance().statePixmap(imageId, ResourceState::Hover))
		, m_pressedPixmap(ResourceService::instance().statePixmap(imageId, ResourceState::Pressed))
	{
		setToolTip(toolTip);
		setText(toolTip);
		setCursor(Qt::PointingHandCursor);
		setFocusPolicy(Qt::NoFocus);
		setMouseTracking(true);
		setAttribute(Qt::WA_TranslucentBackground, true);
		setFixedSize(m_normalPixmap.size());
	}

protected:
	void paintEvent(QPaintEvent *pEvent) override
	{
		Q_UNUSED(pEvent);

		QPixmap pixmap = m_normalPixmap;
		if (isDown() && !m_pressedPixmap.isNull())
		{
			pixmap = m_pressedPixmap;
		}
		else if (underMouse() && isEnabled() && !m_hoverPixmap.isNull())
		{
			pixmap = m_hoverPixmap;
		}

		QPainter painter(this);
		painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
		painter.drawPixmap(rect(), pixmap);
	}

private:
	QPixmap m_normalPixmap;
	QPixmap m_hoverPixmap;
	QPixmap m_pressedPixmap;
};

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
		setFixedSize(454, 314);
		setWindowFlags(windowFlags() | Qt::FramelessWindowHint);
		setAttribute(Qt::WA_StyledBackground, false);

		m_pLevelSlider = new QSlider(Qt::Horizontal, this);
		m_pLevelSlider->setRange(1, 10);
		m_pLevelSpinBox = new QSpinBox(this);
		m_pLevelSpinBox->setRange(1, 10);

		m_pMaxApplesSlider = new QSlider(Qt::Horizontal, this);
		m_pMaxApplesSlider->setRange(1, 5);
		m_pMaxApplesSpinBox = new QSpinBox(this);
		m_pMaxApplesSpinBox->setRange(1, 5);

		m_pTargetSlider = new QSlider(Qt::Horizontal, this);
		m_pTargetSlider->setRange(10, 1000);
		m_pTargetSpinBox = new QSpinBox(this);
		m_pTargetSpinBox->setRange(10, 1000);

		m_pFailureLimitSlider = new QSlider(Qt::Horizontal, this);
		m_pFailureLimitSlider->setRange(5, 50);
		m_pFailureLimitSpinBox = new QSpinBox(this);
		m_pFailureLimitSpinBox->setRange(5, 50);

		m_pSoundCheckBox = new QCheckBox(tr("Sound Enabled"), this);
		m_pSoundCheckBox->setObjectName(QStringLiteral("appleSettingsCheckBox"));

		initSlider(m_pLevelSlider);
		initSlider(m_pMaxApplesSlider);
		initSlider(m_pTargetSlider);
		initSlider(m_pFailureLimitSlider);
		initSpinBox(m_pLevelSpinBox);
		initSpinBox(m_pMaxApplesSpinBox);
		initSpinBox(m_pTargetSpinBox);
		initSpinBox(m_pFailureLimitSpinBox);

		createRow(tr("Level"), 72, m_pLevelSlider, m_pLevelSpinBox);
		createRow(tr("Max Visible Apples"), 108, m_pMaxApplesSlider, m_pMaxApplesSpinBox);
		createRow(tr("Target Success Count"), 144, m_pTargetSlider, m_pTargetSpinBox);
		createRow(tr("Failure Limit"), 180, m_pFailureLimitSlider, m_pFailureLimitSpinBox);
		m_pSoundCheckBox->setGeometry(214, 217, 190, 24);

		m_pOkButton = new DialogImageButton(ResourceId::CommonOk, tr("OK"), this);
		m_pCancelButton = new DialogImageButton(ResourceId::CommonCancel, tr("Cancel"), this);
		m_pDefaultButton = new DialogImageButton(ResourceId::CommonDefault, tr("Default"), this);
		m_pOkButton->move(185, 266);
		m_pCancelButton->move(276, 266);
		m_pDefaultButton->move(367, 266);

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

	void initSlider(QSlider *pSlider)
	{
		if (pSlider == nullptr)
		{
			return;
		}

		pSlider->setFixedHeight(24);
		pSlider->setStyleSheet(QStringLiteral(
			"QSlider { background: transparent; }"
			"QSlider::groove:horizontal { height: 4px; background: #a9aaa3; }"
			"QSlider::handle:horizontal { image: url(:/common/images/slider_slider.png);"
			" width: 22px; height: 23px; margin: -10px 0; }"));
	}

	void initSpinBox(QSpinBox *pSpinBox)
	{
		if (pSpinBox == nullptr)
		{
			return;
		}

		pSpinBox->setButtonSymbols(QAbstractSpinBox::NoButtons);
		pSpinBox->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
		pSpinBox->setFixedSize(45, 22);
	}

	void createRow(const QString &labelText, int y, QSlider *pSlider, QSpinBox *pSpinBox)
	{
		QLabel *pLabel = new QLabel(labelText, this);
		pLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
		pLabel->setGeometry(112, y, 110, 24);
		pSlider->setGeometry(234, y, 180, 24);
		pSpinBox->setGeometry(408, y + 1, 36, 22);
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
	DialogImageButton *m_pOkButton;
	DialogImageButton *m_pCancelButton;
	DialogImageButton *m_pDefaultButton;
};

class ImageStateButton : public QToolButton
{
public:
	explicit ImageStateButton(ResourceId imageId, const QString &toolTip, QWidget *pParent = nullptr)
		: QToolButton(pParent)
		, m_normalPixmap(ResourceService::instance().statePixmap(imageId, ResourceState::Normal))
		, m_hoverPixmap(ResourceService::instance().statePixmap(imageId, ResourceState::Hover))
		, m_pressedPixmap(ResourceService::instance().statePixmap(imageId, ResourceState::Pressed))
	{
		setToolTip(toolTip);
		setText(toolTip);
		setCursor(Qt::PointingHandCursor);
		setFocusPolicy(Qt::NoFocus);
		setMouseTracking(true);
		setAttribute(Qt::WA_TranslucentBackground, true);
		setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
	}

	QSize naturalSize() const
	{
		return m_normalPixmap.size();
	}

protected:
	void paintEvent(QPaintEvent *pEvent) override
	{
		Q_UNUSED(pEvent);

		QPixmap pixmap = m_normalPixmap;
		if (isDown() && !m_pressedPixmap.isNull())
		{
			pixmap = m_pressedPixmap;
		}
		else if (underMouse() && isEnabled() && !m_hoverPixmap.isNull())
		{
			pixmap = m_hoverPixmap;
		}

		QPainter painter(this);
		painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
		if (!isEnabled())
		{
			painter.setOpacity(0.45);
		}
		painter.drawPixmap(rect(), pixmap);
	}

private:
	QPixmap m_normalPixmap;
	QPixmap m_hoverPixmap;
	QPixmap m_pressedPixmap;
};

} // namespace

AppleView::AppleView(QWidget *pParent)
	: QWidget(pParent)
	, m_pController(new AppleController(this))
	, m_pInputSound(nullptr)
	, m_pBackgroundMusic(nullptr)
	, m_pBackgroundPlaylist(nullptr)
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

	const QRectF sceneRect = SceneRectForSize(size());
	const QPixmap backgroundPixmap = ResourceService::instance().pixmap(ResourceId::AppleBackground);
	if (!backgroundPixmap.isNull())
	{
		painter.drawPixmap(sceneRect.toRect(), backgroundPixmap);
	}

	const AppleModel &model = m_pController->model();
	if (model.state() == AppleGameState::Playing || model.state() == AppleGameState::Paused)
	{
		const int thresholdY = static_cast<int>(sceneRect.top()
			+ model.failureThreshold(gs_backgroundHeight) * SceneScaleForSize(size()));
		painter.setPen(QPen(QColor(215, 64, 55, 180), 2, Qt::DashLine));
		painter.drawLine(sceneRect.left(), thresholdY, sceneRect.right(), thresholdY);
	}

	if (model.state() != AppleGameState::Playing)
	{
		return;
	}

	const double sceneScale = SceneScaleForSize(size());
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
		const QRectF appleRect(sceneRect.left() + apple.x * sceneScale, sceneRect.top() + apple.y * sceneScale,
			appleSize * sceneScale, appleSize * sceneScale);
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
		if (m_pController->handleKey(text.at(0)))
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
	m_pInputSound = new QSoundEffect(this);
	m_pInputSound->setSource(ResourceUrl(ResourceId::AppleSoundInput));
	m_pInputSound->setLoopCount(1);
	m_pInputSound->setVolume(0.70);

	m_pBackgroundPlaylist = new QMediaPlaylist(this);
	m_pBackgroundPlaylist->addMedia(ResourceUrl(ResourceId::AppleSoundBackground));
	m_pBackgroundPlaylist->setPlaybackMode(QMediaPlaylist::Loop);

	m_pBackgroundMusic = new QMediaPlayer(this);
	m_pBackgroundMusic->setPlaylist(m_pBackgroundPlaylist);
	m_pBackgroundMusic->setVolume(35);
}

QToolButton *AppleView::createControlButton(ResourceId imageId, const QString &toolTip)
{
	return new ImageStateButton(imageId, toolTip, this);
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
	if (newSettings == dialogSettings)
	{
		if (shouldResumeAfterDialog)
		{
			m_pController->resumeGame();
		}
		setFocus();
		return;
	}

	if (!hasActiveRound)
	{
		m_pendingSettings = newSettings;
		m_hasPendingSettings = true;
		applyPendingSettings();
		setFocus();
		return;
	}

	const QMessageBox::StandardButton reply = QMessageBox::question(this, tr("Restart Game"),
		tr("Settings changed. Restart now?\nChoose Cancel to apply these settings to the next game."),
		QMessageBox::Yes | QMessageBox::Cancel, QMessageBox::Yes);
	if (reply == QMessageBox::Yes)
	{
		m_pendingSettings = newSettings;
		m_hasPendingSettings = true;
		startGameWithPendingSettings();
	}
	else
	{
		m_pendingSettings = newSettings;
		m_hasPendingSettings = true;
		if (shouldResumeAfterDialog)
		{
			m_pController->resumeGame();
		}
	}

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
	const QRectF sceneRect = SceneRectForSize(size());
	const double sceneScale = SceneScaleForSize(size());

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
		const ImageStateButton *pImageButton = dynamic_cast<const ImageStateButton *>(placement.pButton);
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
	if (m_pBackgroundMusic == nullptr)
	{
		return;
	}

	const AppleModel &model = m_pController->model();
	if (!model.settings().soundEnabled)
	{
		if (m_pBackgroundMusic->state() != QMediaPlayer::StoppedState)
		{
			m_pBackgroundMusic->stop();
		}
		return;
	}

	switch (model.state())
	{
	case AppleGameState::Playing:
		if (m_pBackgroundMusic->state() != QMediaPlayer::PlayingState)
		{
			m_pBackgroundMusic->play();
		}
		break;
	case AppleGameState::Paused:
		if (m_pBackgroundMusic->state() == QMediaPlayer::PlayingState)
		{
			m_pBackgroundMusic->pause();
		}
		break;
	case AppleGameState::Idle:
	case AppleGameState::End:
		if (m_pBackgroundMusic->state() != QMediaPlayer::StoppedState)
		{
			m_pBackgroundMusic->stop();
		}
		break;
	}
}

void AppleView::playInputSound()
{
	if (!m_pController->model().settings().soundEnabled || m_pInputSound == nullptr)
	{
		return;
	}

	if (m_pInputSound->isLoaded())
	{
		m_pInputSound->play();
	}
}

} // namespace typegame
