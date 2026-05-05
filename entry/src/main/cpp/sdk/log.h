/**
 * ============================================================================
 * log.h - 统一日志接口
 * ============================================================================
 *
 * 【文件说明】
 * 提供统一的日志宏，使用HarmonyOS原生日志API
 * 确保日志能够在hilog中正确显示
 *
 * ============================================================================
 */

#ifndef ENTRY_SDK_LOG_H_
#define ENTRY_SDK_LOG_H_

#include <hilog/log.h>

// 日志域 - 使用应用专属域
#ifndef LOG_DOMAIN
#define LOG_DOMAIN 0x0001
#endif

// 日志TAG默认值
#define LOG_TAG_DEFAULT "CameraStream"

// ============================================================================
// 日志宏 - 使用OH_LOG_Print
// 格式: OH_LOG_Print(LogType, LogLevel, domain, tag, fmt, ...)
// ============================================================================

#define LOGD(fmt, ...) OH_LOG_Print(LOG_APP, LOG_DEBUG, LOG_DOMAIN, LOG_TAG_DEFAULT, fmt, ##__VA_ARGS__)
#define LOGI(fmt, ...) OH_LOG_Print(LOG_APP, LOG_INFO, LOG_DOMAIN, LOG_TAG_DEFAULT, fmt, ##__VA_ARGS__)
#define LOGW(fmt, ...) OH_LOG_Print(LOG_APP, LOG_WARN, LOG_DOMAIN, LOG_TAG_DEFAULT, fmt, ##__VA_ARGS__)
#define LOGE(fmt, ...) OH_LOG_Print(LOG_APP, LOG_ERROR, LOG_DOMAIN, LOG_TAG_DEFAULT, fmt, ##__VA_ARGS__)
#define LOGF(fmt, ...) OH_LOG_Print(LOG_APP, LOG_FATAL, LOG_DOMAIN, LOG_TAG_DEFAULT, fmt, ##__VA_ARGS__)

// 带自定义TAG的日志宏
#define LOGD_TAG(tag, fmt, ...) OH_LOG_Print(LOG_APP, LOG_DEBUG, LOG_DOMAIN, tag, fmt, ##__VA_ARGS__)
#define LOGI_TAG(tag, fmt, ...) OH_LOG_Print(LOG_APP, LOG_INFO, LOG_DOMAIN, tag, fmt, ##__VA_ARGS__)
#define LOGW_TAG(tag, fmt, ...) OH_LOG_Print(LOG_APP, LOG_WARN, LOG_DOMAIN, tag, fmt, ##__VA_ARGS__)
#define LOGE_TAG(tag, fmt, ...) OH_LOG_Print(LOG_APP, LOG_ERROR, LOG_DOMAIN, tag, fmt, ##__VA_ARGS__)
#define LOGF_TAG(tag, fmt, ...) OH_LOG_Print(LOG_APP, LOG_FATAL, LOG_DOMAIN, tag, fmt, ##__VA_ARGS__)

#endif // ENTRY_SDK_LOG_H_
