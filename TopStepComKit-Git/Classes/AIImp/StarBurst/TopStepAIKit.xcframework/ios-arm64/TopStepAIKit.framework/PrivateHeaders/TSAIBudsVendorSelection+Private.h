#pragma once

// 显式选择厂商后只按构建选项编译，避免宿主的其他依赖让未选厂商的头文件可见。
// 旧工程未传任何选项时，沿用原有的头文件探测。
#if !defined(TS_AIBUDS_ENABLE_STARBURST) && !defined(TS_AIBUDS_ENABLE_MLTCLOUD)
#if __has_include(<AIBudsStarBurst/AIBudsStarBurst-Swift.h>)
#define TS_AIBUDS_ENABLE_STARBURST 1
#endif
#if __has_include(<AIBudsMagicHelper/AIBudsMagicHelper-Swift.h>)
#define TS_AIBUDS_ENABLE_MLTCLOUD 1
#endif
#endif

#ifndef TS_AIBUDS_ENABLE_STARBURST
#define TS_AIBUDS_ENABLE_STARBURST 0
#endif
#ifndef TS_AIBUDS_ENABLE_MLTCLOUD
#define TS_AIBUDS_ENABLE_MLTCLOUD 0
#endif
