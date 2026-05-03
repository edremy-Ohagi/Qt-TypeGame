#include "app/application.h"

#include <QApplication>
#include <QCoreApplication>
#include <QDebug>
#include <QLocale>

#include "app/main_window.h"
#include "common/resources/resource_service.h"
#include "common/resources/translation_service.h"

namespace typegame {

int Application::run(int argc, char *argv[])
{
	QApplication qtApplication(argc, argv);
	QCoreApplication::setApplicationName(QStringLiteral("Kingsoft Typewriting Qt"));
	QCoreApplication::setOrganizationName(QStringLiteral("TypeGame"));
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
