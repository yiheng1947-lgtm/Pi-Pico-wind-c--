// socket_client.cpp
// 对应 Python: SocketClinet.py
// 职责: WiFi 连接与 TCP 数据发送实现（lwIP RAW API，NO_SYS=1）
//
// 注意: pico_cyw43_arch_lwip_threadsafe_background 模式下
//   网络回调在 IRQ 上下文执行，主循环通过 cyw43_arch_poll() 驱动（非 FreeRTOS）

#include "socket_client.h"
#include "sys_data.h"
#include "pico/cyw43_arch.h"
#include "lwip/tcp.h"
#include "lwip/dns.h"
#include "lwip/ip4_addr.h"
#include "lwip/netif.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#define SERVER_IP   "47.96.185.149"
#define SERVER_PORT 4321
#define SEND_BYTES  20  // 5 × sizeof(float)

// ----- float 大端序打包（对应 Python struct.pack('>f', v)）-----
static void pack_float_be(float v, uint8_t *out) {
    // 将 float 的 4 字节以大端序写出
    union { float f; uint32_t u; } cv;
    cv.f = v;
    out[0] = (uint8_t)(cv.u >> 24);
    out[1] = (uint8_t)(cv.u >> 16);
    out[2] = (uint8_t)(cv.u >> 8);
    out[3] = (uint8_t)(cv.u);
}

static uint8_t s_send_buf[SEND_BYTES];

// ----- lwIP RAW TCP 连接状态 -----
typedef enum {
    TCP_STATE_IDLE,
    TCP_STATE_CONNECTING,
    TCP_STATE_CONNECTED,
    TCP_STATE_SENT,
    TCP_STATE_ERROR,
} TcpState;

static volatile TcpState s_tcp_state = TCP_STATE_IDLE;
static struct tcp_pcb   *s_pcb       = NULL;

static err_t tcp_connected_cb(void *arg, struct tcp_pcb *pcb, err_t err) {
    (void)arg;
    if (err != ERR_OK) { s_tcp_state = TCP_STATE_ERROR; return err; }
    tcp_write(pcb, s_send_buf, SEND_BYTES, TCP_WRITE_FLAG_COPY);
    tcp_output(pcb);
    s_tcp_state = TCP_STATE_SENT;
    return ERR_OK;
}

static void tcp_err_cb(void *arg, err_t err) {
    (void)arg; (void)err;
    s_pcb       = NULL;
    s_tcp_state = TCP_STATE_ERROR;
}

bool socket_connect_wifi(const char *ssid, const char *password) {
    // TODO: cyw43_arch_wifi_connect_timeout_ms(ssid, password, CYW43_AUTH_WPA2_AES_PSK, timeout)
    if (cyw43_arch_wifi_connect_timeout_ms(ssid, password,
            CYW43_AUTH_WPA2_AES_PSK,
            3000) != 0) {
        strncpy(g_sys.socket.state, "Offline", sizeof(g_sys.socket.state));
        g_sys.socket.is_sending = 0;
        return false;
    }
    strncpy(g_sys.socket.state, "Online ", sizeof(g_sys.socket.state));
    // 获取本机 IP 字符串
    // TODO: ip4addr_ntoa_r(netif_ip4_addr(netif_default), g_sys.socket.ip, sizeof(g_sys.socket.ip))
    g_sys.socket.is_sending = 0;
    return true;
}

