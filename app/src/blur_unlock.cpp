/*
 * blur-nx (2026-12-21): blur_unlock_all, the whole game unlocked, for a console used mostly for split screen.
 *
 * When the game opens its save (AMAXSAVE, the file "savegame" inside), the save is completed before the game reads it:
 *   - fan level 25 with its 170,300 fans (every level's cars),
 *   - every career group open, every event won on hard with the fan target and the fan run (450 of 450 lights),
 *   - every rival's four demands met and the rival beaten (both reward cars of each group),
 *   - every sticker counter at its goal, and the career's videos marked as seen (no intro race).
 * Progress already past these values is kept (fans, counters). A save that is already complete is left alone; the game
 * rewrites the save later as usual. A new profile's first save is completed at the next start of the game.
 *
 * The save's layout (zlib container, big-endian records found by their IDs) and the IDs come from blursave-editor by
 * ZR1Legend (MIT), docs/BLURSAVE_FORMAT.md; the tables are in blur_unlock_tables.h. Nothing of the game is in here.
 */
#include <rex/cvar.h>
#include <rex/logging.h>
#include <rex/system/xam/content_manager.h>

#include <algorithm>
#include <bit>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>
#include <vector>

#if __has_include(<zlib.h>)
#include <zlib.h>
#define BLUR_UNLOCK_ZLIB 1
#endif

#include "blur_unlock_tables.h"

REXCVAR_DEFINE_BOOL(blur_unlock_all, false, "Game",
                    "Everything unlocked: when the game opens its save, the career is completed (fan level 25, every "
                    "event won, every rival beaten, every sticker), so every car and mode is there in split screen");

