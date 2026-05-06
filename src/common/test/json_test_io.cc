#include "common/test/json_test_io.h"

#include <QTextStream>

#include "common/config/json_config.h"

namespace typegame {

bool JsonTestIo::readObjectFile(const QString &filePath, QJsonObject *pObject, QStringList *pErrors)
{
	const JsonConfigReadResult result = JsonConfig::readObjectFile(filePath);
	if (!result.ok())
	{
		if (pErrors != nullptr)
		{
			*pErrors += result.errors;
		}
		return false;
	}

	if (pObject != nullptr)
	{
		*pObject = result.object;
	}
	return true;
}

bool JsonTestIo::writeObjectFile(const QString &filePath, const QJsonObject &object, QStringList *pErrors)
{
	return JsonConfig::writeObjectFile(filePath, object, pErrors);
}

bool JsonTestIo::writeObjectFileAndReport(const QString &filePath, const QJsonObject &object, QTextStream *pOut)
{
	QStringList errors;
	if (writeObjectFile(filePath, object, &errors))
	{
		return true;
	}

	if (pOut != nullptr)
	{
		for (const QString &error : errors)
		{
			*pOut << error << "\n";
		}
		pOut->flush();
	}
	return false;
}

void JsonTestIo::appendErrors(const QStringList &errors, QJsonArray *pArray)
{
	if (pArray == nullptr)
	{
		return;
	}

	for (const QString &error : errors)
	{
		pArray->append(error);
	}
}

QChar JsonTestIo::nextConfiguredLetter(const QString &letters, int *pLetterIndex,
	const QVector<QChar> &availableLetters)
{
	if (pLetterIndex == nullptr || letters.isEmpty() || availableLetters.isEmpty())
	{
		return QChar();
	}

	for (int attempt = 0; attempt < letters.size(); ++attempt)
	{
		const QChar letter = letters.at(*pLetterIndex % letters.size()).toUpper();
		++(*pLetterIndex);
		if (availableLetters.contains(letter))
		{
			return letter;
		}
	}

	return QChar();
}

} // namespace typegame
