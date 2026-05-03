#include "apple/apple_model.h"

#include <QtGlobal>

namespace typegame {
namespace {

const double gs_failureHeightRatio = 0.70;

} // namespace

AppleSettings AppleSettings::defaults()
{
	return AppleSettings();
}

void AppleSettings::normalize()
{
	level = qBound(1, level, 10);
	maxVisibleApples = qBound(1, maxVisibleApples, 5);
	targetSuccessCount = qMax(1, targetSuccessCount);
	failureLimit = qMax(1, failureLimit);
}

AppleModel::AppleModel()
	: AppleModel(AppleSettings::defaults())
{
}

AppleModel::AppleModel(const AppleSettings &settings)
	: m_settings(settings)
	, m_state(AppleGameState::Idle)
	, m_apples()
	, m_successCount(0)
	, m_failureCount(0)
	, m_nextAppleId(1)
{
	m_settings.normalize();
}

void AppleModel::setSettings(const AppleSettings &settings)
{
	m_settings = settings;
	m_settings.normalize();
}

const AppleSettings &AppleModel::settings() const
{
	return m_settings;
}

void AppleModel::reset()
{
	m_state = AppleGameState::Idle;
	m_apples.clear();
	m_successCount = 0;
	m_failureCount = 0;
	m_nextAppleId = 1;
}

void AppleModel::start()
{
	if (m_state == AppleGameState::Idle || m_state == AppleGameState::End)
	{
		m_state = AppleGameState::Playing;
	}
}

void AppleModel::pause()
{
	if (m_state == AppleGameState::Playing)
	{
		m_state = AppleGameState::Paused;
	}
}

void AppleModel::resume()
{
	if (m_state == AppleGameState::Paused)
	{
		m_state = AppleGameState::Playing;
	}
}

void AppleModel::end()
{
	m_state = AppleGameState::End;
	m_apples.clear();
}

AppleGameState AppleModel::state() const
{
	return m_state;
}

const QVector<AppleEntity> &AppleModel::apples() const
{
	return m_apples;
}

int AppleModel::successCount() const
{
	return m_successCount;
}

int AppleModel::failureCount() const
{
	return m_failureCount;
}

double AppleModel::accuracy() const
{
	const int totalCount = m_successCount + m_failureCount;
	if (totalCount <= 0)
	{
		return 0.0;
	}

	return (static_cast<double>(m_successCount) / static_cast<double>(totalCount)) * 100.0;
}

double AppleModel::failureThreshold(int sceneHeight) const
{
	return static_cast<double>(qMax(0, sceneHeight)) * gs_failureHeightRatio;
}

bool AppleModel::canSpawn() const
{
	return m_state == AppleGameState::Playing
		&& m_apples.size() < m_settings.maxVisibleApples
		&& !availableLetters().isEmpty();
}

QVector<QChar> AppleModel::availableLetters() const
{
	QVector<QChar> letters;
	for (ushort code = 'A'; code <= 'Z'; ++code)
	{
		const QChar letter(code);
		if (!hasActiveLetter(letter))
		{
			letters.append(letter);
		}
	}

	return letters;
}

bool AppleModel::spawnApple(double x, double y, double speed, QChar letter)
{
	if (!canSpawn())
	{
		return false;
	}

	const QChar normalizedLetter = letter.toUpper();
	if (!normalizedLetter.isLetter() || hasActiveLetter(normalizedLetter))
	{
		return false;
	}

	AppleEntity apple;
	apple.id = m_nextAppleId++;
	apple.x = x;
	apple.y = y;
	apple.speed = qMax(1.0, speed);
	apple.letter = normalizedLetter;
	m_apples.append(apple);
	return true;
}

bool AppleModel::matchLetter(QChar letter)
{
	if (m_state != AppleGameState::Playing)
	{
		return false;
	}

	const QChar normalizedLetter = letter.toUpper();
	for (int index = 0; index < m_apples.size(); ++index)
	{
		if (m_apples.at(index).letter == normalizedLetter)
		{
			m_apples.remove(index);
			++m_successCount;
			if (m_successCount >= m_settings.targetSuccessCount)
			{
				end();
			}
			return true;
		}
	}

	return false;
}

bool AppleModel::advance(double elapsedSeconds, int sceneHeight)
{
	if (m_state != AppleGameState::Playing)
	{
		return false;
	}

	const double safeElapsedSeconds = qMax(0.0, elapsedSeconds);
	const double thresholdY = failureThreshold(sceneHeight);
	QVector<AppleEntity> remainingApples;
	remainingApples.reserve(m_apples.size());

	bool changed = false;
	for (const AppleEntity &apple : m_apples)
	{
		AppleEntity movedApple = apple;
		movedApple.y += movedApple.speed * safeElapsedSeconds;
		if (movedApple.y >= thresholdY)
		{
			++m_failureCount;
			changed = true;
		}
		else
		{
			remainingApples.append(movedApple);
			changed = changed || movedApple.y != apple.y;
		}
	}

	m_apples = remainingApples;
	if (m_failureCount >= m_settings.failureLimit)
	{
		end();
		changed = true;
	}

	return changed;
}

bool AppleModel::hasActiveLetter(QChar letter) const
{
	const QChar normalizedLetter = letter.toUpper();
	for (const AppleEntity &apple : m_apples)
	{
		if (apple.letter == normalizedLetter)
		{
			return true;
		}
	}

	return false;
}

} // namespace typegame
