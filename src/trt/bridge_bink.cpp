// tiramisu/src/trt/bridge_bink.cpp
// Bink / Bink 2 video (bink2w64.dll, binkw64.dll, bink2w32.dll, binkw32.dll)
// bridge with per-handle frame progression & anti-softlock cutscene handling.
//
// Bink is RAD Game Tools' proprietary video codec. When a game does not ship
// a native Bink DLL (or routes through the built-in bridge), each opened handle
// tracks a clean 1-frame lifecycle so cutscene loops (`while (FrameNum < Frames)`
// or `if (BinkWait(b) == 0) BinkNextFrame(b)`) advance immediately and never
// soft-lock, while BinkCopyToBuffer clears the target buffer cleanly to black.
#include "bridge_bink.h"
#include "thunk.h"
#include "trt.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <unordered_set>

namespace {
namespace binklog { static void line(const char* s) { trt_core_log(s); } }
#define log_line(s_) binklog::line(s_)

struct BinkHeader {
  unsigned int Width;
  unsigned int Height;
  unsigned int Frames;
  unsigned int FrameNum;
  unsigned int LastFrameNum;
  unsigned int FrameRate;
  unsigned int FrameRateDiv;
  unsigned int ReadError;
  unsigned int OpenFlags;
  unsigned int BinkType;
  unsigned int Size;
  unsigned int FrameSize;
  unsigned int SndSize;
  unsigned int NumTracks;
};

struct BinkInstance {
  BinkHeader hdr;  // MUST stay at offset 0 (guests read fields directly via BINK*)
  unsigned int magic;
  int paused;
};

constexpr unsigned int k_bink_magic = 0x42494E4Bu;  // 'BINK'
std::mutex g_bink_mu;
std::unordered_set<BinkInstance*> g_bink_live;

BinkInstance* alloc_bink_instance(unsigned flags) {
  auto* inst = static_cast<BinkInstance*>(calloc(1, sizeof(BinkInstance)));
  if (!inst) return nullptr;
  inst->hdr.Width = 1920;
  inst->hdr.Height = 1080;
  inst->hdr.Frames = 1;
  inst->hdr.FrameNum = 1;
  inst->hdr.LastFrameNum = 1;
  inst->hdr.FrameRate = 30;
  inst->hdr.FrameRateDiv = 1;
  inst->hdr.OpenFlags = flags;
  inst->magic = k_bink_magic;
  inst->paused = 0;
  std::lock_guard<std::mutex> lk(g_bink_mu);
  g_bink_live.insert(inst);
  return inst;
}

BinkInstance* as_bink(void* p) {
  if (!p) return nullptr;
  std::lock_guard<std::mutex> lk(g_bink_mu);
  auto* inst = static_cast<BinkInstance*>(p);
  if (g_bink_live.find(inst) == g_bink_live.end() || inst->magic != k_bink_magic)
    return nullptr;
  return inst;
}

}  // namespace

