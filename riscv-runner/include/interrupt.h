#pragma once

/** @brief 安装 SIGINT 处理器；处理器只记录中断请求，不调用模型代码。 */
bool InstallInterruptHandler();

/** @brief 清除此前记录的中断请求。 */
void ClearInterruptRequest();

/** @brief 是否收到了 Ctrl-C 请求。 */
bool InterruptRequested();