namespace {

#ifdef BLUR_UNLOCK_ZLIB

constexpr uint32_t kMagic = 0xABCDE337u;
constexpr uint32_t kSeenVideos = 0x183F7u;          // the mask of a played save: the career's videos and hints seen
constexpr uint32_t kFallbackCar = 0xACCA6D4Au;      // BMW 1 Series tii (Race), for an event record without a car
constexpr uint32_t kLightsTotalId = 0x4D1751A5u;    // followed by a u32 total of lights (450)

uint32_t Be32(const std::vector<uint8_t>& d, size_t at) {
  uint32_t v;
  std::memcpy(&v, d.data() + at, 4);
  return std::byteswap(v);
}
void PutBe32(std::vector<uint8_t>& d, size_t at, uint32_t v) {
  v = std::byteswap(v);
  std::memcpy(d.data() + at, &v, 4);
}
float BeF(const std::vector<uint8_t>& d, size_t at) { return std::bit_cast<float>(Be32(d, at)); }
void PutBeF(std::vector<uint8_t>& d, size_t at, float f) { PutBe32(d, at, std::bit_cast<uint32_t>(f)); }

// The offset of the only occurrence of a 32-bit ID; npos if it is missing or not unique.
size_t FindOnce(const std::vector<uint8_t>& d, uint32_t id) {
  size_t found = std::string::npos;
  for (size_t i = 0; i + 4 <= d.size(); ++i) {
    if (Be32(d, i) == id) {
      if (found != std::string::npos) return std::string::npos;
      found = i;
    }
  }
  return found;
}

// The statistics table: 118 entries [index u32][float32], index i at entry i.
size_t FindStats(const std::vector<uint8_t>& d) {
  for (size_t s = 0; s + 8 * 0x77 <= d.size(); ++s) {
    bool ok = true;
    for (uint32_t i = 0; i < 5 && ok; ++i) ok = Be32(d, s + 8 * i) == i;
    if (ok && Be32(d, s + 8 * 0x75) == 0x75) return s;
  }
  return std::string::npos;
}

bool Inflate(const std::vector<uint8_t>& file, std::vector<uint8_t>& out) {
  if (file.size() < 12 || Be32(file, 0) != kMagic) return false;
  const uint32_t usz = Be32(file, 4), csz = Be32(file, 8);
  if (usz == 0 || usz > (1u << 22) || 12ull + csz > file.size()) return false;
  out.assign(usz, 0);
  z_stream z{};
  if (inflateInit(&z) != Z_OK) return false;
  z.next_in = const_cast<Bytef*>(file.data() + 12);
  z.avail_in = csz;
  z.next_out = out.data();
  z.avail_out = usz;
  const int r = inflate(&z, Z_SYNC_FLUSH);  // the game's stream ends with a sync flush, no final block
  const bool ok = (r == Z_OK || r == Z_STREAM_END || r == Z_BUF_ERROR) && z.avail_out == 0;
  inflateEnd(&z);
  return ok;
}

bool Deflate(const std::vector<uint8_t>& data, std::vector<uint8_t>& file) {
  z_stream z{};
  if (deflateInit(&z, 9) != Z_OK) return false;
  std::vector<uint8_t> stream(deflateBound(&z, data.size()) + 64);
  z.next_in = const_cast<Bytef*>(data.data());
  z.avail_in = uint32_t(data.size());
  z.next_out = stream.data();
  z.avail_out = uint32_t(stream.size());
  const int r = deflate(&z, Z_SYNC_FLUSH);  // as the game writes it
  const size_t n = stream.size() - z.avail_out;
  deflateEnd(&z);
  if (r != Z_OK || z.avail_in != 0) return false;
  file.assign(12, 0);
  PutBe32(file, 0, kMagic);
  PutBe32(file, 4, uint32_t(data.size()));
  PutBe32(file, 8, uint32_t(n));
  file.insert(file.end(), stream.begin(), stream.begin() + n);
  return true;
}

// Completes the unpacked save in place. False (and nothing changed) when a record is not found.
bool Complete(std::vector<uint8_t>& d, std::string& why) {
  using namespace blur_unlock;
  // Find everything first: a save whose records are not all where expected is left as it is.
  uint32_t anchor_id = kTiers[0].id;
  for (const auto& t : kTiers) anchor_id = std::min(anchor_id, t.id);
  const size_t anchor = FindOnce(d, anchor_id);
  if (anchor == std::string::npos || anchor < 60) return why = "fan level (tier table)", false;
  size_t tier_at[9], boss_at[9], event_at[9][7];
  for (int t = 0; t < 9; ++t) {
    tier_at[t] = FindOnce(d, kTiers[t].id);
    boss_at[t] = FindOnce(d, kTiers[t].boss_id);
    if (tier_at[t] == std::string::npos || boss_at[t] == std::string::npos || boss_at[t] + 24 > d.size())
      return why = "group " + std::to_string(t + 1), false;
    for (int e = 0; e < 7; ++e) {
      event_at[t][e] = FindOnce(d, kTiers[t].events[e].id);
      if (event_at[t][e] == std::string::npos || event_at[t][e] + 24 > d.size())
        return why = "group " + std::to_string(t + 1) + " event " + std::to_string(e), false;
    }
  }
  const size_t stats = FindStats(d);
  if (stats == std::string::npos || stats < 8) return why = "statistics table", false;

  // Fan level and fans (64 bits on the consoles).
  const size_t lv = anchor - 60;
  PutBe32(d, lv, kMaxFanLevel);
  const uint64_t fans = (uint64_t(Be32(d, lv + 4)) << 32) | Be32(d, lv + 8);
  if (fans < kMaxFans) {
    PutBe32(d, lv + 4, uint32_t(kMaxFans >> 32));
    PutBe32(d, lv + 8, uint32_t(kMaxFans));
  }
  for (int t = 0; t < 9; ++t) {
    const Tier& tier = kTiers[t];
    d[tier_at[t] + 4] = 2;  // seen; the three bytes behind the state are leftovers
    std::memset(&d[tier_at[t] + 5], 0, 3);
    for (int k = 0; k < 4; ++k) {  // the rival's demands
      const size_t at = boss_at[t] + 4 + 4 * k;
      if (tier.float_mask & (1u << k)) {
        if (BeF(d, at) < float(tier.targets[k])) PutBeF(d, at, float(tier.targets[k]));
      } else if (Be32(d, at) < tier.targets[k]) {
        PutBe32(d, at, tier.targets[k]);
      }
    }
    d[boss_at[t] + 20] = 1;  // demands met
    d[boss_at[t] + 21] = 1;  // rival beaten
    for (int e = 0; e < 7; ++e) {
      const Event& ev = tier.events[e];
      const size_t at = event_at[t][e];
      const bool rival = ev.kind == 2;
      const uint32_t want = rival ? 2000u : ev.fan_par + 500u;
      if (Be32(d, at + 4) < want) PutBe32(d, at + 4, want);
      const float time = BeF(d, at + 12);
      if (!(time > 0.0f) && ev.kind != 1) PutBeF(d, at + 12, 200.0f);  // not destruction (no time there)
      if (Be32(d, at + 16) == 0) PutBe32(d, at + 16, kFallbackCar);
      const uint8_t flags[4] = {2, 3, 3, uint8_t(rival ? 0 : 1)};  // played, 1st, hard, fan run
      std::memcpy(&d[at + 20], flags, 4);
    }
  }
  for (const auto& g : kGoals) {  // the sticker counters
    const size_t at = stats + 8 * g.index;
    if (Be32(d, at) == g.index && BeF(d, at + 4) < g.goal) PutBeF(d, at + 4, g.goal);
  }
  PutBeF(d, stats + 8 * 0x1D + 4, 450.0f);  // all lights
  PutBe32(d, stats - 8, Be32(d, stats - 8) | kSeenVideos);
  const size_t total = FindOnce(d, kLightsTotalId);
  if (total != std::string::npos && total + 8 <= d.size()) PutBe32(d, total + 4, 450);
  return true;
}

void OnOpen(std::string_view file_name, const std::filesystem::path& folder) {
  if (!REXCVAR_GET(blur_unlock_all) || file_name != "AMAXSAVE") return;
  const std::filesystem::path path = folder / "savegame";
  std::vector<uint8_t> file;
  {
    std::ifstream in(path, std::ios::binary);
    if (!in) return;  // a new profile: completed at the next start
    file.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
  }
  std::vector<uint8_t> data;
  if (!Inflate(file, data)) {
    REXLOG_WARN("[unlock] blur_unlock_all: the save could not be read, left as it is");
    return;
  }
  std::vector<uint8_t> done = data;
  std::string why;
  if (!Complete(done, why)) {
    REXLOG_WARN("[unlock] blur_unlock_all: {} not found in the save, left as it is", why);
    return;
  }
  if (done == data) return;  // already complete
  std::vector<uint8_t> out;
  if (!Deflate(done, out)) {
    REXLOG_WARN("[unlock] blur_unlock_all: packing the save failed, left as it is");
    return;
  }
  // Written beside the save folder and moved over the file, so an interrupted write never leaves half a save.
  const std::filesystem::path tmp = folder.parent_path() / "savegame.unlock.tmp";
  {
    std::ofstream o(tmp, std::ios::binary | std::ios::trunc);
    o.write(reinterpret_cast<const char*>(out.data()), std::streamsize(out.size()));
    if (!o) {
      std::error_code ec;
      std::filesystem::remove(tmp, ec);
      REXLOG_WARN("[unlock] blur_unlock_all: writing the save failed, left as it is");
      return;
    }
  }
  std::error_code ec;
  std::filesystem::rename(tmp, path, ec);
  if (ec) {  // a rename over an existing file is refused: write it in place (the copy in tmp stays until then)
    std::ofstream o(path, std::ios::binary | std::ios::trunc);
    o.write(reinterpret_cast<const char*>(out.data()), std::streamsize(out.size()));
    if (!o) {
      REXLOG_WARN("[unlock] blur_unlock_all: replacing the save failed ({}); the completed copy is {}", ec.message(),
                  tmp.string());
      return;
    }
    o.close();
    std::filesystem::remove(tmp, ec);
  }
  REXLOG_INFO("[unlock] blur_unlock_all: the save is complete (fan level 25, 450 lights, every rival beaten)");
}

[[maybe_unused]] const bool kRegistered = (rex::system::xam::SetContentOpenHook(&OnOpen), true);

#endif  // BLUR_UNLOCK_ZLIB

}  // namespace
