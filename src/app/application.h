/* -------------------------------------------------------------------------
//    文件名      ：    application.h
//    创建者      ：    edremy <1104615494@qq.com>
//    创建时间    ：    2026-05-03
//    功能描述    ：    typegame 应用程序启动入口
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
