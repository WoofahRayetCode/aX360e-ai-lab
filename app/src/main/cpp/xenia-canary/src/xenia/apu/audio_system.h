/**
 ******************************************************************************
 * Xenia : Xbox 360 Emulator Research Project                                 *
 ******************************************************************************
 * Copyright 2013 Ben Vanik. All rights reserved.                             *
 * Released under the BSD license - see LICENSE in the root for more details. *
 ******************************************************************************
 */

#ifndef XENIA_APU_AUDIO_SYSTEM_H_
#define XENIA_APU_AUDIO_SYSTEM_H_

#include <atomic>
#include <cstdint>

#include "xenia/base/mutex.h"
#include "xenia/base/threading.h"
#include "xenia/cpu/processor.h"
#include "xenia/kernel/xthread.h"
#include "xenia/memory.h"
#include "xenia/xbox.h"

namespace xe {
namespace apu {

constexpr fourcc_t kAudioSaveSignature = make_fourcc("XAUD");

class AudioDriver;
class XmaDecoder;

class AudioSystem {
 public:
  static constexpr size_t kMaximumQueuedFrames = 64;
  static constexpr uint32_t kAudioPumpInterval = 5333u;
  static constexpr uint32_t kAudioIntervalSlack = 400u;
  static constexpr uint32_t kAudioPrimingFrames = 8;

  // Prime a bounded lead buffer, then keep the original cadence after a delay
  // while bounding catch-up to four callbacks.
  static constexpr uint64_t NextAudioPumpDeadline(uint64_t deadline,
                                                   uint64_t now,
                                                   uint64_t interval,
                                                   uint32_t priming_frames = 0) {
    if (priming_frames > 1) {
      return now;
    }
    if (priming_frames == 1) {
      return now + interval;
    }
    if (!deadline) {
      return now + interval;
    }
    constexpr uint64_t kCatchUpIntervals = 3;
    const uint64_t max_lag =
        interval > UINT64_MAX / kCatchUpIntervals
            ? UINT64_MAX
            : interval * kCatchUpIntervals;
    const uint64_t oldest = now > max_lag ? now - max_lag : 0;
    return (deadline > oldest ? deadline : oldest) + interval;
  }

  virtual ~AudioSystem();

  virtual std::string name() const = 0;

  Memory* memory() const { return memory_; }
  cpu::Processor* processor() const { return processor_; }
  XmaDecoder* xma_decoder() const { return xma_decoder_.get(); }

  virtual X_STATUS Setup(kernel::KernelState* kernel_state);
  virtual void Shutdown();

  X_STATUS RegisterClient(uint32_t callback, uint32_t callback_arg,
                          size_t* out_index);
  void UnregisterClient(size_t index);
  void UnregisterAllClients();
  void SubmitFrame(size_t index, float* samples);

  // Creates an independent, non-registered driver instance.
  virtual AudioDriver* CreateDriver(xe::threading::Semaphore* semaphore,
                                    uint32_t frequency, uint32_t channels,
                                    bool need_format_conversion) = 0;

  bool Save(ByteStream* stream);
  bool Restore(ByteStream* stream);

  bool is_paused() const { return paused_; }
  // (probe)
  bool Pause();  // false = worker did not quiesce
  void Resume();

 protected:
  explicit AudioSystem(cpu::Processor* processor);

  virtual void Initialize();

  void WorkerThreadMain();


  virtual X_STATUS CreateDriver(size_t index,
                                xe::threading::Semaphore* semaphore,
                                AudioDriver** out_driver) = 0;
  X_STATUS CreateClientDriver(size_t index, xe::threading::Semaphore* semaphore,
                              AudioDriver** out_driver);
  virtual void DestroyDriver(AudioDriver* driver);

  Memory* memory_ = nullptr;
  cpu::Processor* processor_ = nullptr;
  std::unique_ptr<XmaDecoder> xma_decoder_;

  std::atomic<bool> worker_running_ = {false};
  kernel::object_ref<kernel::XHostThread> worker_thread_;

  xe::global_critical_region global_critical_region_;
  static constexpr size_t kMaximumClientCount = 8;
  struct {
    AudioDriver* driver;
    uint64_t next_pump_us;
    uint32_t callback;
    uint32_t callback_arg;
    uint32_t wrapped_callback_arg;
    uint32_t priming_frames;
    bool in_use;
    std::mutex lock;
  } clients_[kMaximumClientCount];

  int FindFreeClient();

  std::unique_ptr<xe::threading::Semaphore>
      client_semaphores_[kMaximumClientCount];
  // Event is always there in case we have no clients.
  std::unique_ptr<xe::threading::Event> pending_work_event_;

  bool paused_ = false;
  // Pause() force-suspended the worker (stuck in a guest
  // callback); Resume() must release that suspension.
  std::atomic<bool> worker_force_suspended_{false};
  threading::Fence pause_fence_;
  std::unique_ptr<threading::Event> resume_event_;
};

}  // namespace apu
}  // namespace xe

#endif  // XENIA_APU_AUDIO_SYSTEM_H_
