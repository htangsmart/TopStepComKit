// 配置表单按已集成的 AIKit 服务编译。当前设备由 ComKit 提供。
#ifndef TSAIBudsIntegrationAvailability_h
#define TSAIBudsIntegrationAvailability_h

#if __has_include(<TopStepAIKit/TSAIBudsManager.h>) && \
    __has_include(<TopStepAIKit/TSAIWoQiConfiguration.h>)
#define TS_BUDS_AI_INTEGRATION_AVAILABLE 1
#else
#define TS_BUDS_AI_INTEGRATION_AVAILABLE 0
#endif

// 安装岩界模块时可处理上报 XKSmart 的设备。
#define TS_YANJIE_AI_AVAILABLE __has_include(<TopStepAIKit/TSAIYanJieConfiguration.h>)

#endif
