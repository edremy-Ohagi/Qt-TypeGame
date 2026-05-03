/* -------------------------------------------------------------------------
//    文件名      ：    application.h
//    创建者      ：    Codex
//    创建时间    ：    2026-05-03
//    功能描述    ：    TypeGame application bootstrap
//    版权信息    ：    Copyright (c) 2026
// -------------------------------------------------------------------------*/

#ifndef __TYPEGAME_APPLICATION_H__
#define __TYPEGAME_APPLICATION_H__

namespace typegame {

class Application
{
public:
	Application() = default;
	~Application() = default;

	Application(const Application &other) = delete;
	Application &operator=(const Application &other) = delete;

	int run(int argc, char *argv[]);
};

} // namespace typegame

#endif // __TYPEGAME_APPLICATION_H__