extern "C" {

void* TRT_GUEST_ABI bink_BinkOpen(const void* file, unsigned flags) {
  (void)file;
  log_line("bink: BinkOpen -> 1-frame progression handle (cutscene skip, anti-softlock)");
  return alloc_bink_instance(flags);
}

void* TRT_GUEST_ABI bink_BinkOpenWithOptions(const void* file, const void* opts, unsigned flags) {
  (void)opts;
  return bink_BinkOpen(file, flags);
}

void* TRT_GUEST_ABI bink_BinkOpenDirect(const char* name, unsigned flags) {
  (void)name;
  log_line("bink: BinkOpenDirect -> 1-frame progression handle (cutscene skip, anti-softlock)");
  return alloc_bink_instance(flags);
}

int TRT_GUEST_ABI bink_BinkClose(void* bnk) {
  if (!bnk) return 0;
  BinkInstance* inst = nullptr;
  {
    std::lock_guard<std::mutex> lk(g_bink_mu);
    auto* cand = static_cast<BinkInstance*>(bnk);
    auto it = g_bink_live.find(cand);
    if (it != g_bink_live.end()) {
      inst = cand;
      inst->magic = 0;
      g_bink_live.erase(it);
    }
  }
  free(inst);
  return 0;
}

int TRT_GUEST_ABI bink_BinkDoFrame(void* bnk) {
  if (auto* inst = as_bink(bnk)) {
    inst->hdr.LastFrameNum = inst->hdr.FrameNum;
  }
  return 0;
}

int TRT_GUEST_ABI bink_BinkNextFrame(void* bnk) {
  if (auto* inst = as_bink(bnk)) {
    if (!inst->paused && inst->hdr.FrameNum < inst->hdr.Frames) {
      ++inst->hdr.FrameNum;
    }
  }
  return 0;
}

int TRT_GUEST_ABI bink_BinkWait(void* bnk) {
  (void)bnk;
  return 0;  // 0 = ready for next frame immediately (never stalls cutscene timer)
}

void TRT_GUEST_ABI bink_BinkGetRects(void* bnk, void* rects) {
  (void)bnk; (void)rects;
}

int TRT_GUEST_ABI bink_BinkCopyToBuffer(void* bnk, void* buf, int pitch,
                                        int desth, int destx, int desty,
                                        unsigned flags) {
  (void)bnk; (void)destx; (void)desty; (void)flags;
  if (buf && pitch > 0 && desth > 0) {
    const size_t total = static_cast<size_t>(pitch) * static_cast<size_t>(desth);
    if (total <= (64u << 20)) memset(buf, 0, total);
  }
  return 0;
}

int TRT_GUEST_ABI bink_BinkCopyToBufferRect(void* bnk, void* buf, int pitch,
                                            int desth, int destx, int desty,
                                            int srcx, int srcy, int srcw, int srch,
                                            unsigned flags) {
  (void)srcx; (void)srcy; (void)srcw; (void)srch;
  return bink_BinkCopyToBuffer(bnk, buf, pitch, desth, destx, desty, flags);
}

unsigned TRT_GUEST_ABI bink_BinkGetError(void) { return 0; }
int TRT_GUEST_ABI bink_BinkSetVolume(void* bnk, int track, int volume) { (void)bnk; (void)track; (void)volume; return 0; }
int TRT_GUEST_ABI bink_BinkSetPan(void* bnk, int track, int pan) { (void)bnk; (void)track; (void)pan; return 0; }
int TRT_GUEST_ABI bink_BinkSetMixBins(void* bnk, int track, unsigned* bins, int nbins) { (void)bnk; (void)track; (void)bins; (void)nbins; return 0; }
int TRT_GUEST_ABI bink_BinkSetMixBinVolumes(void* bnk, int track, unsigned* bins, int* volumes, int nbins) { (void)bnk; (void)track; (void)bins; (void)volumes; (void)nbins; return 0; }

int TRT_GUEST_ABI bink_BinkPause(void* bnk, int pause) {
  if (auto* inst = as_bink(bnk)) {
    inst->paused = pause ? 1 : 0;
    return inst->paused;
  }
  return 0;
}

unsigned TRT_GUEST_ABI bink_BinkGetFrameNum(void* bnk) {
  if (auto* inst = as_bink(bnk)) return inst->hdr.FrameNum;
  return 1;
}

unsigned TRT_GUEST_ABI bink_BinkGetKeyFrame(void* bnk) { (void)bnk; return 1; }
int TRT_GUEST_ABI bink_BinkShouldSkip(void* bnk) { (void)bnk; return 1; }

int TRT_GUEST_ABI bink_BinkGetVideoInfo(void* bnk, void* info) {
  (void)bnk;
  if (info) memset(info, 0, 64);
  return 0;
}

int TRT_GUEST_ABI bink_BinkGetAudioInfo(void* bnk, void* info) {
  (void)bnk;
  if (info) memset(info, 0, 64);
  return 0;
}

unsigned TRT_GUEST_ABI bink_BinkGetRealtime(void* bnk, void* rt) {
  (void)bnk;
  if (rt) memset(rt, 0, 64);
  return 0;
}

int TRT_GUEST_ABI bink_BinkGoto(void* bnk, unsigned frame, int flags) {
  (void)flags;
  if (auto* inst = as_bink(bnk)) {
    inst->hdr.FrameNum = (frame <= inst->hdr.Frames) ? frame : inst->hdr.Frames;
  }
  return 0;
}

int TRT_GUEST_ABI bink_BinkGetSummary(void* bnk, void* summary) {
  (void)bnk;
  if (summary) memset(summary, 0, 96);
  return 0;
}

void TRT_GUEST_ABI bink_BinkRegisterFrameBuffers(void* bnk, void* fb) { (void)bnk; (void)fb; }
int TRT_GUEST_ABI bink_BinkSetSoundTrack(void* bnk, int track) { (void)bnk; (void)track; return 0; }
int TRT_GUEST_ABI bink_BinkSetVideoOnOff(void* bnk, int onoff) { (void)bnk; (void)onoff; return 0; }
int TRT_GUEST_ABI bink_BinkSetSoundOnOff(void* bnk, int onoff) { (void)bnk; (void)onoff; return 0; }
void* TRT_GUEST_ABI bink_BinkAllocateFrameBuffers(void* bnk, void* fb) {
  (void)fb;
  if (auto* inst = as_bink(bnk)) {
    const size_t sz = static_cast<size_t>(inst->hdr.Width ? inst->hdr.Width : 1920) *
                      static_cast<size_t>(inst->hdr.Height ? inst->hdr.Height : 1080) * 4u;
    return calloc(1, sz ? sz : 1024 * 1024);
  }
  return calloc(1, 1024 * 1024);
}
void TRT_GUEST_ABI bink_BinkFreeFrameBuffers(void* bnk) { (void)bnk; }
int TRT_GUEST_ABI bink_BinkSetSoundSystem(void* open, void* param) { (void)open; (void)param; return 1; }
void* TRT_GUEST_ABI bink_BinkOpenDirectSound(void* param) { (void)param; return nullptr; }
void* TRT_GUEST_ABI bink_BinkOpenXAudio2(void* param) { (void)param; return nullptr; }
int TRT_GUEST_ABI bink_BinkControlBackgroundIO(void* bnk, unsigned control) { (void)bnk; (void)control; return 0; }
void TRT_GUEST_ABI bink_BinkSetFrameRate(unsigned rate, unsigned div) { (void)rate; (void)div; }

int TRT_GUEST_ABI bink_BinkDoFrameAsyncMulti(void* bnk, unsigned int flags, void* out) {
  (void)flags; (void)out;
  return bink_BinkDoFrame(bnk);
}
int TRT_GUEST_ABI bink_BinkDoFrameAsyncWait(void* bnk, unsigned int max_wait) {
  (void)bnk; (void)max_wait;
  return 0;
}
int TRT_GUEST_ABI bink_BinkGetFrameBuffersInfo(void* bnk, void* fb_set) {
  (void)bnk;
  if (fb_set) memset(fb_set, 0, 128);
  return 0;
}
int TRT_GUEST_ABI bink_BinkStartAsyncThread(int thread_num, void* param) {
  (void)thread_num; (void)param;
  return 1;
}
int TRT_GUEST_ABI bink_BinkRequestStopAsyncThread(int thread_num) {
  (void)thread_num;
  return 0;
}
int TRT_GUEST_ABI bink_BinkWaitStopAsyncThread(int thread_num) {
  (void)thread_num;
  return 0;
}
unsigned int TRT_GUEST_ABI bink_BinkSetIOSize(unsigned int size) {
  return size ? size : 64u * 1024u;
}
void TRT_GUEST_ABI bink_BinkSetMemory(void* alloc_fn, void* free_fn) {
  (void)alloc_fn; (void)free_fn;
}
int TRT_GUEST_ABI bink_BinkSetSpeakerVolumes(void* bnk, int track, int* vols, int num_vols, unsigned int flags) {
  (void)bnk; (void)track; (void)vols; (void)num_vols; (void)flags;
  return 0;
}

struct BinkBufferInternal {
  unsigned int Width;
  unsigned int Height;
  unsigned int WindowWidth;
  unsigned int WindowHeight;
  unsigned int SurfaceType;
  unsigned int pad0;
  void* Buffer;
  int BufferPitch;
  int ClientOffsetX;
  int ClientOffsetY;
  unsigned int Flags;
  unsigned int type;
  unsigned int pad1;
  void* extra;

  void* wnd;
  void* allocated_buffer;
  size_t buffer_size;
  int locked;
  unsigned int magic;
};

constexpr unsigned int k_bink_buf_magic = 0x424B4246u;  // 'BKBF'
static std::mutex g_bink_buf_mu;
static std::unordered_set<BinkBufferInternal*> g_bink_bufs_live;

void* TRT_GUEST_ABI bink_BinkBufferOpen(void* wnd, unsigned w, unsigned h, unsigned flags) {
  auto* buf = static_cast<BinkBufferInternal*>(calloc(1, sizeof(BinkBufferInternal)));
  if (!buf) return nullptr;
  const unsigned rw = w ? w : 1920;
  const unsigned rh = h ? h : 1080;
  buf->Width = rw;
  buf->Height = rh;
  buf->WindowWidth = rw;
  buf->WindowHeight = rh;
  buf->SurfaceType = 3;  // BINKSURFACE32
  buf->BufferPitch = static_cast<int>(rw * 4u);
  buf->Flags = flags;
  buf->buffer_size = static_cast<size_t>(buf->BufferPitch) * rh;
  buf->allocated_buffer = calloc(1, buf->buffer_size);
  buf->Buffer = buf->allocated_buffer;
  buf->wnd = wnd;
  buf->magic = k_bink_buf_magic;

  {
    std::lock_guard<std::mutex> lk(g_bink_buf_mu);
    g_bink_bufs_live.insert(buf);
  }
  log_line("bink: BinkBufferOpen -> allocated frame buffer presentation surface");
  return buf;
}

void TRT_GUEST_ABI bink_BinkBufferClose(void* buf_ptr) {
  if (!buf_ptr) return;
  BinkBufferInternal* buf = nullptr;
  {
    std::lock_guard<std::mutex> lk(g_bink_buf_mu);
    auto* cand = static_cast<BinkBufferInternal*>(buf_ptr);
    auto it = g_bink_bufs_live.find(cand);
    if (it != g_bink_bufs_live.end()) {
      buf = cand;
      buf->magic = 0;
      g_bink_bufs_live.erase(it);
    }
  }
  if (buf) {
    if (buf->allocated_buffer) free(buf->allocated_buffer);
    free(buf);
  }
}

int TRT_GUEST_ABI bink_BinkBufferLock(void* buf_ptr) {
  if (!buf_ptr) return 0;
  std::lock_guard<std::mutex> lk(g_bink_buf_mu);
  auto* cand = static_cast<BinkBufferInternal*>(buf_ptr);
  if (g_bink_bufs_live.find(cand) != g_bink_bufs_live.end() && cand->magic == k_bink_buf_magic) {
    cand->locked = 1;
    return 1;
  }
  return 0;
}

int TRT_GUEST_ABI bink_BinkBufferUnlock(void* buf_ptr) {
  if (!buf_ptr) return 0;
  std::lock_guard<std::mutex> lk(g_bink_buf_mu);
  auto* cand = static_cast<BinkBufferInternal*>(buf_ptr);
  if (g_bink_bufs_live.find(cand) != g_bink_bufs_live.end() && cand->magic == k_bink_buf_magic) {
    cand->locked = 0;
    return 1;
  }
  return 0;
}

}  // extern "C"

