#include "common/core/game_lifecycle.h"

namespace typegame {

GameLifecycle::GameLifecycle(GameLifecycleState resetState)
	: m_state(resetState)
	, m_resetState(resetState)
{
}

GameLifecycleState GameLifecycle::state() const
{
	return m_state;
}

GameLifecycleState GameLifecycle::resetState() const
{
	return m_resetState;
}

void GameLifecycle::setResetState(GameLifecycleState resetState)
{
	m_resetState = resetState;
}

void GameLifecycle::reset()
{
	m_state = m_resetState;
}

bool GameLifecycle::start()
{
	if (m_state == GameLifecycleState::Initial || m_state == GameLifecycleState::Idle
		|| m_state == GameLifecycleState::End)
	{
		m_state = GameLifecycleState::Playing;
		return true;
	}

	return false;
}

bool GameLifecycle::pause()
{
	if (m_state == GameLifecycleState::Playing)
	{
		m_state = GameLifecycleState::Paused;
		return true;
	}

	return false;
}

bool GameLifecycle::resume()
{
	if (m_state == GameLifecycleState::Paused)
	{
		m_state = GameLifecycleState::Playing;
		return true;
	}

	return false;
}

void GameLifecycle::end()
{
	m_state = GameLifecycleState::End;
}

bool GameLifecycle::isActiveRound() const
{
	return m_state == GameLifecycleState::Playing || m_state == GameLifecycleState::Paused;
}

} // namespace typegame
