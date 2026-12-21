/**
 * @file        input/switch/net_pads_switch.cpp
 * @brief       blur-nx Switch 2 test aid: up to four controllers driven over TCP (input_net_pads_port).
 *
 * The Switch 2 under kaiHEN has one remote controller at most (ns2input's hid:dbg HDLS pad, which the system makes
 * player 2): too few for a four-player split-screen test. With input_net_pads_port > 0 the program listens on that
 * port; a line sets one of the four players' controllers, which then stands in for system pad No<N> in
 * SwitchInputDriver::Poll (connected for the game until "off N"). Off by default (port 0): a test build sets it in
 * its toml. Scripted or virtual pads never count as physical-pad passes.
 *
 * Protocol, one line each, answered "ok ..." or "err ...":
 *   ping
 *   pad N BUTTONS [LX LY RX RY]   N 1-4; BUTTONS "0" or names joined by '+' (A B X Y L R ZL ZR PLUS MINUS UP DOWN
 *                                 LEFT RIGHT LS RS); sticks -1..1 (up positive)
 *   off N                         the controller goes away
 *   state                         which controllers are on
 *
 * @license     BSD 3-Clause License
 */

#include <rex/platform.h>

#if REX_PLATFORM_SWITCH

#include <rex/cvar.h>
#include <rex/logging.h>

#include <arpa/inet.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <string>
#include <thread>

#include <switch.h>

REXCVAR_DEFINE_INT32(input_net_pads_port, 0, "Input",
                     "Test aid: TCP port for up to four network controllers standing in for pads No1-No4 "
                     "(net_pads_switch.cpp; 0 = off)")
    .range(0, 65535)
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);

