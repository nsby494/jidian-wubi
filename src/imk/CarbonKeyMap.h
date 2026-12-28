#ifndef FREEWB_CARBON_KEY_MAP_H
#define FREEWB_CARBON_KEY_MAP_H

#include <cstdint>

#include "key.h"
#include "keysym.h"

namespace freewb::imk
{

// NSEventModifierFlags 中与输入法相关的位（与 AppKit 定义保持一致）
constexpr uint32_t kNSEventModifierFlagShift = 1U << 1;
constexpr uint32_t kNSEventModifierFlagControl = 1U << 2;
constexpr uint32_t kNSEventModifierFlagOption = 1U << 3;
constexpr uint32_t kNSEventModifierFlagCommand = 1U << 4;
constexpr uint32_t kNSEventModifierFlagCapsLock = 1U << 16;

/** Command 组合键（以及 Control+Command 等系统快捷键）一律放行给客户端应用。 */
bool shouldPassThrough(uint32_t modifierFlags);

/** 将 NSEventModifierFlags 转换为核心使用的 FreewbKeyState。 */
FreewbKeyState carbonModifiersToFreewbState(uint32_t modifierFlags);

/** Carbon 虚拟键码 + 修饰标志 → FreewbKeySym（X11 keysym 枚举）。
 * 采用 US/ABC 布局映射；非 ASCII 键盘布局由 IMK 的文本事件另行补充。 */
FreewbKeySym carbonKeyCodeToFreewbSym(uint16_t keyCode, uint32_t modifierFlags);

} // namespace freewb::imk

#endif
