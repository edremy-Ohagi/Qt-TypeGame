#include <QtTest/QtTest>

#include <QApplication>
#include <QByteArray>
#include <QCoreApplication>
#include <QElapsedTimer>
#include <QFile>
#include <QGuiApplication>
#include <QIcon>
#include <QLabel>
#include <QPixmap>
#include <QScreen>
#include <QSet>
#include <QSize>
#include <QToolButton>
#include <QVector>
#include <QWidget>

#include "app/main_window.h"
#include "apple/apple_view.h"
#include "common/resources/resource_service.h"
#include "space/space_view.h"

namespace typegame {

void ConfigureHighDpiForCompatTest()
{
	QCoreApplication::setAttribute(Qt::AA_EnableHighDpiScaling, true);
	QCoreApplication::setAttribute(Qt::AA_UseHighDpiPixmaps, true);
#if QT_VERSION >= QT_VERSION_CHECK(5, 14, 0)
	QGuiApplication::setHighDpiScaleFactorRoundingPolicy(Qt::HighDpiScaleFactorRoundingPolicy::PassThrough);
#endif
}

namespace {

const int MAIN_WINDOW_CONSTRUCTION_BUDGET_MS = 200;
constexpr int FIRST_EXPOSE_BUDGET_MS = 200;
constexpr int RESOURCE_LOAD_BUDGET_MS = 1500;
constexpr int DEFERRED_MENU_COMPLETION_TIMEOUT_MS = 1000;
constexpr const char *gs_menuImageResourceIdProperty = "menuImageResourceId";
constexpr const char *gs_menuThumbnailResourceIdProperty = "menuThumbnailResourceId";

QVector<ResourceId> ImageResourceIds()
{
	return QVector<ResourceId>()
		<< ResourceId::AppIcon
		<< ResourceId::AppIconMenu
		<< ResourceId::CommonCancel
		<< ResourceId::CommonDefault
		<< ResourceId::CommonMainDialogBackground
		<< ResourceId::CommonMainDialogExit
		<< ResourceId::CommonMainDialogReplay
		<< ResourceId::CommonNo
		<< ResourceId::CommonOk
		<< ResourceId::CommonPublicEnd
		<< ResourceId::CommonPublicExit
		<< ResourceId::CommonPublicPause
		<< ResourceId::CommonPublicSetup
		<< ResourceId::CommonPublicStart
		<< ResourceId::CommonSliderBackground
		<< ResourceId::CommonSliderHandle
		<< ResourceId::CommonYes
		<< ResourceId::AppleBackground
		<< ResourceId::AppleMenuThumbnail
		<< ResourceId::AppleBad
		<< ResourceId::AppleBasket
		<< ResourceId::AppleDialogBackground
		<< ResourceId::AppleDialogEnd
		<< ResourceId::AppleDialogNext
		<< ResourceId::AppleDialogReplay
		<< ResourceId::AppleNormal
		<< ResourceId::AppleSetup
		<< ResourceId::AppleSmall
		<< ResourceId::SpaceSetup
		<< ResourceId::SpaceCheckboxButton
		<< ResourceId::SpaceBackground
		<< ResourceId::SpaceBomb
		<< ResourceId::SpaceCaptionBack
		<< ResourceId::SpaceEnemyAircraft
		<< ResourceId::SpaceEnemyMeteor
		<< ResourceId::SpaceExit
		<< ResourceId::SpaceExplosion
		<< ResourceId::SpaceHighScoreBackground
		<< ResourceId::SpaceHighScore
		<< ResourceId::SpaceLabelLife
		<< ResourceId::SpaceLabelScore
		<< ResourceId::SpaceLabelTime
		<< ResourceId::SpaceLife
		<< ResourceId::SpaceLifeOver
		<< ResourceId::SpaceMainMenuBackground
		<< ResourceId::SpaceMenuThumbnail
		<< ResourceId::SpaceOption
		<< ResourceId::SpaceReturn
		<< ResourceId::SpaceShip
		<< ResourceId::SpaceStars
		<< ResourceId::SpaceStart;
}

QVector<ResourceId> SoundResourceIds()
{
	return QVector<ResourceId>()
		<< ResourceId::CommonSoundAnimatedButtonClick
		<< ResourceId::CommonSoundAnimatedButtonEnter
		<< ResourceId::CommonSoundButtonClick
		<< ResourceId::CommonSoundGlide
		<< ResourceId::CommonSoundType
		<< ResourceId::AppleSoundBackground
		<< ResourceId::AppleSoundInput
		<< ResourceId::SpaceSoundBackground
		<< ResourceId::SpaceSoundBlast
		<< ResourceId::SpaceSoundPlaneOut
		<< ResourceId::SpaceSoundShoot
		<< ResourceId::SpaceSoundWordOut
		<< ResourceId::SpaceSoundUpgrade;
}

QVector<ResourceId> AllResourceIds()
{
	QVector<ResourceId> resourceIds = ImageResourceIds();
	resourceIds += SoundResourceIds();
	return resourceIds;
}

QVector<QSize> RequiredResolutions()
{
	return QVector<QSize>()
		<< QSize(1366, 768)
		<< QSize(1920, 1080)
		<< QSize(2560, 1440)
		<< QSize(3840, 2160);
}

QString ResourceFailureMessage(const QString &reason, ResourceId resourceId, const QString &path)
{
	return QStringLiteral("%1: id=%2 path=%3")
		.arg(reason)
		.arg(static_cast<int>(resourceId))
		.arg(path);
}

QRect GeometryInRoot(const QWidget *pRoot, const QWidget *pChild)
{
	if (pRoot == nullptr || pChild == nullptr || pChild->parentWidget() == nullptr)
	{
		return QRect();
	}

	return QRect(pChild->parentWidget()->mapTo(pRoot, pChild->pos()), pChild->size());
}

void VerifyDirectChildGeometry(QWidget *pView, const QString &viewName)
{
	QVERIFY(pView != nullptr);

	const QRect rootRect = pView->rect().adjusted(-2, -2, 2, 2);
	const QList<QWidget *> children = pView->findChildren<QWidget *>(QString(), Qt::FindDirectChildrenOnly);
	QVERIFY2(children.size() >= 5, qPrintable(QStringLiteral("%1 has too few child widgets").arg(viewName)));

	for (QWidget *pChild : children)
	{
		if (pChild == nullptr || pChild->isWindow())
		{
			continue;
		}

		const QRect childRect = GeometryInRoot(pView, pChild);
		const QString childName = QStringLiteral("%1 child %2 geometry %3")
			.arg(viewName)
			.arg(QString::fromLatin1(pChild->metaObject()->className()))
			.arg(QStringLiteral("%1,%2 %3x%4")
				.arg(childRect.x())
				.arg(childRect.y())
				.arg(childRect.width())
				.arg(childRect.height()));
		QVERIFY2(childRect.width() > 0 && childRect.height() > 0, qPrintable(childName));
		QVERIFY2(rootRect.contains(childRect), qPrintable(childName));
	}
}

void ResizeAndVerifyGameViews(const QSize &resolution)
{
	AppleView appleView;
	SpaceView spaceView;

	appleView.resize(resolution);
	spaceView.resize(resolution);
	QCoreApplication::processEvents();

	VerifyDirectChildGeometry(&appleView, QStringLiteral("AppleView %1x%2")
		.arg(resolution.width())
		.arg(resolution.height()));
	VerifyDirectChildGeometry(&spaceView, QStringLiteral("SpaceView %1x%2")
		.arg(resolution.width())
		.arg(resolution.height()));
}

bool LabelHasPixmap(const QLabel *pLabel)
{
	if (pLabel == nullptr)
	{
		return false;
	}

	const QPixmap pixmap = pLabel->pixmap(Qt::ReturnByValue);
	return !pixmap.isNull();
}

bool ButtonHasIcon(const QToolButton *pButton)
{
	return pButton != nullptr && !pButton->icon().isNull();
}

} // namespace

class AppCompatTest : public QObject
{
	Q_OBJECT

private slots:
	void highDpiAttributesAreEnabled();
	void mainWindowStartsWithinBudget();
	void mainMenuDeferredAssetsComplete();
	void resourcesLoadWithinBudget();
	void resourceFallbacksAreNonCrashing();
	void gameViewsAdaptToRequiredResolutions();
};

void AppCompatTest::highDpiAttributesAreEnabled()
{
	QVERIFY(QCoreApplication::testAttribute(Qt::AA_EnableHighDpiScaling));
	QVERIFY(QCoreApplication::testAttribute(Qt::AA_UseHighDpiPixmaps));

	QScreen *pScreen = QGuiApplication::primaryScreen();
	QVERIFY(pScreen != nullptr);

	const QByteArray requestedScale = qgetenv("QT_SCALE_FACTOR");
	qInfo("QT_SCALE_FACTOR=%s primaryDevicePixelRatio=%.2f logicalDpi=%.2f",
		requestedScale.constData(),
		pScreen->devicePixelRatio(),
		pScreen->logicalDotsPerInch());
}

void AppCompatTest::resourcesLoadWithinBudget()
{
	const QVector<ResourceId> allResourceIds = AllResourceIds();
	const int finalResourceId = static_cast<int>(ResourceId::SpaceSoundUpgrade);
	QCOMPARE(allResourceIds.size(), finalResourceId + 1);

	QSet<int> seenResourceIds;
	for (const ResourceId resourceId : allResourceIds)
	{
		seenResourceIds.insert(static_cast<int>(resourceId));
	}
	for (int resourceIndex = 0; resourceIndex <= finalResourceId; ++resourceIndex)
	{
		QVERIFY2(seenResourceIds.contains(resourceIndex),
			qPrintable(QStringLiteral("Resource id %1 is missing from compatibility coverage").arg(resourceIndex)));
	}

	const ResourceService &resourceService = ResourceService::instance();
	QElapsedTimer timer;
	timer.start();

	for (const ResourceId resourceId : ImageResourceIds())
	{
		const QString path = resourceService.path(resourceId);
		QVERIFY2(path.startsWith(QStringLiteral(":/")),
			qPrintable(ResourceFailureMessage(QStringLiteral("resource path is not a qrc alias"), resourceId, path)));
		QVERIFY2(QFile::exists(path),
			qPrintable(ResourceFailureMessage(QStringLiteral("resource path does not exist"), resourceId, path)));

		const QPixmap pixmap(path);
		QVERIFY2(!pixmap.isNull(),
			qPrintable(ResourceFailureMessage(QStringLiteral("image resource could not be decoded"), resourceId, path)));
	}

	for (const ResourceId resourceId : SoundResourceIds())
	{
		const QString path = resourceService.path(resourceId);
		QVERIFY2(path.startsWith(QStringLiteral(":/")),
			qPrintable(ResourceFailureMessage(QStringLiteral("sound path is not a qrc alias"), resourceId, path)));
		QVERIFY2(QFile::exists(path),
			qPrintable(ResourceFailureMessage(QStringLiteral("sound resource path does not exist"), resourceId, path)));
	}

	const qint64 elapsedMs = timer.elapsed();
	qInfo("Loaded and validated %d resources in %lld ms", allResourceIds.size(), elapsedMs);
	QVERIFY2(elapsedMs < RESOURCE_LOAD_BUDGET_MS,
		qPrintable(QStringLiteral("Resource load exceeded %1 ms: %2 ms")
			.arg(RESOURCE_LOAD_BUDGET_MS)
			.arg(elapsedMs)));
}

void AppCompatTest::resourceFallbacksAreNonCrashing()
{
	const ResourceService &resourceService = ResourceService::instance();
	const ResourceId missingResourceId = static_cast<ResourceId>(999);

	const QPixmap missingPixmap = resourceService.pixmap(missingResourceId);
	QVERIFY(!missingPixmap.isNull());

	const QPixmap missingStatePixmap = resourceService.statePixmap(missingResourceId, ResourceState::Pressed);
	QVERIFY(!missingStatePixmap.isNull());

	const QPixmap missingSpriteFrame = resourceService.spriteFramePixmap(missingResourceId, 2, 1);
	QVERIFY(!missingSpriteFrame.isNull());

	const QIcon missingIcon = resourceService.icon(missingResourceId);
	QVERIFY(!missingIcon.isNull());
}

void AppCompatTest::mainWindowStartsWithinBudget()
{
	QElapsedTimer constructionTimer;
	constructionTimer.start();

	MainWindow mainWindow;
	const qint64 constructionMs = constructionTimer.elapsed();
	QVERIFY2(constructionMs < MAIN_WINDOW_CONSTRUCTION_BUDGET_MS,
		qPrintable(QStringLiteral("MainWindow construction exceeded %1 ms: %2 ms")
			.arg(MAIN_WINDOW_CONSTRUCTION_BUDGET_MS)
			.arg(constructionMs)));

	QElapsedTimer exposeTimer;
	exposeTimer.start();
	mainWindow.show();
	QVERIFY(QTest::qWaitForWindowExposed(&mainWindow, FIRST_EXPOSE_BUDGET_MS));
	QCoreApplication::processEvents();

	const qint64 exposeMs = exposeTimer.elapsed();
	qInfo("MainWindow construction completed in %lld ms; first expose completed in %lld ms",
		constructionMs,
		exposeMs);
	QVERIFY2(exposeMs < FIRST_EXPOSE_BUDGET_MS,
		qPrintable(QStringLiteral("First expose exceeded %1 ms: %2 ms")
			.arg(FIRST_EXPOSE_BUDGET_MS)
			.arg(exposeMs)));
}

void AppCompatTest::mainMenuDeferredAssetsComplete()
{
	MainWindow mainWindow;
	mainWindow.show();
	QVERIFY(QTest::qWaitForWindowExposed(&mainWindow));

	QLabel *pHeaderIconLabel = mainWindow.findChild<QLabel *>(QStringLiteral("mainHeaderIconLabel"));
	QToolButton *pAppleCardButton = mainWindow.findChild<QToolButton *>(QStringLiteral("appleCardButton"));
	QToolButton *pSpaceCardButton = mainWindow.findChild<QToolButton *>(QStringLiteral("spaceCardButton"));
	QVERIFY(pHeaderIconLabel != nullptr);
	QVERIFY(pAppleCardButton != nullptr);
	QVERIFY(pSpaceCardButton != nullptr);

	QTRY_VERIFY_WITH_TIMEOUT(LabelHasPixmap(pHeaderIconLabel), DEFERRED_MENU_COMPLETION_TIMEOUT_MS);
	QTRY_VERIFY_WITH_TIMEOUT(!mainWindow.windowIcon().isNull(), DEFERRED_MENU_COMPLETION_TIMEOUT_MS);
	QTRY_VERIFY_WITH_TIMEOUT(ButtonHasIcon(pAppleCardButton), DEFERRED_MENU_COMPLETION_TIMEOUT_MS);
	QTRY_VERIFY_WITH_TIMEOUT(ButtonHasIcon(pSpaceCardButton), DEFERRED_MENU_COMPLETION_TIMEOUT_MS);

	QCOMPARE(pHeaderIconLabel->property(gs_menuImageResourceIdProperty).toInt(),
		static_cast<int>(ResourceId::AppIcon));
	QCOMPARE(pAppleCardButton->property(gs_menuThumbnailResourceIdProperty).toInt(),
		static_cast<int>(ResourceId::AppleMenuThumbnail));
	QCOMPARE(pSpaceCardButton->property(gs_menuThumbnailResourceIdProperty).toInt(),
		static_cast<int>(ResourceId::SpaceMenuThumbnail));
}

void AppCompatTest::gameViewsAdaptToRequiredResolutions()
{
	for (const QSize &resolution : RequiredResolutions())
	{
		ResizeAndVerifyGameViews(resolution);
		qInfo("Validated AppleView and SpaceView layout at %dx%d", resolution.width(), resolution.height());
	}
}

} // namespace typegame

int main(int argc, char *argv[])
{
	typegame::ConfigureHighDpiForCompatTest();
	QApplication application(argc, argv);
	typegame::AppCompatTest test;
	return QTest::qExec(&test, argc, argv);
}

#include "app_compat_test.moc"