extern "C" int trt_bridge_register_bink(void) {
  static const trt_named_fn k_fns[] = {
      {"BinkOpen", (void*)&bink_BinkOpen},
      {"BinkOpenWithOptions", (void*)&bink_BinkOpenWithOptions},
      {"BinkClose", (void*)&bink_BinkClose},
      {"BinkDoFrame", (void*)&bink_BinkDoFrame},
      {"BinkNextFrame", (void*)&bink_BinkNextFrame},
      {"BinkWait", (void*)&bink_BinkWait},
      {"BinkGetRects", (void*)&bink_BinkGetRects},
      {"BinkCopyToBuffer", (void*)&bink_BinkCopyToBuffer},
      {"BinkCopyToBufferRect", (void*)&bink_BinkCopyToBufferRect},
      {"BinkGetError", (void*)&bink_BinkGetError},
      {"BinkSetVolume", (void*)&bink_BinkSetVolume},
      {"BinkSetPan", (void*)&bink_BinkSetPan},
      {"BinkSetMixBins", (void*)&bink_BinkSetMixBins},
      {"BinkSetMixBinVolumes", (void*)&bink_BinkSetMixBinVolumes},
      {"BinkPause", (void*)&bink_BinkPause},
      {"BinkGetFrameNum", (void*)&bink_BinkGetFrameNum},
      {"BinkGetKeyFrame", (void*)&bink_BinkGetKeyFrame},
      {"BinkShouldSkip", (void*)&bink_BinkShouldSkip},
      {"BinkGetVideoInfo", (void*)&bink_BinkGetVideoInfo},
      {"BinkGetAudioInfo", (void*)&bink_BinkGetAudioInfo},
      {"BinkGetRealtime", (void*)&bink_BinkGetRealtime},
      {"BinkGoto", (void*)&bink_BinkGoto},
      {"BinkGetSummary", (void*)&bink_BinkGetSummary},
      {"BinkRegisterFrameBuffers", (void*)&bink_BinkRegisterFrameBuffers},
      {"BinkSetSoundTrack", (void*)&bink_BinkSetSoundTrack},
      {"BinkSetVideoOnOff", (void*)&bink_BinkSetVideoOnOff},
      {"BinkSetSoundOnOff", (void*)&bink_BinkSetSoundOnOff},
      {"BinkAllocateFrameBuffers", (void*)&bink_BinkAllocateFrameBuffers},
      {"BinkFreeFrameBuffers", (void*)&bink_BinkFreeFrameBuffers},
      {"BinkOpenDirect", (void*)&bink_BinkOpenDirect},
      {"BinkSetSoundSystem", (void*)&bink_BinkSetSoundSystem},
      {"BinkOpenDirectSound", (void*)&bink_BinkOpenDirectSound},
      {"BinkOpenXAudio2", (void*)&bink_BinkOpenXAudio2},
      {"BinkControlBackgroundIO", (void*)&bink_BinkControlBackgroundIO},
      {"BinkSetFrameRate", (void*)&bink_BinkSetFrameRate},
      {"BinkDoFrameAsyncMulti", (void*)&bink_BinkDoFrameAsyncMulti},
      {"BinkDoFrameAsyncWait", (void*)&bink_BinkDoFrameAsyncWait},
      {"BinkGetFrameBuffersInfo", (void*)&bink_BinkGetFrameBuffersInfo},
      {"BinkStartAsyncThread", (void*)&bink_BinkStartAsyncThread},
      {"BinkRequestStopAsyncThread", (void*)&bink_BinkRequestStopAsyncThread},
      {"BinkWaitStopAsyncThread", (void*)&bink_BinkWaitStopAsyncThread},
      {"BinkSetIOSize", (void*)&bink_BinkSetIOSize},
      {"BinkSetMemory", (void*)&bink_BinkSetMemory},
      {"BinkSetSpeakerVolumes", (void*)&bink_BinkSetSpeakerVolumes},
      {"BinkBufferOpen", (void*)&bink_BinkBufferOpen},
      {"BinkBufferClose", (void*)&bink_BinkBufferClose},
      {"BinkBufferLock", (void*)&bink_BinkBufferLock},
      {"BinkBufferUnlock", (void*)&bink_BinkBufferUnlock},
  };
  trt_module_register("bink2w64.dll", TRT_ROUTE_BUILTIN, k_fns,
                      (int)(sizeof(k_fns) / sizeof(k_fns[0])));
  trt_module_register("binkw64.dll", TRT_ROUTE_BUILTIN, k_fns,
                      (int)(sizeof(k_fns) / sizeof(k_fns[0])));
  trt_module_register("bink2w32.dll", TRT_ROUTE_BUILTIN, k_fns,
                      (int)(sizeof(k_fns) / sizeof(k_fns[0])));
  trt_module_register("binkw32.dll", TRT_ROUTE_BUILTIN, k_fns,
                      (int)(sizeof(k_fns) / sizeof(k_fns[0])));
  return 0;
}
