//  TSFileOTATheme.h

#import "TSRootVC.h"

/// @brief Build an opaque sRGB color. @chinese 将十六进制色值转为不透明颜色。
/// @param rgb RGB value / RGB 色值 @return Color / 颜色
static inline UIColor *TSOTAColor(NSUInteger rgb) {
    return [UIColor colorWithRed:((rgb >> 16) & 255) / 255.0
                          green:((rgb >> 8) & 255) / 255.0
                           blue:(rgb & 255) / 255.0 alpha:1];
}

/// @brief Accent color. @chinese 深海青主题配色。 @return Adaptive color / 自适应颜色
static inline UIColor *TSOTAAccentColor(void) {
    return TSAdaptiveColor(TSOTAColor(0x006b70), TSOTAColor(0x5de1ce));
}

/// @brief OnAccent color. @chinese 深海青主题配色。 @return Adaptive color / 自适应颜色
static inline UIColor *TSOTAOnAccentColor(void) {
    return TSAdaptiveColor(TSOTAColor(0xffffff), TSOTAColor(0x062c2e));
}

/// @brief Ink color. @chinese 深海青主题配色。 @return Adaptive color / 自适应颜色
static inline UIColor *TSOTAInkColor(void) {
    return TSAdaptiveColor(TSOTAColor(0x112f35), TSOTAColor(0xecfafa));
}

/// @brief Secondary color. @chinese 深海青主题配色。 @return Adaptive color / 自适应颜色
static inline UIColor *TSOTASecondaryColor(void) {
    return TSAdaptiveColor(TSOTAColor(0x536b71), TSOTAColor(0xa3bcc1));
}

/// @brief Line color. @chinese 深海青主题配色。 @return Adaptive color / 自适应颜色
static inline UIColor *TSOTALineColor(void) {
    return TSAdaptiveColor(TSOTAColor(0xd9e7e7), TSOTAColor(0x29454b));
}

/// @brief Success color. @chinese 深海青主题配色。 @return Adaptive color / 自适应颜色
static inline UIColor *TSOTASuccessColor(void) {
    return TSAdaptiveColor(TSOTAColor(0x177448), TSOTAColor(0x70dfa0));
}

/// @brief Danger color. @chinese 深海青主题配色。 @return Adaptive color / 自适应颜色
static inline UIColor *TSOTADangerColor(void) {
    return TSAdaptiveColor(TSOTAColor(0xb13c40), TSOTAColor(0xff918e));
}

/// @brief Warning color. @chinese 深海青主题配色。 @return Adaptive color / 自适应颜色
static inline UIColor *TSOTAWarningColor(void) {
    return TSAdaptiveColor(TSOTAColor(0x97560d), TSOTAColor(0xffc071));
}

/// @brief Card color. @chinese 深海青主题配色。 @return Adaptive color / 自适应颜色
static inline UIColor *TSOTACardColor(void) {
    return TSAdaptiveColor(TSOTAColor(0xffffff), TSOTAColor(0x112a31));
}

/// @brief Background color. @chinese 深海青主题配色。 @return Adaptive color / 自适应颜色
static inline UIColor *TSOTABackgroundColor(void) {
    return TSAdaptiveColor(TSOTAColor(0xeff5f5), TSOTAColor(0x08181e));
}

/// @brief Tint color. @chinese 深海青主题配色。 @return Adaptive color / 自适应颜色
static inline UIColor *TSOTATintColor(void) {
    return TSAdaptiveColor(TSOTAColor(0xd9f3ef), TSOTAColor(0x164440));
}
