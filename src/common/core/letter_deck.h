/* -------------------------------------------------------------------------
//    文件名      ：    letter_deck.h
//    创建者      ：    edremy <1104615494@qq.com>
//    创建时间    ：    2026-05-04
//    功能描述    ：    游戏通用字母公平轮转牌堆
// -------------------------------------------------------------------------*/

#ifndef __TYPEGAME_LETTER_DECK_H__
#define __TYPEGAME_LETTER_DECK_H__

#include <QChar>
#include <QVector>
#include <QtGlobal>

namespace typegame {

class LetterDeck
{
public:
	LetterDeck();

	void reset();
	const QVector<QChar> &letters() const;
	QChar takeNext(const QVector<QChar> &availableLetters, quint32 randomValue);

private:
	QVector<int> candidateIndexes(const QVector<QChar> &availableLetters) const;

	QVector<QChar> m_letters;
};

} // namespace typegame

#endif // __TYPEGAME_LETTER_DECK_H__
