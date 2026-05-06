/* -------------------------------------------------------------------------
//    文件名      ：    json_config.h
//    创建者      ：    edremy <1104615494@qq.com>
//    创建时间    ：    2026-05-06
//    功能描述    ：    共享 JSON 配置读取与写出工具
// -------------------------------------------------------------------------*/

#ifndef __TYPEGAME_JSON_CONFIG_H__
#define __TYPEGAME_JSON_CONFIG_H__

#include <QJsonObject>
#include <QString>
#include <QStringList>
#include <QVector>

namespace typegame {

struct JsonConfigReadResult
{
	QJsonObject object;
	QStringList errors;

	bool ok() const;
};

class JsonConfig
{
public:
	JsonConfig() = delete;

	static JsonConfigReadResult readObjectFile(const QString &filePath);
	static bool writeObjectFile(const QString &filePath, const QJsonObject &object, QStringList *pErrors);

	static QString filterLetters(const QString &letters);
	static int readInt(const QJsonObject &object, const QStringList &keys, int defaultValue);
	static bool readBool(const QJsonObject &object, const QStringList &keys, bool defaultValue);
	static double readDouble(const QJsonObject &object, const QStringList &keys, double defaultValue);
	static QString readString(const QJsonObject &object, const QStringList &keys, const QString &defaultValue);
	static QVector<double> readDoubleArray(const QJsonObject &object, const QString &key);
};

} // namespace typegame

#endif // __TYPEGAME_JSON_CONFIG_H__
