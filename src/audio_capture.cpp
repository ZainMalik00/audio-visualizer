#include "audio_capture.hpp"

#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"

#include <cstring>

namespace audio {

bool device_ids_equal(const std::vector<std::uint8_t>& a, const std::vector<std::uint8_t>& b) {
  if (a.size() != sizeof(ma_device_id) || b.size() != sizeof(ma_device_id)) return false;
  ma_device_id ida{};
  ma_device_id idb{};
  std::memcpy(&ida, a.data(), sizeof(ma_device_id));
  std::memcpy(&idb, b.data(), sizeof(ma_device_id));
  return ma_device_id_equal(&ida, &idb) == MA_TRUE;
}

RingBuffer::RingBuffer(std::size_t capacity_floats) : cap_(capacity_floats) {
  buf_.resize(cap_);
}

void RingBuffer::write(const float* data, std::size_t count) {
  std::lock_guard<std::mutex> lock(mut_);
  for (std::size_t i = 0; i < count; ++i) {
    std::size_t next = (w_ + 1) % cap_;
    if (next == r_) {
      r_ = (r_ + 1) % cap_;
    }
    buf_[w_] = data[i];
    w_ = next;
  }
}

std::size_t RingBuffer::read_available() const {
  std::lock_guard<std::mutex> lock(mut_);
  if (w_ >= r_) return w_ - r_;
  return cap_ - (r_ - w_);
}

std::size_t RingBuffer::read(float* out, std::size_t max_count) {
  std::lock_guard<std::mutex> lock(mut_);
  std::size_t n = 0;
  while (n < max_count && r_ != w_) {
    out[n++] = buf_[r_];
    r_ = (r_ + 1) % cap_;
  }
  return n;
}

void RingBuffer::clear() {
  std::lock_guard<std::mutex> lock(mut_);
  w_ = r_ = 0;
}

struct AudioCapture::Impl {
  ma_context context{};
  bool context_ready = false;
  ma_device device{};
  bool device_ready = false;
  unsigned capture_channels = 1;
};

static void data_callback(ma_device* p_device, void* /*p_output*/, const void* p_input,
                          ma_uint32 frame_count) {
  auto* cap = static_cast<AudioCapture*>(p_device->pUserData);
  if (!p_input || !cap) return;

  const float* in = static_cast<const float*>(p_input);
  std::size_t n = static_cast<std::size_t>(frame_count) * cap->capture_channel_count();
  cap->push_capture_floats(in, n);
}

struct EnumUserData {
  std::vector<CaptureDevice>* out;
};

static ma_bool32 enum_callback(ma_context* /*ctx*/, ma_device_type type, const ma_device_info* info,
                               void* user) {
  if (type != ma_device_type_capture) return MA_TRUE;
  auto* data = static_cast<EnumUserData*>(user);
  CaptureDevice d;
  d.name = info->name;
  d.device_id.resize(sizeof(ma_device_id));
  std::memcpy(d.device_id.data(), &info->id, sizeof(ma_device_id));
  data->out->push_back(std::move(d));
  return MA_TRUE;
}

AudioCapture::AudioCapture() : ring_(1u << 18), impl_(new Impl()) {}

AudioCapture::~AudioCapture() {
  stop();
  shutdown_context();
  delete impl_;
  impl_ = nullptr;
}

bool AudioCapture::init_context(std::string& err) {
  err.clear();
  if (impl_->context_ready) return true;

  ma_result r = ma_context_init(nullptr, 0, nullptr, &impl_->context);
  if (r != MA_SUCCESS) {
    err = "ma_context_init failed";
    return false;
  }
  impl_->context_ready = true;
  return true;
}

void AudioCapture::shutdown_context() {
  stop();
  if (impl_->context_ready) {
    ma_context_uninit(&impl_->context);
    impl_->context_ready = false;
    std::memset(&impl_->context, 0, sizeof(impl_->context));
  }
}

bool AudioCapture::enumerate_capture_devices(std::string& err) {
  err.clear();
  devices_.clear();
  if (!impl_->context_ready) {
    err = "Audio context not initialized";
    return false;
  }

  EnumUserData ud{&devices_};
  ma_result r = ma_context_enumerate_devices(&impl_->context, enum_callback, &ud);
  if (r != MA_SUCCESS) {
    err = "ma_context_enumerate_devices failed";
    return false;
  }
  return true;
}

bool AudioCapture::start(const CaptureDevice& dev, std::string& err) {
  err.clear();
  stop();

  if (dev.device_id.size() != sizeof(ma_device_id)) {
    err = "Invalid device id size";
    return false;
  }

  ma_device_id id;
  std::memcpy(&id, dev.device_id.data(), sizeof(ma_device_id));

  ma_device_config cfg = ma_device_config_init(ma_device_type_capture);
  cfg.capture.pDeviceID = &id;
  cfg.capture.format = ma_format_f32;
  cfg.capture.channels = 0;
  /* Native rate matches the samples in the ring buffer; fixed 48k vs 44.1k skews chroma / pitch. */
  cfg.sampleRate = 0;
  cfg.dataCallback = data_callback;
  cfg.pUserData = this;

  ma_result r = ma_device_init(&impl_->context, &cfg, &impl_->device);
  if (r != MA_SUCCESS) {
    err = "ma_device_init failed (is the device in use?)";
    return false;
  }
  impl_->device_ready = true;

  impl_->capture_channels = 1;
  ma_device_info dinfo{};
  if (ma_device_get_info(&impl_->device, ma_device_type_capture, &dinfo) == MA_SUCCESS) {
    for (ma_uint32 i = 0; i < dinfo.nativeDataFormatCount; ++i) {
      ma_uint32 ch = dinfo.nativeDataFormats[i].channels;
      if (ch > 0) {
        impl_->capture_channels = ch;
        break;
      }
    }
  }

  r = ma_device_start(&impl_->device);
  if (r != MA_SUCCESS) {
    err = "ma_device_start failed";
    ma_device_uninit(&impl_->device);
    impl_->device_ready = false;
    std::memset(&impl_->device, 0, sizeof(impl_->device));
    return false;
  }
  return true;
}

unsigned AudioCapture::capture_channel_count() const {
  return impl_ ? impl_->capture_channels : 1;
}

unsigned AudioCapture::sample_rate() const {
  if (!impl_ || !impl_->device_ready) return 48000;
  if (impl_->device.sampleRate != 0) return impl_->device.sampleRate;
  /* After init, capture path may only expose internal rate until conversion is configured. */
  if (impl_->device.capture.internalSampleRate != 0) return impl_->device.capture.internalSampleRate;
  return 48000;
}

void AudioCapture::push_capture_floats(const float* data, std::size_t count) {
  ring_.write(data, count);
}

std::size_t AudioCapture::read_interleaved_floats(float* out, std::size_t max_floats) {
  return ring_.read(out, max_floats);
}

void AudioCapture::stop() {
  ring_.clear();
  if (impl_ && impl_->device_ready) {
    ma_device_stop(&impl_->device);
    ma_device_uninit(&impl_->device);
    impl_->device_ready = false;
    std::memset(&impl_->device, 0, sizeof(impl_->device));
  }
}

}  // namespace audio
