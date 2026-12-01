/*
 *  Use of this source code is governed by a BSD-style license
 *  that can be found in the LICENSE file in the root of the source
 *  tree. An additional intellectual property rights grant can be found
 *  in the file PATENTS.  All contributing project authors may
 *  be found in the AUTHORS file in the root of the source tree.
 */

#include <jni.h>

#include <algorithm>
#include <cstdint>
#include <memory>
#include <utility>

#include "api/audio/audio_frame.h"
#include "api/audio/audio_frame_processor.h"
#include "rtc_base/synchronization/mutex.h"
#include "sdk/android/generated_peerconnection_jni/PcmAudioFrameProcessor_jni.h"
#include "sdk/android/src/jni/jni_helpers.h"

namespace webrtc {
namespace jni {
namespace {

class PcmAudioFrameProcessor final : public AudioFrameProcessor {
 public:
  PcmAudioFrameProcessor(JNIEnv* env, const JavaRef<jobject>& processor)
      : processor_(env, processor) {}

  void Process(std::unique_ptr<AudioFrame> frame) override {
    JNIEnv* env = AttachCurrentThreadIfNeeded();
    const auto channels = frame->num_channels();
    const auto frames = frame->samples_per_channel();
    const bool was_muted = frame->muted();
    auto samples = frame->mutable_data(frames, channels).data();
    auto buffer = NewDirectByteBuffer(env, samples.data(),
                                      samples.size() * sizeof(int16_t));
    Java_PcmAudioFrameProcessor_processFrame(env, processor_, buffer,
                                             frame->sample_rate_hz(), channels,
                                             frames);
    // Writable access unmutes an AudioFrame, even when the callback only reads it.
    if (was_muted && std::all_of(samples.begin(), samples.end(),
                                 [](int16_t sample) { return sample == 0; })) {
      frame->Mute();
    }

    MutexLock lock(&mutex_);
    if (sink_) {
      sink_(std::move(frame));
    }
  }

  void SetSink(OnAudioFrameCallback sink) override {
    MutexLock lock(&mutex_);
    sink_ = std::move(sink);
  }

 private:
  const ScopedJavaGlobalRef<jobject> processor_;
  Mutex mutex_;
  OnAudioFrameCallback sink_ RTC_GUARDED_BY(mutex_);
};

}  // namespace

static jlong JNI_PcmAudioFrameProcessor_Create(
    JNIEnv* env, const JavaParamRef<jobject>& processor) {
  return NativeToJavaPointer(new PcmAudioFrameProcessor(env, processor));
}

}  // namespace jni
}  // namespace webrtc
