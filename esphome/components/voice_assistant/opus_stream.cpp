#include "opus_stream.h"

#ifdef USE_VOICE_ASSISTANT_OPUS_AUDIO

#include "esphome/core/log.h"

#include <algorithm>
#include <cstring>

namespace esphome::voice_assistant {

static const char *const TAG = "voice_assistant.opus";

static constexpr opus_int32 SAMPLE_RATE = 16000;
static constexpr int FRAME_SAMPLES = SAMPLE_RATE / 50;  // 20 ms
static constexpr size_t FRAME_BYTES = FRAME_SAMPLES * sizeof(int16_t);
static constexpr size_t MAX_PACKET_BYTES = 1276;  // The largest packet of one Opus frame

bool OpusStream::start(uint32_t bitrate) {
  this->stop();
  int error = OPUS_OK;
  // Restricted low delay always uses CELT. The speech mode (SILK) adds delay, needs far more stack, and is slower
  // than real time in the floating-point builds that the ESP32-S3 defaults to.
  this->encoder_.reset(opus_encoder_create(SAMPLE_RATE, 1, OPUS_APPLICATION_RESTRICTED_LOWDELAY, &error));
  if (error != OPUS_OK || this->encoder_ == nullptr) {
    this->stop();
    return false;
  }
  opus_encoder_ctl(this->encoder_.get(), OPUS_SET_BITRATE(static_cast<opus_int32>(bitrate)));
  opus_encoder_ctl(this->encoder_.get(), OPUS_SET_COMPLEXITY(0));

  this->packet_.reset(RAMAllocator<uint8_t>().allocate(MAX_PACKET_BYTES));
  this->pcm_.reset(RAMAllocator<int16_t>().allocate(FRAME_SAMPLES));
  if (this->pcm_ == nullptr || this->packet_ == nullptr) {
    this->stop();
    return false;
  }
  return true;
}

void OpusStream::stop() {
  this->encoder_.reset();
  this->pcm_.reset();
  this->packet_.reset();
  this->pcm_length_ = 0;
  this->packet_length_ = 0;
}

bool OpusStream::fill_packet(audio::RingBufferAudioSource *source) {
  while (this->packet_length_ == 0) {
    source->fill(0);
    const size_t to_copy = std::min(source->available(), FRAME_BYTES - this->pcm_length_);
    if (to_copy == 0) {
      return false;
    }
    std::memcpy(reinterpret_cast<uint8_t *>(this->pcm_.get()) + this->pcm_length_, source->data(), to_copy);
    source->consume(to_copy);
    this->pcm_length_ += to_copy;
    if (this->pcm_length_ < FRAME_BYTES) {
      continue;
    }

    this->pcm_length_ = 0;
    const opus_int32 result =
        opus_encode(this->encoder_.get(), this->pcm_.get(), FRAME_SAMPLES, this->packet_.get(), MAX_PACKET_BYTES);
    if (result < 0) {
      ESP_LOGW(TAG, "Dropped audio: encoder error %d", static_cast<int>(result));
      continue;
    }
    this->packet_length_ = static_cast<size_t>(result);
  }
  return true;
}

}  // namespace esphome::voice_assistant

#endif  // USE_VOICE_ASSISTANT_OPUS_AUDIO
