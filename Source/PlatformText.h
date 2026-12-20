#pragma once

#include <juce_core/juce_core.h>

/**
 *  macOS 文本编码兼容工具（只在 Mac 编译时生效）。
 *
 *  Windows 版用 Win32 API（MultiByteToWideChar / LCMapStringEx），保持原样不动；
 *  这里用 macOS 自带的 CoreFoundation 提供同样的能力：
 *    1. CFString → juce::String
 *    2. GBK / GB18030 解码（对应 Windows 代码页 936）
 *    3. 繁体 → 简体（对应 LCMapStringEx 的 LCMAP_SIMPLIFIED_CHINESE）
 */
#if JUCE_MAC

 #include <CoreFoundation/CoreFoundation.h>

namespace PlatformText
{
    inline juce::String fromCFString (CFStringRef cf)
    {
        if (cf == nullptr)
            return {};

        const CFRange range = CFRangeMake (0, CFStringGetLength (cf));
        CFIndex used = 0;

        if (CFStringGetBytes (cf, range, kCFStringEncodingUTF8, 0, false,
                              nullptr, 0, &used) <= 0
            || used <= 0)
            return {};

        juce::HeapBlock<juce::uint8> buf (static_cast<size_t> (used) + 1);
        CFIndex written = 0;

        if (CFStringGetBytes (cf, range, kCFStringEncodingUTF8, 0, false,
                              buf.getData(), used, &written) <= 0
            || written <= 0)
            return {};

        buf[written] = 0;
        return juce::String::fromUTF8 (reinterpret_cast<const char*> (buf.getData()),
                                       static_cast<int> (written));
    }

    /** GBK / GB18030 → UTF-8。解码失败返回空串，由调用方决定回退。 */
    inline juce::String decodeGBK (const char* bytes, int size)
    {
        if (bytes == nullptr || size <= 0)
            return {};

        CFStringRef cf = CFStringCreateWithBytes (nullptr,
            reinterpret_cast<const UInt8*> (bytes), size,
            CFStringEncoding (kCFStringEncodingGB_18030_2000), false);

        if (cf == nullptr)
            return {};

        auto s = fromCFString (cf);
        CFRelease (cf);
        return s;
    }

    /** 繁体 → 简体（ICU "Traditional-Simplified" 变换）。 */
    inline juce::String toSimplified (const juce::String& text)
    {
        if (text.isEmpty())
            return text;

        const auto* utf8 = text.toRawUTF8();
        const int bytes = static_cast<int> (text.getNumBytesAsUTF8());

        CFStringRef src = CFStringCreateWithBytes (nullptr,
            reinterpret_cast<const UInt8*> (utf8), bytes,
            kCFStringEncodingUTF8, false);

        if (src == nullptr)
            return text;

        CFMutableStringRef m = CFStringCreateMutableCopy (nullptr, 0, src);
        CFRelease (src);

        if (m == nullptr)
            return text;

        CFStringTransform (m, nullptr, CFSTR ("Traditional-Simplified"), false);
        auto out = fromCFString (m);
        CFRelease (m);
        return out.isNotEmpty() ? out : text;
    }
}

#endif // JUCE_MAC
