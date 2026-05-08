// 测试生成的字体头文件
#include "src/hmi/fonts.h"
#include <cstdio>
#include <cstring>

int main() {
    printf("字体数据测试\n");
    printf("=============\n\n");

    // 测试查找汉字
    const GlyphInfo* glyph = font_find("炉");
    if (glyph) {
        printf("找到字符 '炉': 数据大小 = %d 字节\n", glyph->size);
    } else {
        printf("未找到字符 '炉'\n");
    }

    // 测试查找数字
    glyph = font_find("1");
    if (glyph) {
        printf("找到字符 '1': 数据大小 = %d 字节\n", glyph->size);
    } else {
        printf("未找到字符 '1'\n");
    }

    // 测试查找符号
    glyph = font_find(":");
    if (glyph) {
        printf("找到字符 ':': 数据大小 = %d 字节\n", glyph->size);
    } else {
        printf("未找到字符 ':'\n");
    }

    // 测试查找 WLAN 字符
    glyph = font_find("W");
    if (glyph) {
        printf("找到字符 'W': 数据大小 = %d 字节\n", glyph->size);
    } else {
        printf("未找到字符 'W'\n");
    }

    // 测试不存在的字符
    glyph = font_find("X");
    if (glyph) {
        printf("找到字符 'X': 数据大小 = %d 字节\n", glyph->size);
    } else {
        printf("未找到字符 'X' (预期结果)\n");
    }

    printf("\n总字符数: %d\n", GLYPH_COUNT);

    return 0;
}
