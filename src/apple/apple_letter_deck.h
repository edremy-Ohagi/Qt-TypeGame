/* -------------------------------------------------------------------------
//    文件名      ：    apple_letter_deck.h
//    创建者      ：    Codex
//    创建时间    ：    2026-05-03
//    功能描述    ：    Fair Apple letter rotation deck
//    版权信息    ：    Copyright (c) 2026
// -------------------------------------------------------------------------*/

#ifndef __TYPEGAME_APPLE_LETTER_DECK_H__
#define __TYPEGAME_APPLE_LETTER_DECK_H__

#include <QChar>
#include <QVector>
#include <QtGlobal>

namespace typegame {

class AppleLetterDeck
{
public:
	AppleLetterDeck();

	void reset();
	const QVector<QChar> &letters() const;
	QChar takeNext(const QVector<QChar> &availableLetters, quint32 randomValue);

private:
	QVector<int> candidateIndexes(const QVector<QChar> &availableLetters) const;

	QVector<QChar> m_letters;
};

} // namespace typegame

#endif // __TYPEGAME_APPLE_LETTER_DECK_H__
