#include "app/application.h"

#include <QApplication>
#include <QCoreApplication>
#include <QDebug>
#include <QGuiApplication>
#include <QLocale>
#include <QStringList>
#include <QTextStream>
#include <QtGlobal>

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include "apple/apple_test_runner.h"
#include "app/main_window.h"
#include "common/logging/logger.h"
#include "common/resources/resource_service.h"
#include "common/resources/translation_service.h"
#include "common/test/command_line_options.h"
#include "common/test/test_console.h"
#include "space/space_test_runner.h"

namespace typegame {
namespace {

QStringList ArgumentsFromRaw(int argc, char *argv[])
{
	QStringList arguments;
	for (int index = 0; index < argc; ++index)
	{
		arguments.append(QString::fromLocal8Bit(argv[index]));
	}

	return arguments;
}

int RunTestMode(int argc, char *argv[], const CommandLineOptions &options)
{
	EnsureTestConsole();
	QCoreApplication coreApplication(argc, argv);
	QCoreApplication::setApplicationName(QStringLiteral("Kingsoft Typewriting Qt"));
	QCoreApplication::setOrganizationName(QStringLiteral("TypeGame"));
	Logger::install(LoggerOutput::FileAndConsole);
	qInfo() << "Starting TypeGame command-line test mode";

	QTextStream out(stdout);
	QTextStream err(stderr);
	if (!options.error.isEmpty())
	{
		err << options.error << "\n";
		err.flush();
		return 2;
	}

	if (options.gameName == QStringLiteral("apple"))
	{
		AppleTestRunner runner;
		return runner.run(options.inputFilePath, options.outputFilePath);
	}
	if (options.gameName == QStringLiteral("space"))
	{
		SpaceTestRunner runner;
		return runner.run(options.inputFilePath, options.outputFilePath);
	}

	err << "Unsupported test game: " << options.gameName << "\n";
	err.flush();
	return 2;
}

void ReleaseConsoleForGuiMode()
{
#ifdef Q_OS_WIN
	FreeConsole();
#endif
}

void ConfigureHighDpi()
{
	QCoreApplication::setAttribute(Qt::AA_EnableHighDpiScaling, true);
	QCoreApplication::setAttribute(Qt::AA_UseHighDpiPixmaps, true);
#if QT_VERSION >= QT_VERSION_CHECK(5, 14, 0)
	QGuiApplication::setHighDpiScaleFactorRoundingPolicy(Qt::HighDpiScaleFactorRoundingPolicy::PassThrough);
#endif
}

} // namespace

int Application::run(int argc, char *argv[])
{
	ConfigureHighDpi();

	const CommandLineOptionsParser parser;
	const CommandLineOptions options = parser.parse(ArgumentsFromRaw(argc, argv));
	if (options.isTestMode)
	{
		return RunTestMode(argc, argv, options);
	}

	ReleaseConsoleForGuiMode();

	QApplication qtApplication(argc, argv);
	QCoreApplication::setApplicationName(QStringLiteral("Kingsoft Typewriting Qt"));
	QCoreApplication::setOrganizationName(QStringLiteral("TypeGame"));
	Logger::install(LoggerOutput::FileOnly);
	qInfo() << "Starting TypeGame GUI mode";
	QApplication::setWindowIcon(ResourceService::instance().icon(ResourceId::AppIcon));

	TranslationService translationService;
	if (!translationService.installForLocale(QLocale::system()))
	{
		qWarning() << translationService.lastError();
	}

	MainWindow mainWindow;
	mainWindow.show();

	return qtApplication.exec();
}

} // namespace typegame
