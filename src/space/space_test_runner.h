/* -------------------------------------------------------------------------
//    文件名      ：    space_test_runner.h
//    创建者      ：    edremy <1104615494@qq.com>
//    创建时间    ：    2026-05-05
//    功能描述    ：    太空大战命令行确定性测试运行器
// -------------------------------------------------------------------------*/

#ifndef __TYPEGAME_SPACE_TEST_RUNNER_H__
#define __TYPEGAME_SPACE_TEST_RUNNER_H__

#include <QString>

namespace typegame {

class SpaceTestRunner
{
public:
	SpaceTestRunner() = default;
	~SpaceTestRunner() = default;

	SpaceTestRunner(const SpaceTestRunner &other) = delete;
	SpaceTestRunner &operator=(const SpaceTestRunner &other) = delete;

	int run(const QString &inputFilePath, const QString &outputFilePath) const;
};

} // namespace typegame

#endif // __TYPEGAME_SPACE_TEST_RUNNER_H__
