/* -------------------------------------------------------------------------
//    文件名      ：    game_lifecycle.h
//    创建者      ：    edremy <1104615494@qq.com>
//    创建时间    ：    2026-05-06
//    功能描述    ：    游戏生命周期状态机通用抽象
// -------------------------------------------------------------------------*/

#ifndef __TYPEGAME_GAME_LIFECYCLE_H__
#define __TYPEGAME_GAME_LIFECYCLE_H__

namespace typegame {

enum class GameLifecycleState
{
	Initial,
	Idle,
	Playing,
	Paused,
	End
};

class GameLifecycle
{
public:
	explicit GameLifecycle(GameLifecycleState resetState = GameLifecycleState::Initial);

	GameLifecycleState state() const;
	GameLifecycleState resetState() const;
	void setResetState(GameLifecycleState resetState);

	void reset();
	bool start();
	bool pause();
	bool resume();
	void end();
	bool isActiveRound() const;

private:
	GameLifecycleState m_state;
	GameLifecycleState m_resetState;
};

} // namespace typegame

#endif // __TYPEGAME_GAME_LIFECYCLE_H__
