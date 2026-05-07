#include "common/resources/translation_service.h"

#include <QCoreApplication>
#include <QDir>

namespace typegame {

TranslationService::TranslationService()
	: m_translator()
	, m_isInstalled(false)
	, m_lastError()
{
}

bool TranslationService::installForLocale(const QLocale &locale)
{
	m_lastError.clear();
	const QString baseName = translationBaseName(locale);
	if (baseName.isEmpty())
	{
		return true;
	}

	const QString directoryPath = translationDirectoryPath();
	if (!m_translator.load(baseName, directoryPath))
	{
		const QString filePath = QDir(directoryPath).filePath(baseName + QStringLiteral(".qm"));
		m_lastError = QStringLiteral("Failed to load translation file: %1").arg(filePath);
		return false;
	}

	QCoreApplication::installTranslator(&m_translator);
	m_isInstalled = true;
	return true;
}

bool TranslationService::isInstalled() const
{
	return m_isInstalled;
}

QString TranslationService::lastError() const
{
	return m_lastError;
}

QString TranslationService::translationDirectoryPath()
{
	const QDir translationDirectory(QCoreApplication::applicationDirPath());
	const QDir translationPath(translationDirectory.filePath(QStringLiteral("translations")));
	return translationPath.absolutePath();
}

QString TranslationService::translationBaseName(const QLocale &locale)
{
	if (locale.language() == QLocale::Chinese)
	{
		return QStringLiteral("typegame_zh_CN");
	}

	return QString();
}

} // namespace typegame
