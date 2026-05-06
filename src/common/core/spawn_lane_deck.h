/* -------------------------------------------------------------------------
//    文件名      ：    spawn_lane_deck.h
//    创建者      ：    edremy <1104615494@qq.com>
//    创建时间    ：    2026-05-06
//    功能描述    ：    公平轮转出生位置分区牌堆
// -------------------------------------------------------------------------*/

#ifndef __TYPEGAME_SPAWN_LANE_DECK_H__
#define __TYPEGAME_SPAWN_LANE_DECK_H__

#include <QVector>
#include <QtGlobal>

namespace typegame {

struct SpawnLaneRange
{
	int minimumX = 0;
	int maximumX = 0;
};

class SpawnLaneDeck
{
public:
	explicit SpawnLaneDeck(int laneCount = 7, int candidateCount = 3);

	void reset();
	void setLaneCount(int laneCount);
	int laneCount() const;
	int candidateCount() const;

	int nextPosition(int minimumX, int maximumX, quint32 laneRandomValue, quint32 offsetRandomValue);
	int nextPosition(const QVector<SpawnLaneRange> &ranges, quint32 laneRandomValue, quint32 offsetRandomValue);

private:
	int takeNextLane(quint32 randomValue);
	int positionAtFlatIndex(const QVector<SpawnLaneRange> &ranges, qint64 flatIndex) const;

	QVector<int> m_lanes;
	int m_laneCount;
	int m_candidateCount;
};

} // namespace typegame

#endif // __TYPEGAME_SPAWN_LANE_DECK_H__
