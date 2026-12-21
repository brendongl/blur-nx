/*
 * blur-nx Switch 1 (2026-12-21): a guarded, docked-only CPU (and optional GPU) clock request
 * made by the game itself through clkrst (the same idea as per-game clock tools, inside the game's process).
 *
 * Why in the game: a launcher that set 1785 MHz before chain-loading the NRO was measured on a Switch 1; the rate held in
 * the launcher and was back at 1020 MHz by the game's first profile line. So the request has to live in the running
 * process, and it is re-checked every second because the system re-applies its own clocks on focus, mode and
 * performance changes (and the game's own FastLoad boost returns to Normal after a blocking shader compile).
 *
 * The request is made only while ALL of these hold, and the rates read before it are restored otherwise:
 *   - TV mode (AppletOperationMode_Console) and the game in focus,
 *   - the charger reports full power (PsmChargerType_EnoughPower), battery at or above the floor,
 *   - a valid SoC temperature: at the limit the CPU request steps down a ladder (1785, 1683, 1581, 1428, 1224 MHz)
 *     one step at a time (at most one step every 4 s) instead of falling to the stock clock, and steps back up after
 *     20 s at least 3 degrees below the limit; at limit + 3 degrees, or past the ladder's end, back to stock until
 *     6 degrees below the limit (2026-12-21: the binary guard cost ~30 s at ~20 fps in long 4P races).
 *   - the game is busy (2026-12-21): the system core's idle share below 30 % over a second turns the request on,
 *     above 50 % for 10 s in a row turns it off, so menus and loading screens (64 % idle at 1785 MHz, 30 fps
 *     anyway) do not heat the SoC before a race ("load=0" in boost.txt: always on, as before).
 * No voltage, memory or system-wide change; nothing persists after exit (the system restores its clocks).
 *
 * Files beside the NRO (sdmc:/switch/blur-nx/):
 *   no-docked-boost.flag   no request while it exists (checked every 5 s; deleting it turns the boost back on)
 *   boost.txt              "cpu=1785 gpu=0 temp=70 battery=50" (MHz, MHz, deg C, percent; any subset; 0 = stock;
 *                          a gpu rate below the stock 768 holds the GPU there while boosted, for heat)
 * Log: logs/boost.log (state changes, and a status line every 60 s).
 */
#include <switch.h>

#include <cstdarg>
#include <cstdio>
#include <cstring>

extern "C" bool RexSwitchCoreIdleSample(int core, unsigned long long* idle_ticks, unsigned long long* at_ticks);

