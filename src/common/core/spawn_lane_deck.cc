#include "common/core/spawn_lane_deck.h"

#include <QtGlobal>

namespace typegame {
namespace {

constexpr int gs_minimumLaneCount = 1;
constexpr int gs_maximumLaneCount = 26;
constexpr int gs_minimumCandidateCount = 1;

QVector<SpawnLaneRange> NormalizedRanges(const QVector<SpawnLaneRange> &ranges)
{
	QVector<SpawnLaneRange> normalizedRanges;
	normalizedRanges.reserve(ranges.size());
	for (const SpawnLaneRange &range : ranges)
	{
		if (range.minimumX <= range.maximumX)
		{
			normalizedRanges.append(range);
		}
	}

	return normalizedRanges;
}

qint64 TotalPositions(const QVector<SpawnLaneRange> &ranges)
{
	qint64 totalPositions = 0;
	for (const SpawnLaneRange &range : ranges)
	{
		totalPositions += static_cast<qint64>(range.maximumX) - static_cast<qint64>(range.minimumX) + 1;
	}

	return totalPositions;
}

} // namespace

SpawnLaneDeck::SpawnLaneDeck(int laneCount, int candidateCount)
	: m_lanes()
	, m_laneCount(qBound(gs_minimumLaneCount, laneCount, gs_maximumLaneCount))
	, m_candidateCount(qBound(gs_minimumCandidateCount, candidateCount, m_laneCount))
{
	reset();
}

void SpawnLaneDeck::reset()
{
	m_lanes.clear();
	for (int lane = 0; lane < m_laneCount; ++lane)
	{
		m_lanes.append(lane);
	}
}

void SpawnLaneDeck::setLaneCount(int laneCount)
{
	const int normalizedLaneCount = qBound(gs_minimumLaneCount, laneCount, gs_maximumLaneCount);
	if (m_laneCount == normalizedLaneCount)
	{
		return;
	}

	m_laneCount = normalizedLaneCount;
	m_candidateCount = qBound(gs_minimumCandidateCount, m_candidateCount, m_laneCount);
	reset();
}

int SpawnLaneDeck::laneCount() const
{
	return m_laneCount;
}

int SpawnLaneDeck::candidateCount() const
{
	return m_candidateCount;
}

int SpawnLaneDeck::nextPosition(int minimumX, int maximumX, quint32 laneRandomValue, quint32 offsetRandomValue)
{
	SpawnLaneRange range;
	range.minimumX = minimumX;
	range.maximumX = maximumX;
	return nextPosition(QVector<SpawnLaneRange>() << range, laneRandomValue, offsetRandomValue);
}

int SpawnLaneDeck::nextPosition(const QVector<SpawnLaneRange> &ranges, quint32 laneRandomValue,
	quint32 offsetRandomValue)
{
	const QVector<SpawnLaneRange> normalizedRanges = NormalizedRanges(ranges);
	const qint64 totalPositions = TotalPositions(normalizedRanges);
	if (totalPositions <= 0)
	{
		return 0;
	}

	const int lane = takeNextLane(laneRandomValue);
	const int effectiveLaneCount = qMax(1, qMin(m_laneCount, static_cast<int>(totalPositions)));
	const int normalizedLane = lane % effectiveLaneCount;
	const qint64 laneStart = totalPositions * static_cast<qint64>(normalizedLane) / effectiveLaneCount;
	qint64 laneEndExclusive = totalPositions * static_cast<qint64>(normalizedLane + 1) / effectiveLaneCount;
	if (laneEndExclusive <= laneStart)
	{
		laneEndExclusive = laneStart + 1;
	}
	laneEndExclusive = qMin(laneEndExclusive, totalPositions);

	const qint64 laneWidth = qMax<qint64>(1, laneEndExclusive - laneStart);
	const qint64 flatIndex = laneStart + static_cast<qint64>(offsetRandomValue % static_cast<quint32>(laneWidth));
	return positionAtFlatIndex(normalizedRanges, flatIndex);
}

int SpawnLaneDeck::takeNextLane(quint32 randomValue)
{
	if (m_lanes.isEmpty())
	{
		reset();
	}

	const int candidateSize = qBound(1, m_candidateCount, m_lanes.size());
	const int selectedIndex = static_cast<int>(randomValue % static_cast<quint32>(candidateSize));
	const int lane = m_lanes.takeAt(selectedIndex);
	m_lanes.append(lane);
	return lane;
}

int SpawnLaneDeck::positionAtFlatIndex(const QVector<SpawnLaneRange> &ranges, qint64 flatIndex) const
{
	qint64 remainingIndex = qMax<qint64>(0, flatIndex);
	for (const SpawnLaneRange &range : ranges)
	{
		const qint64 rangeWidth = static_cast<qint64>(range.maximumX) - static_cast<qint64>(range.minimumX) + 1;
		if (remainingIndex < rangeWidth)
		{
			return range.minimumX + static_cast<int>(remainingIndex);
		}
		remainingIndex -= rangeWidth;
	}

	return ranges.isEmpty() ? 0 : ranges.last().maximumX;
}

} // namespace typegame
