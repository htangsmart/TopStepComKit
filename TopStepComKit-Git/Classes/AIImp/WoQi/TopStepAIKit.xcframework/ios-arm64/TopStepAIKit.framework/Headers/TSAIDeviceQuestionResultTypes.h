#import <Foundation/Foundation.h>

/**
 * @brief Recognition result for a device question.
 * @chinese 设备提问的语音识别结果类型。
 */
typedef NS_ENUM(NSInteger, TSAIDeviceQuestionASRResultType) {
    /// @brief Unknown result. @chinese 未知结果。
    TSAIDeviceQuestionASRResultTypeUnknown = -1,
    /// @brief Recognition succeeded. @chinese 识别成功。
    TSAIDeviceQuestionASRResultTypeSuccess = 0,
    /// @brief Service error. @chinese 服务自定义错误。
    TSAIDeviceQuestionASRResultTypeCustomError = 1,
    /// @brief Network unavailable. @chinese 网络不可用。
    TSAIDeviceQuestionASRResultTypeNetworkUnavailable = 2,
};

/**
 * @brief Answer result for a device question.
 * @chinese 设备提问的回答结果类型。
 */
typedef NS_ENUM(NSInteger, TSAIDeviceQuestionAnswerResultType) {
    /// @brief Service error. @chinese 服务自定义错误。
    TSAIDeviceQuestionAnswerResultTypeCustomError = 0,
    /// @brief Answer available. @chinese 有效回答。
    TSAIDeviceQuestionAnswerResultTypeAnswer = 1,
    /// @brief Network unavailable. @chinese 网络不可用。
    TSAIDeviceQuestionAnswerResultTypeNetworkUnavailable = 2,
    /// @brief Unclassified error. @chinese 未分类错误。
    TSAIDeviceQuestionAnswerResultTypeUnknownError = 3,
};
