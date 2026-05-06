/* -------------------------------------------------------------------------
//    文件名      ：    random_source.h
//    创建者      ：    edremy <1104615494@qq.com>
//    创建时间    ：    2026-05-06
//    功能描述    ：    共享随机数入口工具
// -------------------------------------------------------------------------*/

#ifndef __TYPEGAME_RANDOM_SOURCE_H__
#define __TYPEGAME_RANDOM_SOURCE_H__

#include <QtGlobal>

namespace typegame {

class RandomSource
{
public:
	RandomSource() = delete;

	static quint32 generate();
	static int boundedInt(int exclusiveUpper);
	static int boundedInt(int minimumInclusive, int maximumExclusive);
};

} // namespace typegame

#endif // __TYPEGAME_RANDOM_SOURCE_H__
