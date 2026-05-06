#include "common/core/random_source.h"

#include <QRandomGenerator>

namespace typegame {

quint32 RandomSource::generate()
{
	return QRandomGenerator::global()->generate();
}

int RandomSource::boundedInt(int exclusiveUpper)
{
	if (exclusiveUpper <= 0)
	{
		return 0;
	}

	return QRandomGenerator::global()->bounded(exclusiveUpper);
}

int RandomSource::boundedInt(int minimumInclusive, int maximumExclusive)
{
	if (maximumExclusive <= minimumInclusive)
	{
		return minimumInclusive;
	}

	return QRandomGenerator::global()->bounded(minimumInclusive, maximumExclusive);
}

} // namespace typegame
