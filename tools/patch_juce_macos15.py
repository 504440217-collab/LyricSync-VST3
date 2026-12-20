# -*- coding: utf-8 -*-
"""
修补 JUCE 7.0.12 在 macOS 15 SDK (Xcode 16+) 下的编译问题。

Xcode 16 的 SDK 把 CGWindowListCreateImage 标记为 obsoleted（直接报错），
JUCE 7.0.12 的 modules/juce_gui_basics/native/juce_Windowing_mac.mm 里
createNSWindowSnapshot() 还在调用它。

LyricSync 从不使用窗口截图 API，所以把该函数整体替换为返回空 Image。
用法：python3 tools/patch_juce_macos15.py <JUCE 源码根目录>
"""
import os
import sys

MARK_OLD = "CGWindowListCreateImage (CGRectNull"
FUNC_HEAD = "static Image createNSWindowSnapshot (NSWindow* nsWindow)"
NEXT_FUNC = "Image createSnapshotOfNativeWindow"

NEW_FUNC = (
    "static Image createNSWindowSnapshot (NSWindow* nsWindow)\n"
    "{\n"
    "    // Patched for macOS 15 SDK: CGWindowListCreateImage is no longer available.\n"
    "    // LyricSync never takes window snapshots; return an empty image instead.\n"
    "    juce::ignoreUnused (nsWindow);\n"
    "    return {};\n"
    "}\n\n"
)


def main():
    if len(sys.argv) > 1:
        juce_root = sys.argv[1]
    else:
        juce_root = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),
                                 "third_party", "JUCE")

    path = os.path.join(juce_root, "modules", "juce_gui_basics", "native", "juce_Windowing_mac.mm")
    if not os.path.isfile(path):
        print("[patch_juce_macos15] not found: %s (skipped)" % path)
        return 0

    with open(path, "r", encoding="utf-8", errors="replace") as f:
        src = f.read()

    if MARK_OLD not in src:
        print("[patch_juce_macos15] already clean: %s" % path)
        return 0

    start = src.find(FUNC_HEAD)
    end = src.find(NEXT_FUNC, start) if start >= 0 else -1
    if start < 0 or end < 0:
        print("[patch_juce_macos15] unexpected source layout, cannot patch")
        return 1

    patched = src[:start] + NEW_FUNC + src[end:]
    with open(path, "w", encoding="utf-8", newline="") as f:
        f.write(patched)

    print("[patch_juce_macos15] patched %s" % path)
    return 0


if __name__ == "__main__":
    sys.exit(main())
