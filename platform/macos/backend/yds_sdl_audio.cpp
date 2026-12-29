#include "yds_sdl_audio.h"

#include <SDL.h>

#include <algorithm>
#include <cstring>

// ------------------------------------------------------------------- Buffer

ysSdlAudioBuffer::ysSdlAudioBuffer() : ysAudioBuffer(API::Sdl) {
    /* void */
}

ysSdlAudioBuffer::~ysSdlAudioBuffer() {
    /* void */
}

ysError ysSdlAudioBuffer::Initialize(SampleOffset samples, const ysAudioParameters &parameters) {
    YDS_ERROR_DECLARE("Initialize");

    YDS_NESTED_ERROR_CALL(ysAudioBuffer::Initialize(samples, parameters));
    m_buffer.assign(parameters.GetSizeFromSamples(samples), 0);

    return YDS_ERROR_RETURN(ysError::None);
}

ysError ysSdlAudioBuffer::EditBuffer(void *data) {
    YDS_ERROR_DECLARE("EditBuffer");

    memcpy(m_buffer.data(), data, m_buffer.size());

    return YDS_ERROR_RETURN(ysError::None);
}

ysError ysSdlAudioBuffer::EditBufferSegment(void *data, SampleOffset samples, SampleOffset offset) {
    YDS_ERROR_DECLARE("EditBufferSegment");

    if (offset + samples > m_samples) return YDS_ERROR_RETURN(ysError::OutOfBounds);
    memcpy(
        m_buffer.data() + m_audioParameters.GetSizeFromSamples(offset),
        data,
        m_audioParameters.GetSizeFromSamples(samples));

    return YDS_ERROR_RETURN(ysError::None);
}

// ------------------------------------------------------------------- Source

ysSdlAudioSource::ysSdlAudioSource() : ysAudioSource(API::Sdl) {
    m_cursor = 0;
    m_gain = 1.0f;
    m_loop = false;
    m_streaming = false;
    m_finished = false;
    m_period = 0;
    m_deviceId = 0;
}

ysSdlAudioSource::~ysSdlAudioSource() {
    if (m_deviceId != 0) SDL_CloseAudioDevice(m_deviceId);
}

ysError ysSdlAudioSource::Open(const ysAudioParameters &parameters, SampleOffset size) {
    YDS_ERROR_DECLARE("Open");

    m_audioParameters = parameters;
    m_bufferSize = size;
    m_buffer.assign(parameters.GetSizeFromSamples(size), 0);

    SDL_AudioSpec desired, obtained;
    SDL_zero(desired);
    desired.freq = parameters.m_sampleRate;
    desired.format = parameters.m_bitsPerSample == 8 ? AUDIO_U8 : AUDIO_S16SYS;
    desired.channels = static_cast<Uint8>(parameters.m_channelCount);
    desired.samples = 256;
    desired.callback = AudioCallback;
    desired.userdata = this;

    // No changes are allowed so SDL converts to the format of the device
    m_deviceId = SDL_OpenAudioDevice(nullptr, 0, &desired, &obtained, 0);
    if (m_deviceId == 0) {
        SDL_LogError(SDL_LOG_CATEGORY_AUDIO, "Could not open audio device: %s", SDL_GetError());
        return YDS_ERROR_RETURN(ysError::ApiError);
    }

    m_period = obtained.samples;

    return YDS_ERROR_RETURN(ysError::None);
}

void ysSdlAudioSource::AudioCallback(void *data, unsigned char *stream, int length) {
    ysSdlAudioSource *source = static_cast<ysSdlAudioSource *>(data);
    source->Render(
        reinterpret_cast<char *>(stream),
        source->m_audioParameters.GetSamplesFromSize(length));
}

void ysSdlAudioSource::Render(char *target, SampleOffset samples) {
    const size_t stride = m_audioParameters.GetSizeFromSamples(1);
    const bool is8Bit = m_audioParameters.m_bitsPerSample == 8;
    const char *start = target;
    const size_t total = samples * stride;

    SampleOffset cursor = m_cursor.load(std::memory_order_relaxed);
    while (samples > 0 && !m_finished) {
        const SampleOffset n = std::min(samples, m_bufferSize - cursor);
        char *segment = m_buffer.data() + cursor * stride;

        memcpy(target, segment, n * stride);

        // A late frame should be heard as silence and not as a repeat of
        // whatever was streamed on the previous trip around the buffer.
        if (m_streaming) memset(segment, 0, n * stride);

        target += n * stride;
        samples -= n;
        cursor += n;

        if (cursor >= m_bufferSize) {
            cursor = 0;
            if (!m_loop) m_finished = true;
        }
    }

    memset(target, is8Bit ? 0x80 : 0, samples * stride);

    const float gain = m_gain.load(std::memory_order_relaxed);
    if (gain != 1.0f && !is8Bit) {
        int16_t *output = reinterpret_cast<int16_t *>(const_cast<char *>(start));
        for (size_t i = 0; i < total / sizeof(int16_t); ++i) {
            output[i] = static_cast<int16_t>(output[i] * gain);
        }
    }

    m_cursor.store(cursor, std::memory_order_release);
}

ysError ysSdlAudioSource::LockEntireBuffer(void **buffer, SampleOffset *samples) {
    YDS_ERROR_DECLARE("LockEntireBuffer");

    YDS_NESTED_ERROR_CALL(ysAudioSource::LockEntireBuffer(buffer, samples));
    *buffer = m_buffer.data();

    return YDS_ERROR_RETURN(ysError::None);
}