bool socket_connect_wifi_multi() {
    printf("WiFi multi: count=%d\n", g_sys.wifi_count);

    // 启用 WiFi STA 模式
    cyw43_arch_enable_sta_mode();

    for (int i = 0; i < g_sys.wifi_count; i++) {
        printf("WiFi try: %s\n", g_sys.wifi_profiles[i].ssid);

        // 使用异步连接 + 手动超时轮询
        int ret = cyw43_arch_wifi_connect_async(
            g_sys.wifi_profiles[i].ssid,
            g_sys.wifi_profiles[i].password,
            CYW43_AUTH_WPA2_AES_PSK);

        if (ret != 0) {
            printf("WiFi async start failed: %d\n", ret);
            continue;
        }

        // 手动轮询，最多等 5 秒
        uint32_t t0 = to_ms_since_boot(get_absolute_time());
        int status = 0;
        while (to_ms_since_boot(get_absolute_time()) - t0 < 5000) {
            status = cyw43_tcpip_link_status(&cyw43_state, CYW43_ITF_STA);
            if (status == CYW43_LINK_UP) break;
            // 静态IP：joined-but-no-IP 即视为关联完成，无需等 DHCP
            if (g_sys.wifi_profiles[i].use_static && status == CYW43_LINK_NOIP) break;
            if (status < 0) break;  // 连接失败
            cyw43_arch_poll();
            sleep_ms(100);
        }

        printf("WiFi %s status: %d\n", g_sys.wifi_profiles[i].ssid, status);

        if (g_sys.wifi_profiles[i].use_static &&
            (status == CYW43_LINK_NOIP || status == CYW43_LINK_UP)) {
            ip4_addr_t ip, mask, gw;
            ip4addr_aton(g_sys.wifi_profiles[i].static_ip, &ip);
            ip4addr_aton(g_sys.wifi_profiles[i].subnet,    &mask);
            ip4addr_aton(g_sys.wifi_profiles[i].gateway,   &gw);
            netif_set_addr(netif_default, &ip, &mask, &gw);
            // 静态IP不需要等DHCP，直接认为连接成功
            status = CYW43_LINK_UP;
        }

        if (status == CYW43_LINK_UP) {
            printf("WiFi connected: %s\n", g_sys.wifi_profiles[i].ssid);

            // 获取真实 DHCP IP
            extern struct netif *netif_default;
            const ip4_addr_t *ip = netif_ip4_addr(netif_default);
            snprintf(g_sys.socket.ip, sizeof(g_sys.socket.ip), "%s", ip4addr_ntoa(ip));
            printf("WiFi IP: %s\n", g_sys.socket.ip);

            strncpy(g_sys.socket.state, "Online ", sizeof(g_sys.socket.state));
            return true;
        }

        // 断开后尝试下一个
        cyw43_arch_wifi_connect_async("", "", CYW43_AUTH_OPEN);
        sleep_ms(500);
    }
    strncpy(g_sys.socket.state, "Offline", sizeof(g_sys.socket.state));
    return false;
}

void socket_send_data() {
    // 打包 5个 float 为大端序
    for (int i = 0; i < 5; i++) {
        pack_float_be(g_sys.socket.value[i], s_send_buf + i * 4);
    }

    ip_addr_t server_addr;
    if (!ipaddr_aton(SERVER_IP, &server_addr)) {
        strncpy(g_sys.socket.state, "SendErr", sizeof(g_sys.socket.state));
        g_sys.socket.is_sending = 0;
        return;
    }

    s_tcp_state = TCP_STATE_CONNECTING;
    s_pcb = tcp_new_ip_type(IPADDR_TYPE_V4);
    if (!s_pcb) {
        strncpy(g_sys.socket.state, "SendErr", sizeof(g_sys.socket.state));
        g_sys.socket.is_sending = 0;
        return;
    }

    tcp_err(s_pcb, tcp_err_cb);

    // TODO: 非阻塞连接 → 等待 s_tcp_state 变化（cyw43_arch_poll 轮询）
    if (tcp_connect(s_pcb, &server_addr, SERVER_PORT, tcp_connected_cb) != ERR_OK) {
        strncpy(g_sys.socket.state, "SendErr", sizeof(g_sys.socket.state));
        g_sys.socket.is_sending = 0;
        return;
    }

    // 等待发送完成或超时（轮询 lwIP，对应 Python sock.sendall + sock.close）
    uint32_t t0 = to_ms_since_boot(get_absolute_time());
    while (s_tcp_state == TCP_STATE_CONNECTING || s_tcp_state == TCP_STATE_CONNECTED) {
        cyw43_arch_poll();
        if (to_ms_since_boot(get_absolute_time()) - t0 > 5000) {
            s_tcp_state = TCP_STATE_ERROR;
            break;
        }
    }

    if (s_pcb) { tcp_close(s_pcb); s_pcb = NULL; }

    if (s_tcp_state == TCP_STATE_SENT) {
        strncpy(g_sys.socket.state, "SendOK ", sizeof(g_sys.socket.state));
    } else {
        strncpy(g_sys.socket.state, "SendErr", sizeof(g_sys.socket.state));
    }
    g_sys.socket.is_sending = 0;
    s_tcp_state = TCP_STATE_IDLE;
}

