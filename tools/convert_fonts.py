#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
字体数据转换脚本
从 Python 字典格式转换为 C++ 头文件格式
"""

import sys
import os

# 添加源文件路径到 sys.path
source_dir = r"D:\001_AI Code workshop\001_Three mode handheld measuring instrument\01_Programme\Pi Pico_omron"
sys.path.insert(0, source_dir)

# 导入字体模块
import fonts_lcd_new

def char_to_identifier(char):
    """将字符转换为合法的 C++ 标识符"""
    if char.isalnum():
        return char
    elif char == ':':
        return 'colon'
    elif char == '.':
        return 'dot'
    elif char == '/':
        return 'slash'
    elif char == 'm':
        return 'm'
    elif char == 's':
        return 's'
    elif char == ' ':
        return 'space'
    elif char == '-':
        return 'minus'
    else:
        # 对于汉字，使用 Unicode 编码
        return f"u{ord(char):04X}"

def format_byte_array(data, indent=4):
    """格式化字节数组为 C++ 格式"""
    lines = []
    indent_str = ' ' * indent

    # 每行 16 个字节
    for i in range(0, len(data), 16):
        chunk = data[i:i+16]
        hex_values = ', '.join(f'0x{b:02X}' for b in chunk)
        lines.append(f'{indent_str}{hex_values}')

    return ',\n'.join(lines)

def generate_header():
    """生成 C++ 头文件"""

    # 创建字体对象
    fonts = fonts_lcd_new.LCDFont()

    output_lines = []

    # 文件头
    output_lines.append('// Auto-generated font data from fonts_lcd_new.py')
    output_lines.append('// DO NOT EDIT MANUALLY')
    output_lines.append('')
    output_lines.append('#ifndef FONTS_H')
    output_lines.append('#define FONTS_H')
    output_lines.append('')
    output_lines.append('#include <cstdint>')
    output_lines.append('')
    output_lines.append('// Font glyph data')
    output_lines.append('')

    # 收集所有字符信息
    all_glyphs = []

    # 处理 hanzi 字典
    for char, data in fonts.hanzi.items():
        identifier = f'glyph_hanzi_{char_to_identifier(char)}'
        output_lines.append(f'// 汉字: {char}')
        output_lines.append(f'static const uint8_t {identifier}[] = {{')
        output_lines.append(format_byte_array(data))
        output_lines.append('};')
        output_lines.append('')
        all_glyphs.append((char, identifier, len(data)))

    # 处理 shuzi 字典
    for char, data in fonts.shuzi.items():
        identifier = f'glyph_shuzi_{char_to_identifier(char)}'
        output_lines.append(f'// 数字/符号: {char}')
        output_lines.append(f'static const uint8_t {identifier}[] = {{')
        output_lines.append(format_byte_array(data))
        output_lines.append('};')
        output_lines.append('')
        all_glyphs.append((char, identifier, len(data)))

    # 处理 wlan 字典
    for char, data in fonts.wlan.items():
        identifier = f'glyph_wlan_{char_to_identifier(char)}'
        output_lines.append(f'// WLAN 字符: {char}')
        output_lines.append(f'static const uint8_t {identifier}[] = {{')
        output_lines.append(format_byte_array(data))
        output_lines.append('};')
        output_lines.append('')
        all_glyphs.append((char, identifier, len(data)))

    # 生成 GlyphInfo 结构体
    output_lines.append('// Glyph information structure')
    output_lines.append('struct GlyphInfo {')
    output_lines.append('    const char* character;')
    output_lines.append('    const uint8_t* data;')
    output_lines.append('    uint16_t size;')
    output_lines.append('};')
    output_lines.append('')

    # 生成字形查找表
    output_lines.append('// Glyph lookup table')
    output_lines.append(f'static const GlyphInfo glyph_table[] = {{')
    for char, identifier, size in all_glyphs:
        # 转义特殊字符
        if char == '\\':
            char_str = '\\\\'
        elif char == '"':
            char_str = '\\"'
        elif char == '\n':
            char_str = '\\n'
        elif char == '\r':
            char_str = '\\r'
        elif char == '\t':
            char_str = '\\t'
        else:
            char_str = char
        output_lines.append(f'    {{"{char_str}", {identifier}, {size}}},')
    output_lines.append('};')
    output_lines.append('')

    # 生成查找函数
    output_lines.append(f'static const int GLYPH_COUNT = {len(all_glyphs)};')
    output_lines.append('')
    output_lines.append('// Find glyph by character')
    output_lines.append('inline const GlyphInfo* font_find(const char* ch) {')
    output_lines.append('    for (int i = 0; i < GLYPH_COUNT; i++) {')
    output_lines.append('        if (strcmp(glyph_table[i].character, ch) == 0) {')
    output_lines.append('            return &glyph_table[i];')
    output_lines.append('        }')
    output_lines.append('    }')
    output_lines.append('    return nullptr;')
    output_lines.append('}')
    output_lines.append('')
    output_lines.append('#endif // FONTS_H')

    return '\n'.join(output_lines)

def main():
    """主函数"""
    print("开始转换字体数据...")

    # 生成头文件内容
    header_content = generate_header()

    # 输出文件路径
    output_path = r"D:\001_AI Code workshop\001_Three mode handheld measuring instrument\01_Programme\Pi Pico_omron_c++\src\hmi\fonts.h"

    # 确保输出目录存在
    os.makedirs(os.path.dirname(output_path), exist_ok=True)

    # 写入文件
    with open(output_path, 'w', encoding='utf-8') as f:
        f.write(header_content)

    # 获取文件大小
    file_size = os.path.getsize(output_path)

    print(f"[OK] 转换完成！")
    print(f"[OK] 输出文件: {output_path}")
    print(f"[OK] 文件大小: {file_size:,} 字节 ({file_size/1024:.2f} KB)")

if __name__ == '__main__':
    main()
