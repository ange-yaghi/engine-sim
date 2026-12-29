#ifndef YDS_SDL_AUDIO_H
#define YDS_SDL_AUDIO_H

#include "yds_audio_buffer.h"
#include "yds_audio_device.h"
#include "yds_audio_source.h"
#include "yds_audio_system.h"

#include <atomic>
#include <vector>

class ysSdlAudioBuffer : public ysAudioBuffer {
public:
    ysSdlAudioBuffer();
    virtual ~ysSdlAudioBuffer();

    virtual ysError Initialize(SampleOffset samples, const ysAudioParameters &parameters) override;
    virtual ysError EditBuffer(void *data) override;
    virtual ysError EditBufferSegment(void *data, SampleOffset samples, SampleOffset offset) override;

    const char *GetBuffer() const { return m_buffer.data(); }

protected:
    std::vector<char> m_buffer;
};

// Emulates a DirectSound secondary buffer: a circular buffer with a play cursor
// that is advanced by the audio thread while the application writes ahead of it.
class ysSdlAudioSource : public ysAudioSource {
public:
    ysSdlAudioSource();
    virtual ~ysSdlAudioSource();

    ysError Open(const ysAudioParameters &parameters, SampleOffset size);

    virtual ysError LockEntireBuffer(void **buffer, SampleOffset *samples) override;
    virtual ysError LockBufferSegment(
        SampleOffset offset, SampleOffset samples,
        void **segment1, SampleOffset *size1,
        void **segment2, SampleOffset *size2) override;

    virtual ysError SetDataBuffer(ysAudioBuffer *buffer) override;
    virtual ysError SetMode(Mode mode) override;
    virtual ysError SetVolume(float volume) override;

    virtual SampleOffset GetCurrentPosition() override;
    virtual SampleOffset GetCurrentWritePosition() override;
    virtual void Seek(SampleOffset offset) override;

    virtual ysError Destroy() override;

    bool IsFinished() const { return m_finished; }

protected:
    static void AudioCallback(void *data, unsigned char *stream, int length);
    void Render(char *target, SampleOffset samples);

    std::vector<char> m_buffer;
    std::atomic<SampleOffset> m_cursor;
    std::atomic<float> m_gain;
    std::atomic<bool> m_loop;
    std::atomic<bool> m_streaming;
    std::atomic<bool> m_finished;
    SampleOffset m_period;
    unsigned int m_deviceId;
};

class ysSdlAudioDevice : public ysAudioDevice {
public:
    ysSdlAudioDevice();
    virtual ~ysSdlAudioDevice();

    virtual ysAudioBuffer *CreateBuffer(const ysAudioParameters *parameters, SampleOffset size) override;
    virtual ysAudioSource *CreateSource(const ysAudioParameters *parameters, SampleOffset size) override;
    virtual ysAudioSource *CreateSource(ysAudioBuffer *sourceBuffer) override;
    virtual void UpdateAudioSources() override;
};

class ysSdlAudioSystem : public ysAudioSystem {
public:
    ysSdlAudioSystem();
    virtual ~ysSdlAudioSystem();

    virtual void EnumerateDevices() override;
};

#endif /* YDS_SDL_AUDIO_H */
