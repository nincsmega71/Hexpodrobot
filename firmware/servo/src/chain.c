/*
 * Lánc-protokoll (WS2812-szerű, visszatérő ággal) – lásd docs/lanc-protokoll.md
 *
 * Minden bájt a DATA BE (PD6, RX) lábon érkezik, és szinte azonnal továbbmegy
 * a DATA KI (PD5, TX) lábon a következő modulnak. Közben a modul:
 *   - MOVE keretből kiveszi az első parancsot, és a keret végére fűzi az állapotát,
 *   - REG keretnél, ha ő a cél (HOP = 0), végrehajtja és hozzáfűzi a választ,
 *   - ENUM keretnél eggyel növeli a számlálót, és megjegyzi a helyét.
 * A fejléc mezőit és az ellenőrzőösszeget minden modul újraszámolja. Ha a bejövő
 * keret hibás volt, szándékosan hibás összeget küld tovább, így a hiba nem tűnik el.
 *
 * Keret:   A5  TYPE  [fejléc]  [törzs]  CHK
 * CHK = ~(TYPE + fejléc + törzs) & 0xFF   (az A5 nem számít bele)
 */
#include "ch32v00x.h"
#include "config.h"
#include "regs.h"
#include "hw.h"
#include "control.h"
#include "chain.h"

volatile uint8_t  chain_frames_seen = 0;
volatile uint8_t  chain_last_bad    = 0;
volatile uint8_t  chain_identify    = 0;
volatile uint16_t chain_config_ms   = 0xFFFF;

/* ---- kimeneti FIFO ---------------------------------------------------- */
#define TXQ 128
static volatile uint8_t  txq[TXQ];
static volatile uint8_t  tx_head, tx_tail;
static uint8_t osum;

static void put_raw(uint8_t b)
{
    uint8_t n = (uint8_t)((tx_head + 1) % TXQ);
    if (n == tx_tail) return;                  /* tele: nem fordulhat elő, ha a sebesség egyezik */
    txq[tx_head] = b;
    tx_head = n;
    USART_ITConfig(USART1, USART_IT_TXE, ENABLE);
}

static void out(uint8_t b)       { osum += b; put_raw(b); }   /* összegbe számít */
static void out_chk(uint8_t bad) { put_raw((uint8_t)(~osum ^ (bad ? 0x5A : 0))); }

/* ---- vételi állapotgép ------------------------------------------------ */
enum {
    S_SYNC, S_TYPE,
    S_M_NC, S_M_NS, S_M_CMD, S_M_FWD, S_M_CHK,
    S_R_HOP, S_R_OP, S_R_ADDR, S_R_LEN, S_R_DATA, S_R_RESP, S_R_RFWD, S_R_CHK, S_R_TCHK,
    S_E_CNT, S_E_CHK
};

static uint8_t  st = S_SYNC, isum;
static volatile uint8_t rx_idle_ms;
/* MOVE */
static uint8_t  m_take, m_i, m_cmd[MOVE_CMD_LEN];
static uint16_t m_fwd;
/* REG */
static uint8_t  r_target, r_all, r_op, r_addr, r_len, r_i, r_resp, r_data[REG_MAX_LEN];
static uint16_t r_cnt;
/* ENUM */
static uint8_t  e_idx;

static void status_out(void)
{
    uint8_t s[MOVE_STAT_LEN];
    s[0] = regs[REG_PRESENT_POS];      s[1] = regs[REG_PRESENT_POS + 1];
    s[2] = regs[REG_PRESENT_CURRENT];  s[3] = regs[REG_PRESENT_CURRENT + 1];
    s[4] = regs[REG_VOLTAGE];
    s[5] = regs[REG_TEMPERATURE];
    s[6] = regs[REG_ERROR];
    s[7] = (uint8_t)((regs[REG_MOVING] ? SI_MOVING : 0) |
                     (regs[REG_TORQUE_ENABLE] ? SI_TORQUE : 0) |
                     (chain_last_bad ? SI_PREV_BAD : 0) |
                     (control_warn ? SI_WARN : 0) |
                     (m_take ? 0 : SI_NO_CMD));
    for (uint8_t i = 0; i < MOVE_STAT_LEN; i++) out(s[i]);
}

static void frame_done(uint8_t ok)
{
    chain_frames_seen = 1;
    chain_last_bad = !ok;
    if (ok) control_frame_idle_ms = 0;
    st = S_SYNC;
}

static void apply_move(void)
{
    uint8_t  f    = m_cmd[0];
    uint16_t pos  = (uint16_t)(m_cmd[1] | (m_cmd[2] << 8));
    uint16_t time = (uint16_t)(m_cmd[3] | (m_cmd[4] << 8));

    if (f & MF_CLEAR_ERR) control_clear_errors();
    chain_identify = (f & MF_IDENTIFY) ? 1 : 0;
    if (regs_get16(REG_GOAL_POS) != pos || regs_get16(REG_MOVE_TIME) != time) {
        regs_set16(REG_GOAL_POS, pos);
        regs_set16(REG_MOVE_TIME, time);
        control_goal_changed = 1;
    }
    regs[REG_TORQUE_ENABLE] = ((f & MF_TORQUE) && !control_err_latched) ? 1 : 0;
}

