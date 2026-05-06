/* -------------------------------------------------------------------------
//    文件名      ：    json_test_io.h
//    创建者      ：    edremy <1104615494@qq.com>
//    创建时间    ：    2026-05-06
//    功能描述    ：    命令行测试 JSON 文件读写与结果聚合工具
// -------------------------------------------------------------------------*/

#ifndef __TYPEGAME_JSON_TEST_IO_H__
#define __TYPEGAME_JSON_TEST_IO_H__

#include <QChar>
#include <QJsonArray>
#include <QJsonObject>
#include <QString>
#include <QStringList>
#include <QVector>

class QTextStream;

namespace typegame {

struct TestRoundJsonSummary
{
	int passedCount = 0;
	QJsonArray roundArray;
	QJsonArray errors;
};

class JsonTestIo
{
public:
	JsonTestIo() = delete;

	static bool readObjectFile(const QString &filePath, QJsonObject *pObject, QStringList *pErrors);
	static bool writeObjectFile(const QString &filePath, const QJsonObject &object, QStringList *pErrors);
	static bool writeObjectFileAndReport(const QString &filePath, const QJsonObject &object, QTextStream *pOut);
	static void appendErrors(const QStringList &errors, QJsonArray *pArray);
	static QChar nextConfiguredLetter(const QString &letters, int *pLetterIndex,
		const QVector<QChar> &availableLetters);
};

template <typename RoundType, typename RoundToJsonFunction>
TestRoundJsonSummary BuildTestRoundJsonSummary(const QVector<RoundType> &rounds,
	RoundToJsonFunction roundToJson, const QStringList &topLevelErrors)
{
	TestRoundJsonSummary summary;
	for (const RoundType &round : rounds)
	{
		if (round.passed)
		{
			++summary.passedCount;
		}
		JsonTestIo::appendErrors(round.errors, &summary.errors);
		summary.roundArray.append(roundToJson(round));
	}

	JsonTestIo::appendErrors(topLevelErrors, &summary.errors);
	return summary;
}

template <typename ModeType, typename RoundType>
QString BuildModeStatsString(ModeType mode, const QVector<RoundType> &rounds)
{
	int passedCount = 0;
	int totalCount = 0;
	for (const RoundType &round : rounds)
	{
		if (round.mode == mode)
		{
			++totalCount;
			if (round.passed)
			{
				++passedCount;
			}
		}
	}

	return QStringLiteral("%1/%2").arg(passedCount).arg(totalCount);
}

} // namespace typegame

#endif // __TYPEGAME_JSON_TEST_IO_H__
