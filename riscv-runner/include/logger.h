#pragma once

/** @brief 打开 runner 自身日志。失败时返回 false 并打印到 stderr。 */
bool RunnerLogOpen(const char *path);

/** @brief 关闭 runner 自身日志。 */
void RunnerLogClose();

/** @brief 写入 runner 日志；to_stderr 为 true 时同时写 stderr。 */
void RunnerLog(bool to_stderr, const char *format, ...)
    __attribute__((format(printf, 2, 3)));