static void rx_byte(uint8_t b)
{
    rx_idle_ms = 0;
    switch (st) {
    case S_SYNC:
        if (b == CHAIN_SYNC) { put_raw(b); osum = 0; isum = 0; st = S_TYPE; }
        break;
    case S_TYPE:
        isum += b; out(b);
        if      (b == FRAME_MOVE) st = S_M_NC;
        else if (b == FRAME_REG)  st = S_R_HOP;
        else if (b == FRAME_ENUM) st = S_E_CNT;
        else st = S_SYNC;                       /* ismeretlen: a lánc vége időtúllépéssel eldobja */
        break;

    /* ---- MOVE: NC NS [NC x parancs] [NS x állapot] CHK ---- */
    case S_M_NC:
        isum += b;
        m_take = b ? 1 : 0;
        m_fwd  = (uint16_t)(b ? (b - 1) * MOVE_CMD_LEN : 0);
        out((uint8_t)(b ? b - 1 : 0));
        st = S_M_NS;
        break;
    case S_M_NS:
        isum += b;
        out((uint8_t)(b < 255 ? b + 1 : 255));
        m_fwd += (uint16_t)b * MOVE_STAT_LEN;
        m_i = 0;
        st = m_take ? S_M_CMD : (m_fwd ? S_M_FWD : S_M_CHK);
        break;
    case S_M_CMD:
        isum += b;
        m_cmd[m_i++] = b;
        if (m_i == MOVE_CMD_LEN) st = m_fwd ? S_M_FWD : S_M_CHK;
        break;
    case S_M_FWD:
        isum += b; out(b);
        if (--m_fwd == 0) st = S_M_CHK;
        break;
    case S_M_CHK: {
        uint8_t ok = ((uint8_t)~isum == b);
        if (ok && m_take) apply_move();
        frame_done(ok);
        status_out();
        out_chk(!ok);
        break;
    }

    /* ---- REG: HOP OP ADDR LEN [adat] RESP [ERR + adat] CHK ---- */
    case S_R_HOP:
        isum += b;
        r_target = (b == 0);
        r_all    = (b == HOP_ALL);
        out(r_target ? HOP_DONE : (b >= HOP_ALL ? b : (uint8_t)(b - 1)));
        st = S_R_OP;
        break;
    case S_R_OP:   isum += b; out(b); r_op = b;   st = S_R_ADDR; break;
    case S_R_ADDR: isum += b; out(b); r_addr = b; st = S_R_LEN;  break;
    case S_R_LEN:
        isum += b; out(b); r_len = b; r_i = 0;
        r_cnt = (r_op == 1) ? b : 0;
        st = r_cnt ? S_R_DATA : S_R_RESP;
        break;
    case S_R_DATA:
        isum += b; out(b);
        if (r_i < REG_MAX_LEN) r_data[r_i] = b;
        r_i++;
        if (--r_cnt == 0) st = S_R_RESP;
        break;
    case S_R_RESP:
        isum += b; r_resp = b;
        if (r_target && b == 0) { st = S_R_TCHK; break; }   /* a válasz a CHK után megy */
        out(b);
        r_cnt = b ? (uint16_t)(1 + (r_op == 0 ? r_len : 0)) : 0;
        st = r_cnt ? S_R_RFWD : S_R_CHK;
        break;
    case S_R_RFWD:
        isum += b; out(b);
        if (--r_cnt == 0) st = S_R_CHK;
        break;
    case S_R_CHK: {
        uint8_t ok = ((uint8_t)~isum == b);
        if (ok && r_all && r_op == 1 && r_len <= REG_MAX_LEN) regs_write(r_addr, r_data, r_len);
        frame_done(ok);
        out_chk(!ok);
        break;
    }
    case S_R_TCHK: {                            /* ez a modul a cél */
        uint8_t ok = ((uint8_t)~isum == b);
        uint8_t err = 0;
        if (!ok) err = ERR_CHECKSUM;
        else if (r_len == 0 || r_len > REG_MAX_LEN || (uint16_t)r_addr + r_len > REG_COUNT) err = ERR_RANGE;
        else if (r_op == 1) err = regs_write(r_addr, r_data, r_len);
        else if (r_op != 0) err = ERR_INSTRUCTION;
        out(1);
        out(err);
        if (r_op == 0)
            for (uint8_t i = 0; i < r_len; i++)
                out((err || (uint16_t)r_addr + i >= REG_COUNT) ? 0 : regs[r_addr + i]);
        chain_config_ms = 0;
        frame_done(ok);
        out_chk(!ok);
        break;
    }

    /* ---- ENUM: COUNT CHK ---- */
    case S_E_CNT:
        isum += b; e_idx = b;
        out((uint8_t)(b < 255 ? b + 1 : 255));
        st = S_E_CHK;
        break;
    case S_E_CHK: {
        uint8_t ok = ((uint8_t)~isum == b);
        if (ok) regs[REG_CHAIN_INDEX] = e_idx;
        frame_done(ok);
        out_chk(!ok);
        break;
    }
    }
}

void USART1_IRQHandler(void) __attribute__((interrupt));
void USART1_IRQHandler(void)
{
    if (USART_GetITStatus(USART1, USART_IT_RXNE) != RESET) {
        rx_byte((uint8_t)USART_ReceiveData(USART1));
    }
    if (USART_GetFlagStatus(USART1, USART_FLAG_ORE) != RESET) {
        (void)USART_ReceiveData(USART1);
        st = S_SYNC;
    }
    if (USART_GetITStatus(USART1, USART_IT_TXE) != RESET) {
        if (tx_tail != tx_head) {
            USART_SendData(USART1, txq[tx_tail]);
            tx_tail = (uint8_t)((tx_tail + 1) % TXQ);
        } else {
            USART_ITConfig(USART1, USART_IT_TXE, DISABLE);
        }
    }
}

void chain_tick_1ms(void)
{
    if (chain_config_ms < 0xFFFF) chain_config_ms++;
    if (st != S_SYNC && ++rx_idle_ms >= CHAIN_FRAME_TIMEOUT_MS) st = S_SYNC;  /* félbeszakadt keret */
}

void chain_init(void)
{
    hw_uart_init(regs[REG_BAUD] == 1 ? 500000 : CHAIN_BAUD);
}
