#include "apple/apple_model.h"

#include <QtGlobal>

namespace typegame {
namespace {

constexpr double gs_failureHeightRatio = 0.70;
constexpr double gs_breakAnimationSeconds = 0.70;

bool IsGameLetter(QChar letter)
{
	const ushort code = letter.toUpper().unicode();
	return code >= 'A' && code <= 'Z';
}

AppleGameState AppleStateFromLifecycle(GameLifecycleState state)
{
	switch (state)
	{
	case GameLifecycleState::Initial:
	case GameLifecycleState::Idle:
		return AppleGameState::Idle;
	case GameLifecycleState::Playing:
		return AppleGameState::Playing;
	case GameLifecycleState::Paused:
		return AppleGameState::Paused;
	case GameLifecycleState::End:
		return AppleGameState::End;
	}

	return AppleGameState::Idle;
}

} // namespace

AppleSettings AppleSettings::defaults()
{
	return AppleSettings();
}

void AppleSettings::normalize()
{
	level = qBound(1, level, 10);
	maxVisibleApples = qBound(1, maxVisibleApples, 5);
	targetSuccessCount = qBound(10, targetSuccessCount, 1000);
	failureLimit = qBound(5, failureLimit, 50);
}

bool AppleSettings::operator==(const AppleSettings &other) const
{
	return level == other.level
		&& maxVisibleApples == other.maxVisibleApples
		&& targetSuccessCount == other.targetSuccessCount
		&& failureLimit == other.failureLimit
		&& soundEnabled == other.soundEnabled;
}

bool AppleSettings::operator!=(const AppleSettings &other) const
{
	return !(*this == other);
}

AppleModel::AppleModel()
	: AppleModel(AppleSettings::defaults())
{
}

AppleModel::AppleModel(const AppleSettings &settings)
	: m_settings(settings)
	, m_lifecycle(GameLifecycleState::Idle)
	, m_apples()
	, m_successCount(0)
	, m_failureCount(0)
	, m_totalInputCount(0)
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
	m_lifecycle.reset();
	m_apples.clear();
	m_successCount = 0;
	m_failureCount = 0;
	m_totalInputCount = 0;
	m_nextAppleId = 1;
}

void AppleModel::start()
{
	m_lifecycle.start();
}

void AppleModel::pause()
{
	m_lifecycle.pause();
}

void AppleModel::resume()
{
	m_lifecycle.resume();
}

void AppleModel::end()
{
	m_lifecycle.end();
	m_apples.clear();
}

AppleGameState AppleModel::state() const
{
	return AppleStateFromLifecycle(m_lifecycle.state());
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

int AppleModel::totalInputCount() const
{
	return m_totalInputCount;
}

double AppleModel::accuracy() const
{
	if (m_totalInputCount <= 0)
	{
		return 0.0;
	}

	return (static_cast<double>(m_successCount) / static_cast<double>(m_totalInputCount)) * 100.0;
}

double AppleModel::failureThreshold(int sceneHeight) const
{
	return static_cast<double>(qMax(0, sceneHeight)) * gs_failureHeightRatio;
}

bool AppleModel::canSpawn() const
{
	return state() == AppleGameState::Playing
		&& m_failureCount < m_settings.failureLimit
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
	if (!IsGameLetter(normalizedLetter) || hasActiveLetter(normalizedLetter))
	{
		return false;
	}

	AppleEntity apple;
	apple.id = m_nextAppleId++;
	apple.x = x;
	apple.y = y;
	apple.speed = qMax(1.0, speed);
	apple.breakElapsedSeconds = 0.0;
	apple.letter = normalizedLetter;
	apple.state = AppleEntityState::Falling;
	m_apples.append(apple);
	return true;
}

bool AppleModel::matchLetter(QChar letter)
{
	if (state() != AppleGameState::Playing || m_failureCount >= m_settings.failureLimit)
	{
		return false;
	}

	const QChar normalizedLetter = letter.toUpper();
	if (!IsGameLetter(normalizedLetter))
	{
		return false;
	}

	++m_totalInputCount;
	for (int index = 0; index < m_apples.size(); ++index)
	{
		if (m_apples.at(index).state == AppleEntityState::Falling && m_apples.at(index).letter == normalizedLetter)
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
	if (state() != AppleGameState::Playing)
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
		if (movedApple.state == AppleEntityState::Breaking)
		{
			movedApple.breakElapsedSeconds += safeElapsedSeconds;
			if (movedApple.breakElapsedSeconds < gs_breakAnimationSeconds)
			{
				remainingApples.append(movedApple);
			}
			changed = true;
			continue;
		}

		if (m_failureCount >= m_settings.failureLimit)
		{
			remainingApples.append(movedApple);
			continue;
		}

		movedApple.y += movedApple.speed * safeElapsedSeconds;
		if (movedApple.y >= thresholdY)
		{
			movedApple.y = thresholdY;
			movedApple.speed = 0.0;
			movedApple.breakElapsedSeconds = 0.0;
			movedApple.state = AppleEntityState::Breaking;
			++m_failureCount;
			changed = true;
			remainingApples.append(movedApple);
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
		bool hasBreakingApple = false;
		for (const AppleEntity &apple : m_apples)
		{
			if (apple.state == AppleEntityState::Breaking)
			{
				hasBreakingApple = true;
				break;
			}
		}

		if (!hasBreakingApple)
		{
			end();
			changed = true;
		}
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
