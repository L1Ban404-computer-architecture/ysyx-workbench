#pragma once

// 打开本次运行的 runner 日志，覆盖同名文件。
void RunnerLogOpen(const char *path);

// 关闭已打开的 runner 日志，可重复调用。
void RunnerLogClose();

// 在 RunnerLogOpen 后调用。to_stderr 为 true 时同时写入
// stderr，各输出立即刷新。
void RunnerLog(bool to_stderr, const char *format, ...)
    __attribute__((format(printf, 2, 3)));