// =========================================================
// socket_send_inspection() — 巡检发送 + 等待服务器响应
// 使用独立状态机（RAW TCP），兼容 NO_SYS=1 / LWIP_SOCKET=0
// =========================================================

typedef enum {
    INS_IDLE,
    INS_CONNECTING,
    INS_SENT,
    INS_RECEIVED,
    INS_ERROR,
} InsState;

static volatile InsState  s_ins_state   = INS_IDLE;
static struct tcp_pcb    *s_ins_pcb     = NULL;
static char               s_ins_json[256];
static char               s_ins_rxbuf[512];
static int                s_ins_rxlen   = 0;
static float              s_ins_opc_tmp = 0.0f;

// 从 JSON 字符串中解析 "opc_temperature" 数值
static bool parse_opc_temperature(const char *json, float *out) {
    const char *key = "\"opc_temperature\"";
    const char *p = strstr(json, key);
    if (!p) return false;
    p += strlen(key);
    while (*p == ' ' || *p == ':') p++;
    char *end;
    float v = strtof(p, &end);
    if (end == p) return false;
    *out = v;
    return true;
}

static err_t ins_recv_cb(void *arg, struct tcp_pcb *pcb, struct pbuf *pb, err_t err) {
    (void)arg;
    if (!pb || err != ERR_OK) {
        printf("ins_recv_cb: pb=NULL or err=%d, rxbuf=[%s]\n", (int)err, s_ins_rxbuf);
        // 尝试从已收到的数据里解析
        if (parse_opc_temperature(s_ins_rxbuf, &s_ins_opc_tmp)) {
            s_ins_state = INS_RECEIVED;
        } else {
            s_ins_state = INS_ERROR;
        }
        return ERR_OK;
    }
    int space = (int)sizeof(s_ins_rxbuf) - s_ins_rxlen - 1;
    int copy_len = (pb->tot_len < (uint16_t)space) ? (int)pb->tot_len : space;
    if (copy_len > 0) {
        pbuf_copy_partial(pb, s_ins_rxbuf + s_ins_rxlen, (uint16_t)copy_len, 0);
        s_ins_rxlen += copy_len;
        s_ins_rxbuf[s_ins_rxlen] = '\0';
    }
    tcp_recved(pcb, pb->tot_len);
    pbuf_free(pb);
    printf("ins_recv: buf=[%s]\n", s_ins_rxbuf);
    if (parse_opc_temperature(s_ins_rxbuf, &s_ins_opc_tmp)) {
        s_ins_state = INS_RECEIVED;
    }
    return ERR_OK;
}

static err_t ins_connected_cb(void *arg, struct tcp_pcb *pcb, err_t err) {
    (void)arg;
    if (err != ERR_OK) { s_ins_state = INS_ERROR; return err; }
    tcp_recv(pcb, ins_recv_cb);
    int len = (int)strlen(s_ins_json);
    tcp_write(pcb, s_ins_json, (uint16_t)len, TCP_WRITE_FLAG_COPY);
    tcp_output(pcb);
    s_ins_state = INS_SENT;
    return ERR_OK;
}

static void ins_err_cb(void *arg, err_t err) {
    (void)arg;
    printf("ins_err_cb: err=%d state=%d\n", (int)err, (int)s_ins_state);
    s_ins_pcb   = NULL;
    s_ins_state = INS_ERROR;
}

static void get_position_str(char *buf, int buflen) {
    int slot_display = (g_sys.luwei_slot - 1) * 2 + 1;
    snprintf(buf, buflen, "%d-%02d", g_sys.luwei_rack, slot_display);
}

