/* -------------------------------------------------------------------------
//    文件名      ：    weighted_deck.h
//    创建者      ：    edremy <1104615494@qq.com>
//    创建时间    ：    2026-05-06
//    功能描述    ：    通用带权公平轮转牌堆
// -------------------------------------------------------------------------*/

#ifndef __TYPEGAME_WEIGHTED_DECK_H__
#define __TYPEGAME_WEIGHTED_DECK_H__

#include <QVector>
#include <QtGlobal>

namespace typegame {

template <typename T>
class WeightedDeck
{
public:
	explicit WeightedDeck(int candidateCount = 3)
		: m_items()
		, m_candidateCount(qMax(1, candidateCount))
	{
	}

	void reset(const QVector<T> &items)
	{
		m_items = items;
	}

	bool isEmpty() const
	{
		return m_items.isEmpty();
	}

	int size() const
	{
		return m_items.size();
	}

	const QVector<T> &items() const
	{
		return m_items;
	}

	T takeNext(const T &fallbackValue, quint32 randomValue)
	{
		if (m_items.isEmpty())
		{
			return fallbackValue;
		}

		const int candidateSize = qBound(1, m_candidateCount, m_items.size());
		const int selectedIndex = static_cast<int>(randomValue % static_cast<quint32>(candidateSize));
		const T value = m_items.takeAt(selectedIndex);
		m_items.append(value);
		return value;
	}

private:
	QVector<T> m_items;
	int m_candidateCount;
};

} // namespace typegame

#endif // __TYPEGAME_WEIGHTED_DECK_H__
