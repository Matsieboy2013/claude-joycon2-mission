// Joy-Con 2 Mission Control - stap 1: BLE scanner voor Switch 1 (libnx)
// Doel: kijken of een Switch 1 een Switch 2 Joy-Con (BLE) kan zien.
// Joy-Con 2 adverteert met Nintendo manufacturer data: company ID 0x0553 (bytes 53 05).

#include <switch.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#define MAX_DEV 32
#define LOG_DIR "sdmc:/switch/joycon2-mission"
#define LOG_FILE LOG_DIR "/log.txt"

typedef struct {
    u8 addr[6];
    u8 addr_type;
    s32 rssi;
    bool joycon2;
    u8 mfr_len;
    u8 mfr[20];
    char name[24];
    u32 hits;
} Dev;

static Dev g_devs[MAX_DEV];
static int g_ndev = 0;
static FILE *g_log = NULL;
static bool g_dirty = true;
static bool g_show_all = true;

static u32 g_ev_scan = 0, g_ev_other = 0, g_scan_done = 0;
static Result g_last_poll_rc = 0;
static int g_last_type = -1;

static void hex(char *out, const u8 *in, int n) {
    for (int i = 0; i < n; i++) sprintf(out + i * 2, "%02X", in[i]);
    out[n * 2] = 0;
}

static Dev *find_dev(const u8 *addr) {
    for (int i = 0; i < g_ndev; i++)
        if (memcmp(g_devs[i].addr, addr, 6) == 0) return &g_devs[i];
    return NULL;
}

static void handle_scan_result(const BtdrvBleEventInfo *info) {
    const u8 status = info->scan_result.status;

    if (status == 1) { // scan complete -> opnieuw starten
        g_scan_done++;
        btdrvStartBleScan();
        g_dirty = true;
        return;
    }
    if (status != 2) return; // 2 = nieuw apparaat gevonden

    const u8 *addr = info->scan_result.address.address;
    Dev *d = find_dev(addr);
    bool is_new = false;
    if (!d) {
        if (g_ndev >= MAX_DEV) return;
        d = &g_devs[g_ndev++];
        memset(d, 0, sizeof(*d));
        memcpy(d->addr, addr, 6);
        is_new = true;
    }
    d->addr_type = info->scan_result.ble_addr_type;
    d->rssi = info->scan_result.rssi;
    d->hits++;

    int count = info->scan_result.count;
    if (count > 10) count = 10;

    for (int i = 0; i < count; i++) {
        const BtdrvBleAdvertisement *ad = &info->scan_result.ad_list[i];
        int size = ad->size;
        if (size > 0x1D) size = 0x1D;
        u8 type = (u8)ad->type;

        if (type == 0xFF && size >= 2) { // manufacturer specific data
            d->mfr_len = (u8)(size > (int)sizeof(d->mfr) ? (int)sizeof(d->mfr) : size);
            memcpy(d->mfr, ad->data, d->mfr_len);
            if (ad->data[0] == 0x53 && ad->data[1] == 0x05) d->joycon2 = true; // Nintendo 0x0553
        } else if ((type == 0x08 || type == 0x09) && size > 0) {
            int n = size > (int)sizeof(d->name) - 1 ? (int)sizeof(d->name) - 1 : size;
            memcpy(d->name, ad->data, n);
            d->name[n] = 0;
        }

        if (is_new && g_log) {
            char h[0x1D * 2 + 1];
            hex(h, ad->data, size);
            fprintf(g_log, "NEW %02X:%02X:%02X:%02X:%02X:%02X rssi=%d ad[%d] type=0x%02X size=%d data=%s\n",
                    addr[0], addr[1], addr[2], addr[3], addr[4], addr[5],
                    (int)info->scan_result.rssi, i, type, size, h);
        }
    }
    if (is_new && g_log) fflush(g_log);
    g_dirty = true;
}

static void poll_ble(void) {
    for (int n = 0; n < 32; n++) {
        BtdrvBleEventInfo info;
        BtdrvBleEventType type;
        memset(&info, 0, sizeof(info));

        Result rc = btdrvGetBleManagedEventInfo(&info, sizeof(info), &type);
        if (R_FAILED(rc)) {
            memset(&info, 0, sizeof(info));
            rc = btdrvGetLeHidEventInfo(&info, sizeof(info), &type);
        }
        if (R_FAILED(rc)) {
            g_last_poll_rc = rc;
            break;
        }

        g_last_type = (int)type;
        if ((int)type == 6) { // ScanResult
            g_ev_scan++;
            handle_scan_result(&info);
        } else {
            g_ev_other++;
        }
        g_dirty = true;
    }
}