bool socket_send_inspection() {
    printf("send_inspection start, server_count=%d, server_profiles[0].ip=%s\n",
           g_sys.server_count, g_sys.server_profiles[0].ip);

    // 生成并锁定炉位字符串
    char pos[16];
    get_position_str(pos, sizeof(pos));
    strncpy(g_sys.socket.locked_position, pos, sizeof(g_sys.socket.locked_position));

    // 构造 JSON
    snprintf(s_ins_json, sizeof(s_ins_json),
             "{\"command\":\"start_inspection\",\"position\":\"%s\",\"measured_speed\":%.2f}",
             pos, (double)g_sys.adc.speed);

    // 逐台服务器轮询（从上次成功的服务器开始）
    for (int si = 0; si < g_sys.server_count; si++) {
        int idx = (g_sys.socket.server_index + si) % g_sys.server_count;

        ip_addr_t srv_addr;
        if (!ipaddr_aton(g_sys.server_profiles[idx].ip, &srv_addr)) continue;

        s_ins_rxlen    = 0;
        s_ins_rxbuf[0] = '\0';
        s_ins_opc_tmp  = 0.0f;
        s_ins_state    = INS_CONNECTING;

        s_ins_pcb = tcp_new_ip_type(IPADDR_TYPE_V4);
        if (!s_ins_pcb) continue;

        tcp_err(s_ins_pcb, ins_err_cb);

        if (tcp_connect(s_ins_pcb, &srv_addr,
                        (u16_t)g_sys.server_profiles[idx].port,
                        ins_connected_cb) != ERR_OK) {
            tcp_close(s_ins_pcb);
            s_ins_pcb = NULL;
            s_ins_state = INS_IDLE;
            continue;
        }

        // 轮询等待接收或超时
        uint32_t t0 = to_ms_since_boot(get_absolute_time());
        int timeout_ms = g_sys.server_profiles[idx].timeout_ms;
        while (s_ins_state == INS_CONNECTING || s_ins_state == INS_SENT) {
            cyw43_arch_poll();
            if ((int)(to_ms_since_boot(get_absolute_time()) - t0) > timeout_ms) {
                s_ins_state = INS_ERROR;
                break;
            }
        }

        if (s_ins_pcb) { tcp_close(s_ins_pcb); s_ins_pcb = NULL; }

        if (s_ins_state == INS_RECEIVED) {
            g_sys.socket.opc_temp      = s_ins_opc_tmp;
            g_sys.socket.is_correcting = 1;
            g_sys.socket.is_sending    = 0;
            g_sys.socket.server_index  = idx;
            strncpy(g_sys.socket.state, "SendOK ", sizeof(g_sys.socket.state));
            s_ins_state = INS_IDLE;
            return true;
        }
        s_ins_state = INS_IDLE;
    }

    strncpy(g_sys.socket.state, "SendErr", sizeof(g_sys.socket.state));
    g_sys.socket.is_correcting = 0;
    g_sys.socket.is_sending = 0;
    absolute_time_t t_end = make_timeout_time_ms(2000);
    while (!time_reached(t_end)) { sleep_ms(10); }
    {
        int link = cyw43_tcpip_link_status(&cyw43_state, CYW43_ITF_STA);
        if (link == CYW43_LINK_UP || link == CYW43_LINK_NOIP) {
            strncpy(g_sys.socket.state, "Online ", sizeof(g_sys.socket.state));
        } else {
            strncpy(g_sys.socket.state, "Offline", sizeof(g_sys.socket.state));
        }
    }
    return false;
}

// =========================================================
// socket_send_correction() — 校正数据发送
// 使用独立状态机（RAW TCP），兼容 NO_SYS=1 / LWIP_SOCKET=0
// =========================================================

typedef enum {
    CORR_IDLE,
    CORR_CONNECTING,
    CORR_SENT,
    CORR_ERROR,
} CorrState;

static volatile CorrState s_corr_state = CORR_IDLE;
static struct tcp_pcb    *s_corr_pcb   = NULL;
static char               s_corr_json[256];

static err_t corr_connected_cb(void *arg, struct tcp_pcb *pcb, err_t err) {
    (void)arg;
    if (err != ERR_OK) { s_corr_state = CORR_ERROR; return err; }
    int len = (int)strlen(s_corr_json);
    tcp_write(pcb, s_corr_json, (uint16_t)len, TCP_WRITE_FLAG_COPY);
    tcp_output(pcb);
    s_corr_state = CORR_SENT;
    return ERR_OK;
}

