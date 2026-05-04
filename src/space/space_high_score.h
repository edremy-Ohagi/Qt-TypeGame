/* -------------------------------------------------------------------------
//    文件名      ：    space_high_score.h
//    创建者      ：    edremy <1104615494@qq.com>
//    创建时间    ：    2026-05-04
//    功能描述    ：    太空大战高分榜记录与持久化
// -------------------------------------------------------------------------*/

#ifndef __TYPEGAME_SPACE_HIGH_SCORE_H__
#define __TYPEGAME_SPACE_HIGH_SCORE_H__

#include <QString>
#include <QVector>

namespace typegame {

struct SpaceHighScoreEntry
{
	QString name;
	int score = 0;
};

class SpaceHighScoreBoard
{
public:
	SpaceHighScoreBoard();
	explicit SpaceHighScoreBoard(const QString &storageFilePath);

	static int maximumEntryCount();

	QString storageFilePath() const;
	const QVector<SpaceHighScoreEntry> &entries() const;
	void clear();
	bool load();
	bool save() const;
	bool canRecord(int score) const;
	bool addEntry(const QString &name, int score);

private:
	static QString defaultStorageFilePath();
	static QString normalizedName(const QString &name);
	void sortAndTrim();

	QString m_storageFilePath;
	QVector<SpaceHighScoreEntry> m_entries;
};

} // namespace typegame

#endif // __TYPEGAME_SPACE_HIGH_SCORE_H__
