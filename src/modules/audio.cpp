#include "modules/audio.h"

#include <cmath>
#include <vector>

#include <driver/i2s.h>
#include <mbedtls/base64.h>

#include "config.h"

namespace {

constexpr uint8_t kEs8311Address = 0x30;
constexpr uint8_t kRegReset = 0x00;
constexpr uint8_t kRegClockManager1 = 0x01;
constexpr uint8_t kRegClockManager2 = 0x02;
constexpr uint8_t kRegClockManager3 = 0x03;
constexpr uint8_t kRegClockManager4 = 0x04;
constexpr uint8_t kRegClockManager5 = 0x05;
constexpr uint8_t kRegClockManager6 = 0x06;
constexpr uint8_t kRegClockManager7 = 0x07;
constexpr uint8_t kRegClockManager8 = 0x08;
constexpr uint8_t kRegSdpIn = 0x09;
constexpr uint8_t kRegSdpOut = 0x0A;
constexpr uint8_t kRegSystem0B = 0x0B;
constexpr uint8_t kRegSystem0C = 0x0C;
constexpr uint8_t kRegSystem0D = 0x0D;
constexpr uint8_t kRegSystem0E = 0x0E;
constexpr uint8_t kRegSystem10 = 0x10;
constexpr uint8_t kRegSystem11 = 0x11;
constexpr uint8_t kRegSystem12 = 0x12;
constexpr uint8_t kRegSystem13 = 0x13;
constexpr uint8_t kRegSystem14 = 0x14;
constexpr uint8_t kRegAdc15 = 0x15;
constexpr uint8_t kRegAdc16 = 0x16;
constexpr uint8_t kRegAdc17 = 0x17;
constexpr uint8_t kRegAdc1B = 0x1B;
constexpr uint8_t kRegAdc1C = 0x1C;
constexpr uint8_t kRegDac31 = 0x31;
constexpr uint8_t kRegDac32 = 0x32;
constexpr uint8_t kRegDac37 = 0x37;
constexpr uint8_t kRegGpio44 = 0x44;
constexpr uint8_t kRegGp45 = 0x45;
constexpr size_t kToneFrames = 256;
constexpr float kPi = 3.14159265358979323846f;

uint8_t VolumeToRegister(uint8_t percent) {
  const uint16_t scaled = static_cast<uint16_t>(percent) * 255U / 100U;
  return static_cast<uint8_t>(scaled);
}

}  // namespace