static void corr_err_cb(void *arg, err_t err) {
    (void)arg; (void)err;
    s_corr_pcb   = NULL;
    s_corr_state = CORR_ERROR;
}

void socket_send_correction() {
    // 计算温度偏差
    float temperature_deviation = g_sys.adc.speed - g_sys.socket.opc_temp;

    // 构造 JSON
    snprintf(s_corr_json, sizeof(s_corr_json),
             "{\"command\":\"send_correction_data\",\"position\":\"%s\",\"temperature_deviation\":%.2f,\"is_corrected\":%s}",
             g_sys.socket.locked_position,
             (double)temperature_deviation,
             g_sys.socket.is_corrected ? "true" : "false");

    // 逐台服务器轮询（从上次成功的服务器开始）
    for (int si = 0; si < g_sys.server_count; si++) {
        int idx = (g_sys.socket.server_index + si) % g_sys.server_count;

        ip_addr_t srv_addr;
        if (!ipaddr_aton(g_sys.server_profiles[idx].ip, &srv_addr)) continue;

        s_corr_state = CORR_CONNECTING;

        s_corr_pcb = tcp_new_ip_type(IPADDR_TYPE_V4);
        if (!s_corr_pcb) continue;

        tcp_err(s_corr_pcb, corr_err_cb);

        if (tcp_connect(s_corr_pcb, &srv_addr,
                        (u16_t)g_sys.server_profiles[idx].port,
                        corr_connected_cb) != ERR_OK) {
            tcp_close(s_corr_pcb);
            s_corr_pcb = NULL;
            s_corr_state = CORR_IDLE;
            continue;
        }

        // 轮询等待发送完成或超时
        uint32_t t0 = to_ms_since_boot(get_absolute_time());
        int timeout_ms = g_sys.server_profiles[idx].timeout_ms;
        while (s_corr_state == CORR_CONNECTING) {
            cyw43_arch_poll();
            if ((int)(to_ms_since_boot(get_absolute_time()) - t0) > timeout_ms) {
                s_corr_state = CORR_ERROR;
                break;
            }
        }

        if (s_corr_pcb) { tcp_close(s_corr_pcb); s_corr_pcb = NULL; }

        if (s_corr_state == CORR_SENT) {
            // 成功
            g_sys.socket.is_sending = 0;
            if (g_sys.socket.is_corrected) {
                strncpy(g_sys.socket.state, "MovOK! ", sizeof(g_sys.socket.state));
            } else {
                strncpy(g_sys.socket.state, "Skipped", sizeof(g_sys.socket.state));
            }
            g_sys.socket.is_correcting = 0;
            absolute_time_t t_end = make_timeout_time_ms(2000);
            while (!time_reached(t_end)) { sleep_ms(10); }
            {
                int link = cyw43_tcpip_link_status(&cyw43_state, CYW43_ITF_STA);
                if (link == CYW43_LINK_UP || link == CYW43_LINK_NOIP) {
                    strncpy(g_sys.socket.state, "Online ", sizeof(g_sys.socket.state));
                } else {
                    strncpy(g_sys.socket.state, "Offline", sizeof(g_sys.socket.state));
                }
            }
            s_corr_state = CORR_IDLE;
            return;
        }
        s_corr_state = CORR_IDLE;
    }

    // 失败
    g_sys.socket.is_sending = 0;
    strncpy(g_sys.socket.state, "CorrErr", sizeof(g_sys.socket.state));
    g_sys.socket.is_correcting = 0;
    absolute_time_t t_end = make_timeout_time_ms(2000);
    while (!time_reached(t_end)) { sleep_ms(10); }
    {
        int link = cyw43_tcpip_link_status(&cyw43_state, CYW43_ITF_STA);
        if (link == CYW43_LINK_UP || link == CYW43_LINK_NOIP) {
            strncpy(g_sys.socket.state, "Online ", sizeof(g_sys.socket.state));
        } else {
            strncpy(g_sys.socket.state, "Offline", sizeof(g_sys.socket.state));
        }
    }
}
