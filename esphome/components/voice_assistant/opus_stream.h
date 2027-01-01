#pragma once

#include "esphome/core/defines.h"

#ifdef USE_VOICE_ASSISTANT_OPUS_AUDIO

#include "esphome/components/audio/audio_transfer_buffer.h"
#include "esphome/core/helpers.h"

#include <opus.h>

#include <cstddef>
#include <cstdint>
#include <memory>

namespace esphome::voice_assistant {

/// Encodes one 16 kHz mono microphone channel as Opus, one 20 ms packet at a time.
class OpusStream {
 public:
  /// Create the encoder and its buffers for a new stream
  bool start(uint32_t bitrate);
  /// Free everything start() allocated
  void stop();
  bool is_active() const { return this->pcm_ != nullptr; }

  /// Take audio from source until a packet is ready
  /// @return true if a packet is ready; it stays ready until clear_packet()
  bool fill_packet(audio::RingBufferAudioSource *source);
  const uint8_t *packet() const { return this->packet_.get(); }
  size_t packet_length() const { return this->packet_length_; }
  void clear_packet() { this->packet_length_ = 0; }

 protected:
  struct OpusDeleter {
    void operator()(OpusEncoder *encoder) const { opus_encoder_destroy(encoder); }
  };
  std::unique_ptr<OpusEncoder, OpusDeleter> encoder_;
  std::unique_ptr<int16_t[], RAMDeleter<int16_t[]>> pcm_;
  std::unique_ptr<uint8_t[], RAMDeleter<uint8_t[]>> packet_;
  size_t pcm_length_{0};  // bytes
  size_t packet_length_{0};
};

}  // namespace esphome::voice_assistant

#endif  // USE_VOICE_ASSISTANT_OPUS_AUDIO