ysError ysSdlAudioSource::LockBufferSegment(
    SampleOffset offset, SampleOffset samples,
    void **segment1, SampleOffset *size1,
    void **segment2, SampleOffset *size2)
{
    YDS_ERROR_DECLARE("LockBufferSegment");

    YDS_NESTED_ERROR_CALL(
        ysAudioSource::LockBufferSegment(offset, samples, segment1, size1, segment2, size2));

    // The caller writes ahead of the play cursor so the regions are disjoint
    *segment1 = m_buffer.data() + m_audioParameters.GetSizeFromSamples(offset % m_bufferSize);
    *segment2 = m_buffer.data();
    m_streaming = true;

    return YDS_ERROR_RETURN(ysError::None);
}

ysError ysSdlAudioSource::SetDataBuffer(ysAudioBuffer *buffer) {
    YDS_ERROR_DECLARE("SetDataBuffer");

    YDS_NESTED_ERROR_CALL(ysAudioSource::SetDataBuffer(buffer));

    const ysSdlAudioBuffer *source = static_cast<ysSdlAudioBuffer *>(buffer);
    memcpy(
        m_buffer.data(),
        source->GetBuffer(),
        std::min<size_t>(m_buffer.size(), source->GetBufferSize()));

    return YDS_ERROR_RETURN(ysError::None);
}

ysError ysSdlAudioSource::SetMode(Mode mode) {
    YDS_ERROR_DECLARE("SetMode");

    YDS_NESTED_ERROR_CALL(ysAudioSource::SetMode(mode));
    if (m_deviceId == 0) return YDS_ERROR_RETURN(ysError::InvalidOperation);

    if (mode != Mode::Stop) {
        m_loop = (mode == Mode::Loop);
        m_finished = false;
    }

    SDL_PauseAudioDevice(m_deviceId, mode == Mode::Stop ? 1 : 0);

    return YDS_ERROR_RETURN(ysError::None);
}

ysError ysSdlAudioSource::SetVolume(float volume) {
    YDS_ERROR_DECLARE("SetVolume");

    YDS_NESTED_ERROR_CALL(ysAudioSource::SetVolume(volume));
    m_gain = std::clamp(volume, 0.0f, 1.0f);

    return YDS_ERROR_RETURN(ysError::None);
}

SampleOffset ysSdlAudioSource::GetCurrentPosition() {
    return m_cursor.load(std::memory_order_acquire);
}

SampleOffset ysSdlAudioSource::GetCurrentWritePosition() {
    if (m_bufferSize == 0) return 0;

    // The next period may be consumed at any time
    return (GetCurrentPosition() + m_period) % m_bufferSize;
}

void ysSdlAudioSource::Seek(SampleOffset offset) {
    if (m_deviceId == 0) return;

    SDL_LockAudioDevice(m_deviceId);
    m_cursor = offset % m_bufferSize;
    SDL_UnlockAudioDevice(m_deviceId);
}

ysError ysSdlAudioSource::Destroy() {
    YDS_ERROR_DECLARE("Destroy");

    if (m_deviceId != 0) SDL_CloseAudioDevice(m_deviceId);
    m_deviceId = 0;

    return YDS_ERROR_RETURN(ysError::None);
}

// ------------------------------------------------------------------- Device

ysSdlAudioDevice::ysSdlAudioDevice() : ysAudioDevice(API::Sdl) {
    /* void */
}

ysSdlAudioDevice::~ysSdlAudioDevice() {
    // Stops the callbacks before the buffers are released
    m_audioSources.Clear();
}

ysAudioBuffer *ysSdlAudioDevice::CreateBuffer(const ysAudioParameters *parameters, SampleOffset size) {
    ysSdlAudioBuffer *buffer = m_audioBuffers.NewGeneric<ysSdlAudioBuffer>();
    buffer->Initialize(size, *parameters);

    return buffer;
}

ysAudioSource *ysSdlAudioDevice::CreateSource(const ysAudioParameters *parameters, SampleOffset size) {
    ysSdlAudioSource *source = m_audioSources.NewGeneric<ysSdlAudioSource>();
    source->Open(*parameters, size);

    return source;
}

ysAudioSource *ysSdlAudioDevice::CreateSource(ysAudioBuffer *sourceBuffer) {
    ysAudioSource *source =
        CreateSource(sourceBuffer->GetAudioParameters(), sourceBuffer->GetSampleCount());
    source->SetDataBuffer(sourceBuffer);

    return source;
}

void ysSdlAudioDevice::UpdateAudioSources() {
    for (int i = m_audioSources.GetNumObjects() - 1; i >= 0; --i) {
        ysSdlAudioSource *source = static_cast<ysSdlAudioSource *>(m_audioSources.Get(i));
        if (source->GetBufferMode() == ysAudioSource::Mode::PlayOnce && source->IsFinished()) {
            m_audioSources.Delete(i);
        }
    }
}

// ------------------------------------------------------------------- System

ysSdlAudioSystem::ysSdlAudioSystem() : ysAudioSystem(API::Sdl) {
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) {
        SDL_LogError(SDL_LOG_CATEGORY_AUDIO, "Could not initialize audio: %s", SDL_GetError());
    }
}

ysSdlAudioSystem::~ysSdlAudioSystem() {
    m_devices.Clear();
    SDL_QuitSubSystem(SDL_INIT_AUDIO);
}

void ysSdlAudioSystem::EnumerateDevices() {
    ysAudioSystem::EnumerateDevices();

    // Sources follow the default output device
    m_devices.NewGeneric<ysSdlAudioDevice>()->SetDeviceName("Default");
}