static void draw(Result rc_init, Result rc_ble, Result rc_en, Result rc_scan) {
    consoleClear();
    printf("\x1b[36m=== Joy-Con 2 Mission Control (stap 1: scanner) ===\x1b[0m\n\n");

    printf("btdrv init : %s (0x%X)\n", R_SUCCEEDED(rc_init) ? "OK" : "FOUT", rc_init);
    printf("BLE init   : %s (0x%X)\n", R_SUCCEEDED(rc_ble) ? "OK" : "FOUT", rc_ble);
    printf("BLE enable : %s (0x%X)\n", R_SUCCEEDED(rc_en) ? "OK" : "FOUT", rc_en);
    printf("Scan start : %s (0x%X)\n", R_SUCCEEDED(rc_scan) ? "OK" : "FOUT", rc_scan);
    printf("Events: scan=%u overig=%u klaar=%u laatste type=%d poll=0x%X\n\n",
           g_ev_scan, g_ev_other, g_scan_done, g_last_type, g_last_poll_rc);

    int jc = 0;
    for (int i = 0; i < g_ndev; i++) if (g_devs[i].joycon2) jc++;
    printf("Gevonden: %d apparaten, \x1b[32m%d Joy-Con 2\x1b[0m\n", g_ndev, jc);
    printf("Houd de SYNC-knop van de Joy-Con 2 ingedrukt zodat hij adverteert.\n\n");

    int shown = 0;
    for (int pass = 0; pass < 2; pass++) {
        for (int i = 0; i < g_ndev && shown < 18; i++) {
            const Dev *d = &g_devs[i];
            if (pass == 0 && !d->joycon2) continue;
            if (pass == 1 && (d->joycon2 || !g_show_all)) continue;
            char h[64];
            hex(h, d->mfr, d->mfr_len > 12 ? 12 : d->mfr_len);
            printf("%s%02X:%02X:%02X:%02X:%02X:%02X %4d dBm %-10.10s %s\x1b[0m\n",
                   d->joycon2 ? "\x1b[32m* " : "  ",
                   d->addr[0], d->addr[1], d->addr[2], d->addr[3], d->addr[4], d->addr[5],
                   (int)d->rssi, d->name, h);
            shown++;
        }
    }

    printf("\n\x1b[33m[A] lijst wissen  [X] scan herstarten  [Y] alles/alleen JC2  [+] stop\x1b[0m\n");
    printf("Log: " LOG_FILE "\n");
    consoleUpdate(NULL);
}

int main(int argc, char **argv) {
    consoleInit(NULL);
    padConfigureInput(1, HidNpadStyleSet_NpadStandard);
    PadState pad;
    padInitializeDefault(&pad);

    mkdir(LOG_DIR, 0777);
    g_log = fopen(LOG_FILE, "a");
    if (g_log) fprintf(g_log, "---- sessie ----\n");

    Event ble_ev;
    bool ev_ok = false;
    Result rc_ble = 0, rc_en = 0, rc_scan = 0;
    Result rc_init = btdrvInitialize();

    if (R_SUCCEEDED(rc_init)) {
        rc_ble = btdrvInitializeBle(&ble_ev);
        ev_ok = R_SUCCEEDED(rc_ble);
        rc_en = btdrvEnableBle();
        btdrvSetBleScanParameter(0x60, 0x30);
        rc_scan = btdrvStartBleScan();
    } else {
        rc_ble = rc_en = rc_scan = rc_init;
    }

    if (g_log) {
        fprintf(g_log, "init=0x%X ble=0x%X enable=0x%X scan=0x%X\n", rc_init, rc_ble, rc_en, rc_scan);
        fflush(g_log);
    }

    while (appletMainLoop()) {
        padUpdate(&pad);
        u64 kd = padGetButtonsDown(&pad);
        if (kd & HidNpadButton_Plus) break;
        if (kd & HidNpadButton_A) { g_ndev = 0; g_dirty = true; }
        if (kd & HidNpadButton_Y) { g_show_all = !g_show_all; g_dirty = true; }
        if (kd & HidNpadButton_X) {
            btdrvStopBleScan();
            rc_scan = btdrvStartBleScan();
            g_dirty = true;
        }

        if (R_SUCCEEDED(rc_init)) {
            if (ev_ok) eventWait(&ble_ev, 50000000ULL);
            else svcSleepThread(50000000ULL);
            poll_ble();
        } else {
            svcSleepThread(50000000ULL);
        }

        if (g_dirty) {
            draw(rc_init, rc_ble, rc_en, rc_scan);
            g_dirty = false;
        }
    }

    if (R_SUCCEEDED(rc_init)) {
        btdrvStopBleScan();
        if (ev_ok) btdrvFinalizeBle();
        btdrvExit();
    }
    if (g_log) fclose(g_log);
    consoleExit(NULL);
    return 0;
}
