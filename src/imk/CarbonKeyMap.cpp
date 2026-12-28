#include "CarbonKeyMap.h"

namespace freewb::imk
{

bool shouldPassThrough(uint32_t modifierFlags)
{
    // Command 是 macOS 系统/应用快捷键修饰键，输入法不得抢占。
    return (modifierFlags & kNSEventModifierFlagCommand) != 0;
}

FreewbKeyState carbonModifiersToFreewbState(uint32_t modifierFlags)
{
    unsigned int state = FreewbKeyState_None;
    if (modifierFlags & kNSEventModifierFlagShift) state |= FreewbKeyState_Shift;
    if (modifierFlags & kNSEventModifierFlagControl) state |= FreewbKeyState_Ctrl;
    if (modifierFlags & kNSEventModifierFlagOption) state |= FreewbKeyState_Alt;
    if (modifierFlags & kNSEventModifierFlagCapsLock) state |= FreewbKeyState_CapsLock;
    return static_cast<FreewbKeyState>(state);
}

FreewbKeySym carbonKeyCodeToFreewbSym(uint16_t keyCode, uint32_t modifierFlags)
{
    const bool shift = (modifierFlags & kNSEventModifierFlagShift) != 0;
    const bool caps = (modifierFlags & kNSEventModifierFlagCapsLock) != 0;
    const bool upper = shift != caps; // CapsLock + Shift 输出小写

    FreewbKeySym base = FreewbKey_None;
    switch (keyCode)
    {
    case 0x00: base = FreewbKey_a; break;
    case 0x01: base = FreewbKey_s; break;
    case 0x02: base = FreewbKey_d; break;
    case 0x03: base = FreewbKey_f; break;
    case 0x04: base = FreewbKey_h; break;
    case 0x05: base = FreewbKey_g; break;
    case 0x06: base = FreewbKey_z; break;
    case 0x07: base = FreewbKey_x; break;
    case 0x08: base = FreewbKey_c; break;
    case 0x09: base = FreewbKey_v; break;
    case 0x0B: base = FreewbKey_b; break;
    case 0x0C: base = FreewbKey_q; break;
    case 0x0D: base = FreewbKey_w; break;
    case 0x0E: base = FreewbKey_e; break;
    case 0x0F: base = FreewbKey_r; break;
    case 0x10: base = FreewbKey_y; break;
    case 0x11: base = FreewbKey_t; break;
    case 0x12: base = FreewbKey_1; break;
    case 0x13: base = FreewbKey_2; break;
    case 0x14: base = FreewbKey_3; break;
    case 0x15: base = FreewbKey_4; break;
    case 0x16: base = FreewbKey_6; break;
    case 0x17: base = FreewbKey_5; break;
    case 0x18: base = FreewbKey_equal; break;
    case 0x19: base = FreewbKey_9; break;
    case 0x1A: base = FreewbKey_7; break;
    case 0x1B: base = FreewbKey_minus; break;
    case 0x1C: base = FreewbKey_8; break;
    case 0x1D: base = FreewbKey_0; break;
    case 0x1E: base = FreewbKey_bracketright; break;
    case 0x1F: base = FreewbKey_o; break;
    case 0x20: base = FreewbKey_u; break;
    case 0x21: base = FreewbKey_bracketleft; break;
    case 0x22: base = FreewbKey_i; break;
    case 0x23: base = FreewbKey_p; break;
    case 0x25: base = FreewbKey_l; break;
    case 0x26: base = FreewbKey_j; break;
    case 0x27: base = FreewbKey_apostrophe; break;
    case 0x28: base = FreewbKey_k; break;
    case 0x29: base = FreewbKey_semicolon; break;
    case 0x2A: base = FreewbKey_backslash; break;
    case 0x2B: base = FreewbKey_comma; break;
    case 0x2C: base = FreewbKey_slash; break;
    case 0x2D: base = FreewbKey_n; break;
    case 0x2E: base = FreewbKey_m; break;
    case 0x2F: base = FreewbKey_period; break;
    case 0x32: base = FreewbKey_grave; break;
    case 0x24: return FreewbKey_Return;
    case 0x30: return FreewbKey_Tab;
    case 0x31: return FreewbKey_space;
    case 0x33: return FreewbKey_BackSpace;
    case 0x35: return FreewbKey_Escape;
    case 0x41: return FreewbKey_KP_Decimal;
    case 0x43: return FreewbKey_KP_Multiply;
    case 0x45: return FreewbKey_KP_Add;
    case 0x47: return FreewbKey_Clear;
    case 0x4B: return FreewbKey_KP_Divide;
    case 0x4C: return FreewbKey_KP_Enter;
    case 0x4E: return FreewbKey_KP_Subtract;
    case 0x51: return FreewbKey_KP_Equal;
    case 0x52: return FreewbKey_KP_0;
    case 0x53: return FreewbKey_KP_1;
    case 0x54: return FreewbKey_KP_2;
    case 0x55: return FreewbKey_KP_3;
    case 0x56: return FreewbKey_KP_4;
    case 0x57: return FreewbKey_KP_5;
    case 0x58: return FreewbKey_KP_6;
    case 0x59: return FreewbKey_KP_7;
    case 0x5B: return FreewbKey_KP_8;
    case 0x5C: return FreewbKey_KP_9;
    case 0x60: return FreewbKey_F5;
    case 0x61: return FreewbKey_F6;
    case 0x62: return FreewbKey_F7;
    case 0x63: return FreewbKey_F3;
    case 0x64: return FreewbKey_F8;
    case 0x65: return FreewbKey_F9;
    case 0x67: return FreewbKey_F11;
    case 0x69: return FreewbKey_F13;
    case 0x6A: return FreewbKey_F16;
    case 0x6B: return FreewbKey_F14;
    case 0x6D: return FreewbKey_F10;
    case 0x6F: return FreewbKey_F12;
    case 0x71: return FreewbKey_F15;
    case 0x72: return FreewbKey_Help;
    case 0x73: return FreewbKey_Home;
    case 0x74: return FreewbKey_Page_Up;
    case 0x75: return FreewbKey_Delete; // Forward Delete
    case 0x76: return FreewbKey_F4;
    case 0x77: return FreewbKey_End;
    case 0x78: return FreewbKey_F2;
    case 0x79: return FreewbKey_Page_Down;
    case 0x7A: return FreewbKey_F1;
    case 0x7B: return FreewbKey_Left;
    case 0x7C: return FreewbKey_Right;
    case 0x7D: return FreewbKey_Down;
    case 0x7E: return FreewbKey_Up;
    default: return FreewbKey_None;
    }

    if (base >= FreewbKey_a && base <= FreewbKey_z)
    {
        return upper ? static_cast<FreewbKeySym>(base - FreewbKey_a + FreewbKey_A) : base;
    }
    if (shift)
    {
        const FreewbKeySym shifted = Key::shiftedKeySymbol(base);
        if (shifted != FreewbKey_None) return shifted;
    }
    return base;
}

} // namespace freewb::imk
