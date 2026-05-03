#include "apple/apple_letter_deck.h"

namespace typegame {
namespace {

const int gs_letterCandidateCount = 5;

} // namespace

AppleLetterDeck::AppleLetterDeck()
	: m_letters()
{
	reset();
}

void AppleLetterDeck::reset()
{
	m_letters.clear();
	for (ushort code = 'A'; code <= 'Z'; ++code)
	{
		m_letters.append(QChar(code));
	}
}

const QVector<QChar> &AppleLetterDeck::letters() const
{
	return m_letters;
}

QChar AppleLetterDeck::takeNext(const QVector<QChar> &availableLetters, quint32 randomValue)
{
	if (m_letters.isEmpty())
	{
		reset();
	}

	const QVector<int> indexes = candidateIndexes(availableLetters);
	if (indexes.isEmpty())
	{
		return QChar();
	}

	const int selectedIndex = indexes.at(static_cast<int>(randomValue % static_cast<quint32>(indexes.size())));
	const QChar letter = m_letters.takeAt(selectedIndex);
	m_letters.append(letter);
	return letter;
}

QVector<int> AppleLetterDeck::candidateIndexes(const QVector<QChar> &availableLetters) const
{
	QVector<int> indexes;
	for (int index = 0; index < m_letters.size() && indexes.size() < gs_letterCandidateCount; ++index)
	{
		if (availableLetters.contains(m_letters.at(index)))
		{
			indexes.append(index);
		}
	}

	if (!indexes.isEmpty())
	{
		return indexes;
	}

	for (int index = 0; index < m_letters.size(); ++index)
	{
		if (availableLetters.contains(m_letters.at(index)))
		{
			indexes.append(index);
		}
	}

	return indexes;
}

} // namespace typegame
