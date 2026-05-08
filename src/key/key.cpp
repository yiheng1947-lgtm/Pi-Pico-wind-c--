// key.cpp
// 对应 Python: KEY.py
// 职责: 按键扫描与事件处理实现

#include "key.h"
#include "sys_data.h"
#include "config.h"
#include "pico/cyw43_arch.h"
#include "pico/mutex.h"
#include "hardware/gpio.h"
#include "hardware/watchdog.h"
#include <string.h>
#include <cstdio>

// GPIO → KeyState 指针映射
struct KeyMap {
    uint   gpio;
    KeyState *state;
};

static KeyMap s_keys[7];

void key_init() {
    s_keys[0] = { KEY_GPIO_A,     &g_sys.key.A     };
    s_keys[1] = { KEY_GPIO_B,     &g_sys.key.B     };
    s_keys[2] = { KEY_GPIO_UP,    &g_sys.key.UP    };
    s_keys[3] = { KEY_GPIO_DOWN,  &g_sys.key.DOWN  };
    s_keys[4] = { KEY_GPIO_OK,    &g_sys.key.OK    };
    s_keys[5] = { KEY_GPIO_LEFT,  &g_sys.key.LEFT  };
    s_keys[6] = { KEY_GPIO_RIGHT, &g_sys.key.RIGHT };

    for (int i = 0; i < 7; i++) {
        gpio_init(s_keys[i].gpio);
        gpio_set_dir(s_keys[i].gpio, GPIO_IN);
        gpio_pull_up(s_keys[i].gpio);
    }
}

void key_scan() {
    // 板载 LED 心跳翻转（对应 Python led25.toggle()）
    // TODO: cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, !cyw43_arch_gpio_get(CYW43_WL_GPIO_LED_PIN));

    for (int i = 0; i < 7; i++) {
        KeyState *k = s_keys[i].state;
        k->down = gpio_get(s_keys[i].gpio);  // 1=未按, 0=按下（PULL_UP）

        if (k->down == 0) {
            printf("key down: gpio=%d state=%d\n", s_keys[i].gpio, k->state);
            if (k->count > k->countmax) {
                k->state = 3;   // 长按持续
            } else {
                k->state = 1;   // 按下中
                k->count++;
            }
        } else {
            k->count = 0;
            if (k->state == 1) {
                k->state = 2;   // 短按完成
            } else if (k->state == 3) {
                k->state = 0;   // 长按释放→idle
            }
        }
    }
}

