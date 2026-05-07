#include "common/config/json_config.h"

#include <QByteArray>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>

namespace typegame {

bool JsonConfigReadResult::ok() const
{
	return errors.isEmpty();
}

JsonConfigReadResult JsonConfig::readObjectFile(const QString &filePath)
{
	JsonConfigReadResult result;
	QFile file(filePath);
	if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
	{
		result.errors.append(QStringLiteral("Failed to open input file: %1").arg(file.errorString()));
		return result;
	}

	QJsonParseError parseError;
	const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
	if (parseError.error != QJsonParseError::NoError)
	{
		result.errors.append(QStringLiteral("Invalid input JSON: %1 at offset %2")
			.arg(parseError.errorString())
			.arg(parseError.offset));
		return result;
	}

	if (!document.isObject())
	{
		result.errors.append(QStringLiteral("Input JSON root must be an object."));
		return result;
	}

	result.object = document.object();
	return result;
}

bool JsonConfig::writeObjectFile(const QString &filePath, const QJsonObject &object, QStringList *pErrors)
{
	QStringList localErrors;
	QStringList *pTargetErrors = (pErrors == nullptr) ? &localErrors : pErrors;

	QFileInfo fileInfo(filePath);
	if (!fileInfo.absoluteDir().exists() && !QDir().mkpath(fileInfo.absolutePath()))
	{
		pTargetErrors->append(QStringLiteral("Failed to create output directory: %1").arg(fileInfo.absolutePath()));
		return false;
	}

	QFile file(filePath);
	if (!file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate))
	{
		pTargetErrors->append(QStringLiteral("Failed to open output file: %1").arg(file.errorString()));
		return false;
	}

	QByteArray content = QJsonDocument(object).toJson(QJsonDocument::Indented);
	content.append('\n');
	const qint64 bytesWritten = file.write(content);
	if (bytesWritten != content.size())
	{
		pTargetErrors->append(QStringLiteral("Failed to write complete output file: %1").arg(file.errorString()));
		return false;
	}
	if (!file.flush())
	{
		pTargetErrors->append(QStringLiteral("Failed to flush output file: %1").arg(file.errorString()));
		return false;
	}

	return true;
}

QString JsonConfig::filterLetters(const QString &letters)
{
	QString filteredLetters;
	for (const QChar character : letters)
	{
		const QChar upperCharacter = character.toUpper();
		const ushort code = upperCharacter.unicode();
		if (code >= 'A' && code <= 'Z')
		{
			filteredLetters.append(upperCharacter);
		}
	}

	return filteredLetters;
}

int JsonConfig::readInt(const QJsonObject &object, const QStringList &keys, int defaultValue)
{
	for (const QString &key : keys)
	{
		if (object.contains(key) && object.value(key).isDouble())
		{
			return object.value(key).toInt();
		}
	}

	return defaultValue;
}

bool JsonConfig::readBool(const QJsonObject &object, const QStringList &keys, bool defaultValue)
{
	for (const QString &key : keys)
	{
		if (object.contains(key) && object.value(key).isBool())
		{
			return object.value(key).toBool();
		}
	}

	return defaultValue;
}

double JsonConfig::readDouble(const QJsonObject &object, const QStringList &keys, double defaultValue)
{
	for (const QString &key : keys)
	{
		if (object.contains(key) && object.value(key).isDouble())
		{
			return object.value(key).toDouble();
		}
	}

	return defaultValue;
}

QString JsonConfig::readString(const QJsonObject &object, const QStringList &keys, const QString &defaultValue)
{
	for (const QString &key : keys)
	{
		if (object.contains(key) && object.value(key).isString())
		{
			return object.value(key).toString();
		}
	}

	return defaultValue;
}

QVector<double> JsonConfig::readDoubleArray(const QJsonObject &object, const QString &key)
{
	QVector<double> values;
	if (!object.contains(key) || !object.value(key).isArray())
	{
		return values;
	}

	const QJsonArray array = object.value(key).toArray();
	values.reserve(array.size());
	for (const QJsonValue &value : array)
	{
		if (value.isDouble())
		{
			values.append(value.toDouble());
		}
	}

	return values;
}

} // namespace typegame
