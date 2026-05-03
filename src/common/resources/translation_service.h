/* -------------------------------------------------------------------------
//    文件名      ：    translation_service.h
//    创建者      ：    Codex
//    创建时间    ：    2026-05-03
//    功能描述    ：    Qt translation installation service
//    版权信息    ：    Copyright (c) 2026
// -------------------------------------------------------------------------*/

#ifndef __TYPEGAME_TRANSLATION_SERVICE_H__
#define __TYPEGAME_TRANSLATION_SERVICE_H__

#include <QLocale>
#include <QString>
#include <QTranslator>

namespace typegame {

class TranslationService
{
public:
	TranslationService();
	~TranslationService() = default;

	TranslationService(const TranslationService &other) = delete;
	TranslationService &operator=(const TranslationService &other) = delete;

	bool installForLocale(const QLocale &locale);
	bool isInstalled() const;
	QString lastError() const;

private:
	static QString translationDirectoryPath();
	static QString translationBaseName(const QLocale &locale);

	QTranslator m_translator;
	bool m_isInstalled;
	QString m_lastError;
};

} // namespace typegame

#endif // __TYPEGAME_TRANSLATION_SERVICE_H__
