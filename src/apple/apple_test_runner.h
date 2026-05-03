/* -------------------------------------------------------------------------
//    文件名      ：    apple_test_runner.h
//    创建者      ：    edremy <1104615494@qq.com>
//    创建时间    ：    2026-05-03
//    功能描述    ：    拯救苹果游戏命令行确定性测试运行器
// -------------------------------------------------------------------------*/

#ifndef __TYPEGAME_APPLE_TEST_RUNNER_H__
#define __TYPEGAME_APPLE_TEST_RUNNER_H__

#include <QString>

namespace typegame {

class AppleTestRunner
{
public:
	AppleTestRunner() = default;
	~AppleTestRunner() = default;

	AppleTestRunner(const AppleTestRunner &other) = delete;
	AppleTestRunner &operator=(const AppleTestRunner &other) = delete;

	int run(const QString &inputFilePath, const QString &outputFilePath) const;
};

} // namespace typegame

#endif // __TYPEGAME_APPLE_TEST_RUNNER_H__