namespace modules {

void AudioModule::Setup() {
  state_ = core::AudioState::kIdle;
  listening_enabled_ = false;
  speech_finished_ = false;
  speech_ends_at_ms_ = 0;
  EnsureOutputReady();
}

void AudioModule::Update(unsigned long now_ms) {
  if (!pcm_streaming_ && state_ == core::AudioState::kSpeaking && now_ms >= speech_ends_at_ms_) {
    state_ = listening_enabled_ ? core::AudioState::kListening : core::AudioState::kIdle;
    speech_finished_ = true;
  }
}

void AudioModule::BeginPcmStream() {
  if (!EnsureOutputReady()) return;
  pcm_streaming_ = true;
  state_ = core::AudioState::kSpeaking;
  speech_finished_ = false;
}

bool AudioModule::PlayPcmChunk(const String& base64_pcm) {
  if (!pcm_streaming_ || !EnsureOutputReady() || base64_pcm.isEmpty()) return false;
  // Buffers dynamiques : la taille du chunk n'est plus plafonnée à 512 octets
  // décodés. Un garde-fou évite d'épuiser le tas avec un chunk aberrant.
  constexpr size_t kMaxMonoBytes = 8192;
  const size_t max_decoded = (base64_pcm.length() / 4U) * 3U + 3U;
  if (max_decoded > kMaxMonoBytes) return false;
  std::vector<uint8_t> mono(max_decoded);
  size_t mono_len = 0;
  const int decode_result = mbedtls_base64_decode(
      mono.data(), mono.size(), &mono_len,
      reinterpret_cast<const unsigned char*>(base64_pcm.c_str()), base64_pcm.length());
  if (decode_result != 0 || mono_len < 2) return false;
  const size_t sample_count = mono_len / sizeof(int16_t);
  std::vector<int16_t> stereo(sample_count * 2);
  const int16_t* samples = reinterpret_cast<const int16_t*>(mono.data());
  for (size_t i = 0; i < sample_count; ++i) {
    stereo[i * 2] = samples[i];
    stereo[i * 2 + 1] = samples[i];
  }
  size_t written = 0;
  const size_t output_bytes = sample_count * 2 * sizeof(int16_t);
  const esp_err_t err = i2s_write(I2S_NUM_0, stereo.data(), output_bytes, &written, portMAX_DELAY);
  return err == ESP_OK && written == output_bytes;
}

void AudioModule::EndPcmStream() {
  if (!pcm_streaming_) return;
  pcm_streaming_ = false;
  state_ = listening_enabled_ ? core::AudioState::kListening : core::AudioState::kIdle;
  speech_finished_ = true;
}

void AudioModule::PlayTts(const String& text) {
  speech_ends_at_ms_ = millis() + EstimateSpeechDurationMs(text);
  state_ = core::AudioState::kSpeaking;
  listening_enabled_ = true;
  speech_finished_ = false;
}

void AudioModule::PlaySystemSound(const String& sound_id) {
  if (!EnsureOutputReady()) {
    return;
  }

  if (sound_id.indexOf("startup") >= 0) {
    PlayTone(880.0f, 120, 0.16f);
    delay(25);
    PlayTone(1320.0f, 180, 0.18f);
    return;
  }

  if (sound_id.indexOf("validation") >= 0) {
    PlayTone(1760.0f, 90, 0.14f);
    return;
  }

  PlayTone(1100.0f, 80, 0.12f);
}

void AudioModule::StartListening() {
  listening_enabled_ = true;
  if (state_ != core::AudioState::kSpeaking) {
    state_ = core::AudioState::kListening;
  }
}

void AudioModule::StopListening() {
  listening_enabled_ = false;
  if (state_ != core::AudioState::kSpeaking) {
    state_ = core::AudioState::kIdle;
  }
}

core::AudioState AudioModule::State() const { return state_; }

bool AudioModule::ConsumeSpeechFinished() {
  const bool value = speech_finished_;
  speech_finished_ = false;
  return value;
}

bool AudioModule::ListeningEnabled() const { return listening_enabled_; }

uint16_t AudioModule::ReadMicLevel() {
  if (!i2s_ready_ || state_ == core::AudioState::kSpeaking) {
    // Pendant la lecture audio on ignore le micro (échos du haut-parleur).
    return 0;
  }
  int16_t samples[128];
  size_t bytes_read = 0;
  // Timeout 0 : strictement non bloquant, on prend ce que le DMA a déjà.
  const esp_err_t err = i2s_read(I2S_NUM_0, samples, sizeof(samples), &bytes_read, 0);
  if (err != ESP_OK || bytes_read < sizeof(int16_t)) {
    return 0;
  }
  const size_t count = bytes_read / sizeof(int16_t);
  uint32_t total = 0;
  for (size_t i = 0; i < count; ++i) {
    total += static_cast<uint32_t>(abs(static_cast<int32_t>(samples[i])));
  }
  return static_cast<uint16_t>(total / count);
}

size_t AudioModule::ReadMicPcm(int16_t* out, size_t max_samples) {
  if (!i2s_ready_ || state_ == core::AudioState::kSpeaking || out == nullptr || max_samples == 0) {
    // Pendant la lecture audio on ignore le micro (échos du haut-parleur).
    return 0;
  }
  // L'I2S RX est stéréo (I2S_CHANNEL_FMT_RIGHT_LEFT) : le micro n'occupe qu'un
  // seul slot (les échantillons IMPAIRS ; le slot pair est à zéro). On lit les
  // trames entrelacées puis on ne garde que le canal micro -> mono 16 kHz
  // propre. On applique aussi un petit gain numérique (cfg::Audio::kMicDigitalGain)
  // par-dessus le PGA analogique de l'ES8311.
  int16_t stereo[2 * 128];
  size_t want_frames = max_samples;
  if (want_frames > 128) want_frames = 128;
  size_t bytes_read = 0;
  // Timeout 0 : strictement non bloquant, on prend ce que le DMA a déjà.
  const esp_err_t err = i2s_read(I2S_NUM_0, stereo, want_frames * 2 * sizeof(int16_t), &bytes_read, 0);
  if (err != ESP_OK) {
    return 0;
  }
  const size_t stereo_count = bytes_read / sizeof(int16_t);
  size_t out_n = 0;
  for (size_t i = 1; i < stereo_count; i += 2) {  // slot impair = micro
    int32_t v = static_cast<int32_t>(stereo[i]) * static_cast<int32_t>(cfg::Audio::kMicDigitalGain);
    if (v > 32767) v = 32767;
    else if (v < -32768) v = -32768;
    out[out_n++] = static_cast<int16_t>(v);
  }
  return out_n;
}

bool AudioModule::EnsureOutputReady() {
  return InitI2c() && InitI2s() && InitCodec();
}

bool AudioModule::InitI2c() {
  if (i2c_ready_) {
    return true;
  }

  i2c_config_t config = {};
  config.mode = I2C_MODE_MASTER;
  config.sda_io_num = static_cast<gpio_num_t>(cfg::Pins::kAudioI2cSda);
  config.scl_io_num = static_cast<gpio_num_t>(cfg::Pins::kAudioI2cScl);
  config.sda_pullup_en = GPIO_PULLUP_ENABLE;
  config.scl_pullup_en = GPIO_PULLUP_ENABLE;
  config.master.clk_speed = 400000;

  esp_err_t err = i2c_param_config(I2C_NUM_0, &config);
  if (err == ESP_OK) {
    err = i2c_driver_install(I2C_NUM_0, config.mode, 0, 0, 0);
    if (err == ESP_ERR_INVALID_STATE) {
      err = ESP_OK;
    }
  }
  if (err != ESP_OK) {
    Serial.printf("[error] audio i2c init failed: %d\n", static_cast<int>(err));
    return false;
  }

  i2c_ready_ = true;
  return true;
}

bool AudioModule::InitI2s() {
  if (i2s_ready_) {
    return true;
  }

  i2s_config_t config = {};
  // Full duplex : TX haut-parleur + RX micro (ADC de l'ES8311), horloges partagées.
  config.mode = static_cast<i2s_mode_t>(I2S_MODE_MASTER | I2S_MODE_TX | I2S_MODE_RX);
  config.sample_rate = static_cast<int>(cfg::Audio::kSampleRate);
  config.bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT;
  config.channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT;
  config.communication_format = I2S_COMM_FORMAT_STAND_I2S;
  config.intr_alloc_flags = 0;
  config.dma_buf_count = 6;
  config.dma_buf_len = 240;
  config.use_apll = true;
  config.tx_desc_auto_clear = true;
  config.fixed_mclk = static_cast<int>(cfg::Audio::kSampleRate * 256UL);

  esp_err_t err = i2s_driver_install(I2S_NUM_0, &config, 0, nullptr);
  if (err == ESP_ERR_INVALID_STATE) {
    err = ESP_OK;
  }
  if (err != ESP_OK) {
    Serial.printf("[error] audio i2s init failed: %d\n", static_cast<int>(err));
    return false;
  }

  i2s_pin_config_t pin_config = {
      .mck_io_num = static_cast<int>(cfg::Pins::kSpeakerMclk),
      .bck_io_num = static_cast<int>(cfg::Pins::kSpeakerBclk),
      .ws_io_num = static_cast<int>(cfg::Pins::kSpeakerLrclk),
      .data_out_num = static_cast<int>(cfg::Pins::kSpeakerData),
      .data_in_num = static_cast<int>(cfg::Pins::kMic1Data),
  };

  err = i2s_set_pin(I2S_NUM_0, &pin_config);
  if (err == ESP_OK) {
    err = i2s_zero_dma_buffer(I2S_NUM_0);
  }
  if (err != ESP_OK) {
    Serial.printf("[error] audio i2s pin setup failed: %d\n", static_cast<int>(err));
    return false;
  }

  i2s_ready_ = true;
  return true;
}

bool AudioModule::InitCodec() {
  if (codec_ready_) {
    return true;
  }
  if (!i2c_ready_ || !i2s_ready_) {
    return false;
  }

  // Some board revisions wire ES8311 with different AD pin strap.
  // Probe both common 7-bit addresses and keep the one that responds.
  auto probe_addr = [](uint8_t addr) {
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    if (cmd == nullptr) {
      return false;
    }
    esp_err_t err = i2c_master_start(cmd);
    if (err == ESP_OK) {
      // 7-bit address + write bit for ACK probe.
      err = i2c_master_write_byte(cmd, static_cast<uint8_t>((addr << 1) | I2C_MASTER_WRITE), true);
    }
    if (err == ESP_OK) {
      err = i2c_master_stop(cmd);
    }
    if (err == ESP_OK) {
      err = i2c_master_cmd_begin(I2C_NUM_0, cmd, pdMS_TO_TICKS(50));
    }
    i2c_cmd_link_delete(cmd);
    return err == ESP_OK;
  };

  const uint8_t candidate_addrs[] = {0x30, 0x18};
  bool codec_found = false;
  for (uint8_t addr : candidate_addrs) {
    if (probe_addr(addr)) {
      codec_addr_ = addr;
      codec_found = true;
      break;
    }
  }
  if (!codec_found) {
    Serial.println("[error] audio codec not found on I2C (0x30/0x18)");
    return false;
  }

  pinMode(cfg::Pins::kSpeakerPa, OUTPUT);
  digitalWrite(cfg::Pins::kSpeakerPa, LOW);
  delay(10);

  const struct RegisterValue {
    uint8_t reg;
    uint8_t value;
  } init_sequence[] = {
      {kRegGpio44, 0x08},
      {kRegGpio44, 0x08},
      {kRegClockManager1, 0x30},
      {kRegClockManager2, 0x08},
      {kRegClockManager3, 0x10},
      {kRegAdc16, 0x06},  // gain PGA micro ~36 dB (0 dB trop faible : rms~31 ; cible rms~2000)
      {kRegClockManager4, 0x10},
      {kRegClockManager5, 0x00},
      {kRegSystem0B, 0x00},
      {kRegSystem0C, 0x00},
      {kRegSystem10, 0x1F},
      {kRegSystem11, 0x7F},
      {kRegReset, 0x80},
      {kRegClockManager1, 0x3F},
      {kRegClockManager2, 0x08},
      {kRegClockManager3, 0x10},
      {kRegClockManager4, 0x20},
      {kRegClockManager5, 0x00},
      {kRegClockManager6, 0x03},
      {kRegClockManager7, 0x00},
      {kRegClockManager8, 0xFF},
      {kRegSystem13, 0x10},
      {kRegAdc1B, 0x0A},
      {kRegAdc1C, 0x6A},
      {kRegGpio44, 0x08},  // 0x08 (ESP-ADF) et non 0x58 : 0x58 activait une boucle DAC->sortie ADC (le RX I2S recopiait le HP au lieu du micro)
      {kRegSdpIn, 0x0C},
      {kRegSdpOut, 0x0C},  // bit6=0 : démute la sortie série ADC (0x4C = ADC muet -> micro à zéro)
      {kRegAdc17, 0xBF},  // volume numérique ADC 0 dB (defaut ; 0xFF saturait)
      {kRegSystem0E, 0x02},
      {kRegSystem12, 0x00},
      {kRegSystem14, 0x1A},
      {kRegSystem0D, 0x01},
      {kRegAdc15, 0x40},
      {kRegDac37, 0x08},
      {kRegGp45, 0x00},
      {kRegDac31, 0x00},
      {kRegDac32, 0xBF},  // 0 dB according to the ES8311 register map.
  };

  for (const auto& item : init_sequence) {
    if (!WriteCodecReg(item.reg, item.value)) {
      Serial.printf("[error] audio codec write failed at 0x%02X\n", item.reg);
      return false;
    }
  }

  digitalWrite(cfg::Pins::kSpeakerPa, HIGH);
  codec_ready_ = true;
  Serial.println("[info] audio codec ready");
  return true;
}

bool AudioModule::WriteCodecReg(uint8_t reg, uint8_t value) const {
  const uint8_t payload[] = {reg, value};
  const esp_err_t err = i2c_master_write_to_device(I2C_NUM_0, codec_addr_, payload, sizeof(payload), pdMS_TO_TICKS(50));
  return err == ESP_OK;
}

bool AudioModule::PlayTone(float frequency_hz, uint32_t duration_ms, float amplitude) {
  if (!codec_ready_) {
    return false;
  }

  const size_t total_frames = static_cast<size_t>((static_cast<uint64_t>(cfg::Audio::kSampleRate) * duration_ms) / 1000ULL);
  std::vector<int16_t> buffer(kToneFrames * 2, 0);
  const float phase_step = 2.0f * kPi * frequency_hz / static_cast<float>(cfg::Audio::kSampleRate);
  float phase = 0.0f;
  size_t frames_sent = 0;

  while (frames_sent < total_frames) {
    const size_t chunk_frames = std::min(kToneFrames, total_frames - frames_sent);
    for (size_t i = 0; i < chunk_frames; ++i) {
      const float envelope = 0.5f - 0.5f * std::cos((2.0f * kPi * static_cast<float>(frames_sent + i)) / static_cast<float>(total_frames));
      const int16_t sample = static_cast<int16_t>(std::sin(phase) * 32767.0f * amplitude * envelope);
      buffer[(i * 2)] = sample;
      buffer[(i * 2) + 1] = sample;
      phase += phase_step;
      if (phase >= 2.0f * kPi) {
        phase -= 2.0f * kPi;
      }
    }

    size_t bytes_written = 0;
    const esp_err_t err = i2s_write(I2S_NUM_0, buffer.data(), chunk_frames * sizeof(int16_t) * 2, &bytes_written, pdMS_TO_TICKS(200));
    if (err != ESP_OK || bytes_written == 0) {
      Serial.printf("[error] audio write failed: %d\n", static_cast<int>(err));
      return false;
    }
    frames_sent += chunk_frames;
  }

  return true;
}

uint32_t AudioModule::EstimateSpeechDurationMs(const String& text) const {
  const uint32_t by_length = static_cast<uint32_t>(text.length()) * cfg::Timing::kSpeechMsPerChar;
  if (by_length < cfg::Timing::kSpeechMinMs) {
    return cfg::Timing::kSpeechMinMs;
  }
  if (by_length > cfg::Timing::kSpeechMaxMs) {
    return cfg::Timing::kSpeechMaxMs;
  }
  return by_length;
}

}  // namespace modules