namespace rex::input::switch_net_pads {
namespace {

struct NetPad {
  bool on = false;
  uint64_t held = 0;
  HidAnalogStickState left{}, right{};
};
std::mutex g_mutex;
NetPad g_pads[4];
std::atomic<bool> g_started{false};

uint64_t ParseButtons(const char* text, bool* ok) {
  static constexpr struct {
    const char* name;
    uint64_t bit;
  } kNames[] = {
      {"A", HidNpadButton_A},         {"B", HidNpadButton_B},         {"X", HidNpadButton_X},
      {"Y", HidNpadButton_Y},         {"L", HidNpadButton_L},         {"R", HidNpadButton_R},
      {"ZL", HidNpadButton_ZL},       {"ZR", HidNpadButton_ZR},       {"PLUS", HidNpadButton_Plus},
      {"MINUS", HidNpadButton_Minus}, {"UP", HidNpadButton_Up},       {"DOWN", HidNpadButton_Down},
      {"LEFT", HidNpadButton_Left},   {"RIGHT", HidNpadButton_Right}, {"LS", HidNpadButton_StickL},
      {"RS", HidNpadButton_StickR},
  };
  *ok = true;
  if (!std::strcmp(text, "0")) return 0;
  uint64_t bits = 0;
  std::string all(text);
  size_t at = 0;
  while (at <= all.size()) {
    size_t plus = all.find('+', at);
    if (plus == std::string::npos) plus = all.size();
    std::string name = all.substr(at, plus - at);
    for (char& c : name) c = char(std::toupper(static_cast<unsigned char>(c)));
    bool found = false;
    for (const auto& n : kNames) {
      if (name == n.name) {
        bits |= n.bit;
        found = true;
      }
    }
    if (!found) *ok = false;
    at = plus + 1;
  }
  return bits;
}

s32 Axis(const char* text) {
  const float v = std::clamp(float(std::atof(text)), -1.0f, 1.0f);
  return s32(std::lround(v * 32767.0f));
}

std::string Handle(char* line) {
  char* argv[8] = {};
  int argc = 0;
  for (char* tok = std::strtok(line, " \t\r"); tok && argc < 8; tok = std::strtok(nullptr, " \t\r")) argv[argc++] = tok;
  if (argc == 0) return "err empty";
  if (!std::strcmp(argv[0], "ping")) return "ok pong net_pads";
  // Test aid: "cvar NAME VALUE" sets a flag at run time (as the console overlay does), e.g. the texture diagnostics.
  if (!std::strcmp(argv[0], "cvar") && argc >= 3)
    return rex::cvar::SetFlagByName(argv[1], argv[2]) ? "ok cvar" : "err cvar";
  if (!std::strcmp(argv[0], "state")) {
    std::lock_guard<std::mutex> lock(g_mutex);
    std::string out = "ok";
    for (int i = 0; i < 4; ++i) out += g_pads[i].on ? " on" : " off";
    return out;
  }
  if ((!std::strcmp(argv[0], "pad") && argc >= 3) || (!std::strcmp(argv[0], "off") && argc >= 2)) {
    const int n = std::atoi(argv[1]);
    if (n < 1 || n > 4) return "err player 1-4";
    std::lock_guard<std::mutex> lock(g_mutex);
    NetPad& p = g_pads[n - 1];
    if (argv[0][0] == 'o') {
      p = NetPad{};
      return "ok off";
    }
    bool ok = false;
    const uint64_t held = ParseButtons(argv[2], &ok);
    if (!ok) return "err buttons";
    p.on = true;
    p.held = held;
    if (argc >= 7) {
      p.left = HidAnalogStickState{Axis(argv[3]), Axis(argv[4])};
      p.right = HidAnalogStickState{Axis(argv[5]), Axis(argv[6])};
    } else {
      p.left = p.right = HidAnalogStickState{};
    }
    return "ok";
  }
  return "err unknown";
}

void Serve(int port) {
  int lfd = -1;
  for (int attempt = 0; attempt < 2 && lfd < 0; ++attempt) {
    lfd = socket(AF_INET, SOCK_STREAM, 0);
    if (lfd < 0 && attempt == 0) socketInitializeDefault();  // the sockets may not be up yet
  }
  if (lfd < 0) {
    REXLOG_WARN("net pads: no socket");
    return;
  }
  int one = 1;
  setsockopt(lfd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one));
  sockaddr_in addr{};
  addr.sin_family = AF_INET;
  addr.sin_port = htons(uint16_t(port));
  addr.sin_addr.s_addr = htonl(INADDR_ANY);
  if (bind(lfd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0 || listen(lfd, 4) != 0) {
    REXLOG_WARN("net pads: cannot listen on :{}", port);
    close(lfd);
    return;
  }
  REXLOG_INFO("net pads: listening on :{} (four controllers for No1-No4)", port);
  for (;;) {
    const int c = accept(lfd, nullptr, nullptr);
    if (c < 0) {
      svcSleepThread(100'000'000);
      continue;
    }
    char line[256];
    size_t len = 0;
    for (;;) {
      pollfd p{c, POLLIN, 0};
      const int pr = poll(&p, 1, 30000);
      if (pr <= 0) break;  // a client silent for 30 s is dropped, so a dead one cannot hold the port
      char ch;
      if (recv(c, &ch, 1, 0) <= 0) break;
      if (ch == '\n' || len == sizeof(line) - 1) {
        line[len] = 0;
        len = 0;
        const std::string reply = Handle(line) + "\n";
        send(c, reply.data(), reply.size(), 0);
      } else {
        line[len++] = ch;
      }
    }
    close(c);
  }
}

}  // namespace

void Start() {
  const int port = REXCVAR_GET(input_net_pads_port);
  if (port <= 0 || g_started.exchange(true)) return;
  // A Horizon thread, not std::thread: detach() throws ENOSYS there (std::terminate at start, Switch 2 run 1;
  // banjo_hot_guest.cpp's StartBackground for the same reason). Lowest application priority, any core.
  static ::Thread server;
  static int server_port;
  server_port = port;
  if (R_FAILED(::threadCreate(&server, [](void* p) { Serve(*static_cast<int*>(p)); }, &server_port, nullptr, 128 * 1024,
                              0x3B, -2)) ||
      R_FAILED(::threadStart(&server)))
    REXLOG_WARN("[net pads] the server thread could not be started");
}

bool Get(int player, uint64_t* held, HidAnalogStickState* left, HidAnalogStickState* right) {
  if (player < 0 || player > 3 || !g_started.load(std::memory_order_relaxed)) return false;
  std::lock_guard<std::mutex> lock(g_mutex);
  const NetPad& p = g_pads[player];
  if (!p.on) return false;
  *held = p.held;
  *left = p.left;
  *right = p.right;
  return true;
}

}  // namespace rex::input::switch_net_pads

#endif  // REX_PLATFORM_SWITCH
