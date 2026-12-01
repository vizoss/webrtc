/*
 *  Use of this source code is governed by a BSD-style license
 *  that can be found in the LICENSE file in the root of the source
 *  tree. An additional intellectual property rights grant can be found
 *  in the file PATENTS.  All contributing project authors may
 *  be found in the AUTHORS file in the root of the source tree.
 */

package org.webrtc;

import java.nio.ByteBuffer;
import java.nio.ByteOrder;

/**
 * Processes captured audio after microphone processing and before encoding.
 * Register with {@link PeerConnectionFactory.Builder#setAudioFrameProcessor(AudioFrameProcessor)}.
 */
public abstract class PcmAudioFrameProcessor implements AudioFrameProcessor {
  /**
   * Edits one frame in place on WebRTC's audio processing queue. The buffer holds native-order,
   * interleaved signed PCM16 and is valid only until the callback returns. With stereo input
   * the sample order is L, R, L, R. Use the supplied format, which may change between frames.
   * Return without writing to pass the frame through. Do not block, throw, or retain the buffer.
   */
  public abstract void onPcmFrame(
      ByteBuffer pcm, int sampleRateHz, int channels, int framesPerChannel);

  @CalledByNative
  private void processFrame(ByteBuffer pcm, int sampleRateHz, int channels, int framesPerChannel) {
    onPcmFrame(pcm.order(ByteOrder.nativeOrder()), sampleRateHz, channels, framesPerChannel);
  }

  @Override
  public final long getNativeAudioFrameProcessor() {
    // The factory takes ownership of a separate native processor on each build.
    return nativeCreate(this);
  }

  private static native long nativeCreate(PcmAudioFrameProcessor processor);
}