void key_homekey() {
    // ----- 短按 -----
    if (g_sys.key.A.state == 2) { g_sys.key.A.state = 0; }
    if (g_sys.key.B.state == 2) {
        g_sys.key.B.state = 0;
        if (g_sys.socket.is_correcting == 1) {
            g_sys.socket.is_corrected = false;
            g_sys.socket.is_correcting = 2;
        }
    }

    if (g_sys.key.UP.state == 2) {
        printf("UP short press!\n");
        g_sys.key.UP.state = 0;
        if (g_sys.temp_modify == 1 && g_sys.mode == 1) {
            g_sys.temp_ab.a += 0.001f;
        } else if (g_sys.omron_modify == 1 && g_sys.mode == 2) {
            g_sys.omron_d += 0.01f;
        } else {
            // UP: luwei_slot +1，超过12则 slot=1 且 rack+1（最大8）
            g_sys.luwei_slot++;
            if (g_sys.luwei_slot > 12) {
                g_sys.luwei_slot = 1;
                if (g_sys.luwei_rack < 8) {
                    g_sys.luwei_rack++;
                } else {
                    g_sys.luwei_slot = 12;  // 已在最大，回退
                }
            }
            g_sys.luwei = (g_sys.luwei_rack - 1) * 100 + g_sys.luwei_slot;
        }
    }

    if (g_sys.key.DOWN.state == 2) {
        g_sys.key.DOWN.state = 0;
        if (g_sys.temp_modify == 1 && g_sys.mode == 1) {
            g_sys.temp_ab.a -= 0.001f;
        } else if (g_sys.omron_modify == 1 && g_sys.mode == 2) {
            g_sys.omron_d -= 0.01f;
        } else {
            // DOWN: luwei_slot -1，低于1则 slot=12 且 rack-1（最小1）
            g_sys.luwei_slot--;
            if (g_sys.luwei_slot < 1) {
                g_sys.luwei_slot = 12;
                if (g_sys.luwei_rack > 1) {
                    g_sys.luwei_rack--;
                } else {
                    g_sys.luwei_slot = 1;  // 已在最小，回退
                }
            }
            g_sys.luwei = (g_sys.luwei_rack - 1) * 100 + g_sys.luwei_slot;
        }
    }

    if (g_sys.key.OK.state == 2) {
        g_sys.key.OK.state = 0;
        if (g_sys.temp_modify == 1 && g_sys.mode == 1) {
            config_handle_key_b_save_temp();
        } else if (g_sys.omron_modify == 1 && g_sys.mode == 2) {
            config_save_omron_d();  // 保存直径到 Flash
        } else if (g_sys.socket.is_correcting == 1) {
            // 验证炉位是否匹配
            char cur_pos[16];
            int slot_display = (g_sys.luwei_slot - 1) * 2 + 1;
            snprintf(cur_pos, sizeof(cur_pos), "%d-%02d", g_sys.luwei_rack, slot_display);

            if (strcmp(cur_pos, g_sys.socket.locked_position) == 0) {
                g_sys.socket.is_corrected = true;
                g_sys.socket.is_correcting = 2;
            } else {
                strncpy(g_sys.socket.state, "ErrMov ", sizeof(g_sys.socket.state));
            }
        } else if (g_sys.socket.is_sending == 0 && g_sys.socket.is_correcting == 0) {
            printf("OK: is_sending set to 1\n");
            g_sys.socket.is_sending = 1;
        }
    }

    if (g_sys.key.LEFT.state == 2) {
        g_sys.key.LEFT.state = 0;
        if (g_sys.temp_modify == 1 && g_sys.mode == 1) {
            g_sys.temp_ab.b -= 0.1f;
        } else if (g_sys.omron_modify == 1 && g_sys.mode == 2) {
            g_sys.omron_d -= 0.1f;  // LEFT: omron_d -0.1
        } else {
            // LEFT: luwei_rack -1（范围1-8）
            if (g_sys.luwei_rack > 1) {
                g_sys.luwei_rack--;
            }
            g_sys.luwei = (g_sys.luwei_rack - 1) * 100 + g_sys.luwei_slot;
        }
    }

    if (g_sys.key.RIGHT.state == 2) {
        g_sys.key.RIGHT.state = 0;
        if (g_sys.temp_modify == 1 && g_sys.mode == 1) {
            g_sys.temp_ab.b += 0.1f;
        } else if (g_sys.omron_modify == 1 && g_sys.mode == 2) {
            g_sys.omron_d += 0.1f;  // RIGHT: omron_d +0.1
        } else {
            // RIGHT: luwei_rack +1（范围1-8）
            if (g_sys.luwei_rack < 8) {
                g_sys.luwei_rack++;
            }
            g_sys.luwei = (g_sys.luwei_rack - 1) * 100 + g_sys.luwei_slot;
        }
    }

    // ----- 长按 -----
    // A+B 同时长按超过37次：watchdog_reboot
    if (g_sys.key.A.state == 3 && g_sys.key.B.state == 3) {
        if (g_sys.key.A.count > 37 || g_sys.key.B.count > 37) {
            watchdog_reboot(0, 0, 0);
        }
    }

    if (g_sys.key.A.state == 3) {
        // A 长按：mode 切换 1→2→3→1 + 保存
        config_handle_key_a_modify();
        config_handle_key_a_save();
        g_sys.key.A.state = 0;
    }

    if (g_sys.key.UP.state    == 3) { g_sys.key.UP.state    = 0; }
    if (g_sys.key.DOWN.state  == 3) { g_sys.key.DOWN.state  = 0; }
    if (g_sys.key.LEFT.state  == 3) { g_sys.key.LEFT.state  = 0; }
    if (g_sys.key.RIGHT.state == 3) { g_sys.key.RIGHT.state = 0; }

    if (g_sys.key.B.state == 3) {
        // B 长按：omron_modify 取反
        if (g_sys.mode == 1) {
            g_sys.temp_show_refresh = 0;
            g_sys.temp_modify       = 1 - g_sys.temp_modify;
            if (g_sys.temp_modify == 1) {
                strncpy(g_sys.temp_state, "Modify!", sizeof(g_sys.temp_state));
            }
        } else if (g_sys.mode == 2) {
            g_sys.omron_show_refresh = 0;
            g_sys.omron_modify       = 1 - g_sys.omron_modify;
            if (g_sys.omron_modify == 1) {
                strncpy(g_sys.omron_state, "Modify!", sizeof(g_sys.omron_state));
            }
        }
        g_sys.key.B.state  = 0;
        g_sys.key.B.count  = 0;
        g_sys.key.OK.state = 0;
    }
}

void key_deal() {
    if (strcmp(g_sys.hmi.page, "home") == 0) {
        key_homekey();
    }
}