namespace {

constexpr const char* kDir = "sdmc:/switch/blur-nx";
enum { kCpu, kGpu, kParts };
const PcvModuleId kModule[kParts] = {PcvModuleId_CpuBus, PcvModuleId_GPU};
const char* const kName[kParts] = {"cpu", "gpu"};

Thread g_thread;
volatile bool g_quit = false;
u32 g_target[kParts] = {1785000000u, 0};
u32 g_stock[kParts] = {0, 0};
bool g_raised[kParts] = {false, false};
float g_limit = 70.0f;
int g_floor = 50;
bool g_cooling = false;
// The load gate: the system core's idle share, read from the perf sampler's record (threading_switch.cpp).
bool g_load_gate = true;
bool g_busy = false;
int g_quiet_s = 0;
unsigned long long g_idle0 = 0, g_at0 = 0;
// The thermal ladder (MHz), applied to the CPU target; g_step is the current rung, g_ladder = false keeps the old
// binary guard ("ladder=0" in boost.txt).
const u32 kLadder[] = {1785, 1683, 1581, 1428, 1224};
constexpr int kRungs = int(sizeof(kLadder) / sizeof(kLadder[0]));
int g_step = 0;
bool g_ladder = true;
u64 g_step_ms = 0;
FILE* g_log = nullptr;

void Say(const char* fmt, ...) {
  if (!g_log) return;
  u64 ms = armTicksToNs(armGetSystemTick()) / 1000000ULL;
  std::fprintf(g_log, "[%llu.%03llu] ", (unsigned long long)(ms / 1000), (unsigned long long)(ms % 1000));
  va_list ap;
  va_start(ap, fmt);
  std::vfprintf(g_log, fmt, ap);
  va_end(ap);
  std::fputc('\n', g_log);
  std::fflush(g_log);
}

u32 Rate(int part) {
  ClkrstSession s;
  u32 hz = 0;
  if (R_SUCCEEDED(clkrstOpenSession(&s, kModule[part], 3))) {
    if (R_FAILED(clkrstGetClockRate(&s, &hz))) hz = 0;
    clkrstCloseSession(&s);
  }
  return hz;
}

u32 Supported(ClkrstSession* s, u32 hz) {
  PcvClockRatesListType kind;
  s32 count = 0;
  u32 rates[64], best = 0;
  if (R_FAILED(clkrstGetPossibleClockRates(s, rates, 64, &kind, &count)) || count < 1 || count > 64) return 0;
  if (kind == PcvClockRatesListType_Range) return count == 2 && rates[0] <= hz && hz <= rates[1] ? hz : 0;
  for (int i = 0; i < count; i++)
    if (rates[i] <= hz + 500000 && rates[i] > best) best = rates[i];
  return best;
}

float Soc(TsSession* ts, bool ts_ok) {
  float deg = 0;
  if (ts_ok && R_SUCCEEDED(tsSessionGetTemperature(ts, &deg)) && deg > 0 && deg < 140) return deg;
  return -1;
}

void Set(int part, bool want, float soc) {
  if (!g_target[part]) return;
  ClkrstSession s;
  if (R_FAILED(clkrstOpenSession(&s, kModule[part], 3))) return;
  u32 before = 0, after = 0, request = 0;
  clkrstGetClockRate(&s, &before);
  if (want) {
    u32 target = g_target[part];
    if (part == kCpu && g_ladder) {
      const u32 rung = kLadder[g_step < kRungs ? g_step : kRungs - 1] * 1000000u;
      if (rung < target) target = rung;
    }
    const u32 hz = Supported(&s, target);
    // P (2026-12-21): the GPU may also be held BELOW its stock rate while boosted ("gpu=614" in boost.txt: less SoC
    // heat when the GPU has room, as in 4P at 720p: ~23 of 33 ms a frame at 768 MHz); restored with the CPU's.
    if (hz && (before < hz || (before > hz && (part == kGpu || (g_raised[part] && hz >= g_stock[part]))))) {
      if (!g_raised[part]) g_stock[part] = before;  // the rate before our first request
      request = hz;
    }
  } else if (g_raised[part] && g_stock[part] && before != g_stock[part]) {
    request = g_stock[part];
  }
  Result rc = 0;
  if (request) {
    rc = clkrstSetClockRate(&s, request);
    clkrstGetClockRate(&s, &after);
    Say("%s want=%d before=%u request=%u rc=%x after=%u soc_c=%.1f", kName[part], want, before / 1000000,
        request / 1000000, rc, after / 1000000, soc);
  }
  clkrstCloseSession(&s);
  if (want) g_raised[part] = g_raised[part] || (request && R_SUCCEEDED(rc));
  else if (!request || R_SUCCEEDED(rc)) g_raised[part] = false;
}

void Main(void*) {
  char path[128];
  std::snprintf(path, sizeof(path), "%s/logs/boost.log", kDir);
  g_log = std::fopen(path, "w");
  char flag_path[128];
  std::snprintf(flag_path, sizeof(flag_path), "%s/no-docked-boost.flag", kDir);
  int flag_check = 0;
  bool enabled = true;
  if (FILE* f = std::fopen(flag_path, "rb")) {
    std::fclose(f);
    enabled = false;
  }
  std::snprintf(path, sizeof(path), "%s/boost.txt", kDir);
  if (FILE* f = std::fopen(path, "rb")) {
    char t[160] = {0};
    std::fread(t, 1, sizeof(t) - 1, f);
    std::fclose(f);
    unsigned v;
    const char* p;
    if ((p = std::strstr(t, "cpu=")) && std::sscanf(p + 4, "%u", &v) == 1 && v <= 1785) g_target[kCpu] = v * 1000000u;
    if ((p = std::strstr(t, "gpu=")) && std::sscanf(p + 4, "%u", &v) == 1 && v <= 921 && (v == 0 || v >= 307))
      g_target[kGpu] = v * 1000000u + (v == 921 ? 600000u : 0);
    if ((p = std::strstr(t, "temp=")) && std::sscanf(p + 5, "%u", &v) == 1 && v >= 50 && v <= 80) g_limit = float(v);
    if ((p = std::strstr(t, "battery=")) && std::sscanf(p + 8, "%u", &v) == 1 && v <= 100) g_floor = int(v);
    if ((p = std::strstr(t, "ladder=")) && std::sscanf(p + 7, "%u", &v) == 1) g_ladder = v != 0;
    if ((p = std::strstr(t, "load=")) && std::sscanf(p + 5, "%u", &v) == 1) g_load_gate = v != 0;
  }
  const bool clk_ok = R_SUCCEEDED(clkrstInitialize());
  TsSession ts;
  bool ts_ok = false;
  if (hosversionAtLeast(10, 0, 0) && R_SUCCEEDED(tsInitialize())) {
    ts_ok = R_SUCCEEDED(tsOpenSession(&ts, TsDeviceCode_LocationExternal));
    if (!ts_ok) tsExit();
  }
  const bool psm_ok = R_SUCCEEDED(psmInitialize());
  enabled = enabled && clk_ok && ts_ok && psm_ok && (g_target[kCpu] || g_target[kGpu]);
  Say("docked boost: enabled=%d target cpu=%u gpu=%u limit_c=%.0f battery>=%d clkrst=%d ts=%d psm=%d ladder=%d load=%d",
      enabled, g_target[kCpu] / 1000000, g_target[kGpu] / 1000000, g_limit, g_floor, clk_ok, ts_ok, psm_ok, g_ladder,
      g_load_gate);
  int last = -1, n = 0;
  // Let the start (shader cache, the first loads with the system's own boost) settle first.
  for (int i = 0; i < 100 && !g_quit; i++) svcSleepThread(100000000ULL);
  while (!g_quit) {
    bool want = false;
    float soc = Soc(&ts, ts_ok);
    // 2026-12-21: the flag is looked at every 5 s, so a run can be A/B'd live (upload or delete it).
    if (clk_ok && ts_ok && psm_ok && (g_target[kCpu] || g_target[kGpu]) && ++flag_check >= 5) {
      flag_check = 0;
      FILE* f = std::fopen(flag_path, "rb");
      const bool now = f == nullptr;
      if (f) std::fclose(f);
      if (now != enabled) {
        Say("no-docked-boost.flag %s: boost %s", now ? "removed" : "present", now ? "on" : "off");
        enabled = now;
        last = -1;
        if (!enabled)
          for (int part = 0; part < kParts; part++) Set(part, false, soc);
      }
    }
    if (enabled) {
      PsmChargerType chg = PsmChargerType_Unconnected;
      u32 pct = 0;
      const bool power = R_SUCCEEDED(psmGetChargerType(&chg)) && chg == PsmChargerType_EnoughPower &&
                         R_SUCCEEDED(psmGetBatteryChargePercentage(&pct)) && int(pct) >= g_floor;
      const bool docked = appletGetOperationMode() == AppletOperationMode_Console;
      const bool focus = appletGetFocusState() == AppletFocusState_InFocus;
      const u64 now_ms = armTicksToNs(armGetSystemTick()) / 1000000ULL;
      if (g_ladder) {
        if (soc >= g_limit + 3.0f) g_cooling = true;
        else if (soc >= g_limit && !g_cooling && now_ms - g_step_ms >= 4000) {
          if (++g_step >= kRungs) {
            g_step = kRungs - 1;
            g_cooling = true;
          }
          g_step_ms = now_ms;
          Say("thermal ladder: soc_c=%.1f, step down to %u MHz%s", soc, kLadder[g_step], g_cooling ? " (stock)" : "");
        } else if (g_cooling && soc >= 0 && soc < g_limit - 6.0f) {
          g_cooling = false;
          g_step = 2;  // back at 1581 MHz after a full stop, then up a rung every 20 s while cool
          g_step_ms = now_ms;
        } else if (!g_cooling && g_step > 0 && soc >= 0 && soc < g_limit - 3.0f && now_ms - g_step_ms >= 20000) {
          --g_step;
          g_step_ms = now_ms;
          Say("thermal ladder: soc_c=%.1f, step up to %u MHz", soc, kLadder[g_step]);
        }
      } else {
        if (soc >= g_limit) g_cooling = true;
        else if (soc >= 0 && soc < g_limit - 6.0f) g_cooling = false;
      }
      if (g_load_gate) {
        unsigned long long idle = 0, at = 0;
        if (RexSwitchCoreIdleSample(3, &idle, &at) && at > g_at0) {
          if (g_at0) {
            const double share = double(idle - g_idle0) / double(at - g_at0);
            if (share < 0.30) {
              if (!g_busy) Say("load gate: core 3 idle %.0f %%: busy", share * 100.0);
              g_busy = true;
              g_quiet_s = 0;
            } else if (share > 0.50 && g_busy && ++g_quiet_s >= 10) {
              Say("load gate: core 3 idle %.0f %% for 10 s: quiet", share * 100.0);
              g_busy = false;
            } else if (share <= 0.50) {
              g_quiet_s = 0;
            }
          }
          g_idle0 = idle;
          g_at0 = at;
        }
      }
      want = power && docked && focus && soc >= 0 && !g_cooling && (!g_load_gate || g_busy);
      if (int(want) != last || ++n >= 60) {
        Say("state want=%d docked=%d focus=%d charger=%d pct=%u soc_c=%.1f cooling=%d cpu=%u gpu=%u", want, docked,
            focus, int(chg), pct, soc, g_cooling, Rate(kCpu) / 1000000, Rate(kGpu) / 1000000);
        last = want;
        n = 0;
      }
      for (int part = 0; part < kParts; part++) Set(part, want, soc);
    }
    for (int i = 0; i < 10 && !g_quit; i++) svcSleepThread(100000000ULL);
  }
  for (int part = 0; part < kParts; part++) Set(part, false, Soc(&ts, ts_ok));
  if (psm_ok) psmExit();
  if (ts_ok) {
    tsSessionClose(&ts);
    tsExit();
  }
  if (clk_ok) clkrstExit();
  if (g_log) std::fclose(g_log);
}

struct Starter {
  bool started = false;
  Starter() {
    // Lowest application priority on the system core (3): one clkrst read a second, nothing on a game core.
    if (R_SUCCEEDED(threadCreate(&g_thread, Main, nullptr, nullptr, 0x10000, 0x3B, -2))) {
      started = R_SUCCEEDED(threadStart(&g_thread));
    }
  }
  ~Starter() {
    if (!started) return;
    g_quit = true;
    threadWaitForExit(&g_thread);
    threadClose(&g_thread);
  }
} g_starter;

}  // namespace
