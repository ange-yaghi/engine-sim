// Portable implementation of the class declared in yds_windows_audio_wave_file.h

#include "yds_windows_audio_wave_file.h"

#include <cstring>

namespace {
    uint32_t Read32(const unsigned char *p) {
        return p[0] | (p[1] << 8) | (p[2] << 16) | (static_cast<uint32_t>(p[3]) << 24);
    }

    uint16_t Read16(const unsigned char *p) {
        return static_cast<uint16_t>(p[0] | (p[1] << 8));
    }
}

ysWindowsAudioWaveFile::ysWindowsAudioWaveFile() : ysAudioFile(Platform::Sdl, AudioFormat::Wave) {
    m_file = nullptr;
    m_dataSegmentOffset = 0;
}

ysWindowsAudioWaveFile::~ysWindowsAudioWaveFile() {
    DestroyInternalBuffer();
    if (m_file != nullptr) fclose(m_file);
}

ysAudioFile::Error ysWindowsAudioWaveFile::OpenFile(const char *fname) {
    const Error error = ysAudioFile::OpenFile(fname);
    if (error != Error::None) return error;

    FILE *file = fopen(fname, "rb");
    if (file == nullptr) return Error::CouldNotOpenFile;

    unsigned char riff[12];
    if (fread(riff, 1, sizeof(riff), file) != sizeof(riff)
        || memcmp(riff, "RIFF", 4) != 0
        || memcmp(riff + 8, "WAVE", 4) != 0)
    {
        fclose(file);
        return Error::InvalidFileFormat;
    }

    bool foundFormat = false;
    unsigned int blockAlign = 0;
    unsigned char header[8];
    while (fread(header, 1, sizeof(header), file) == sizeof(header)) {
        const uint32_t size = Read32(header + 4);

        if (memcmp(header, "fmt ", 4) == 0) {
            unsigned char format[16];
            if (size < sizeof(format) || fread(format, 1, sizeof(format), file) != sizeof(format)) break;

            m_audioParameters.m_channelCount = Read16(format + 2);
            m_audioParameters.m_sampleRate = static_cast<int>(Read32(format + 4));
            blockAlign = Read16(format + 12);
            if (m_audioParameters.m_channelCount == 0 || blockAlign == 0) break;

            m_audioParameters.m_bitsPerSample = (blockAlign / m_audioParameters.m_channelCount) * 8;
            foundFormat = true;

            // Chunks are padded to an even size
            fseek(file, static_cast<long>(size - sizeof(format) + (size & 1)), SEEK_CUR);
        }
        else if (memcmp(header, "data", 4) == 0) {
            if (!foundFormat || size == 0) break;

            m_file = file;
            m_dataSegmentOffset = static_cast<unsigned int>(ftell(file));
            m_sampleCount = size / blockAlign;
            m_fileOpen = true;

            return Error::None;
        }
        else {
            fseek(file, static_cast<long>(size) + (size & 1), SEEK_CUR);
        }
    }

    fclose(file);
    return Error::InvalidFileFormat;
}

ysAudioFile::Error ysWindowsAudioWaveFile::CloseFile() {
    const Error error = ysAudioFile::CloseFile();
    if (error != Error::None) return error;

    fclose(m_file);
    m_file = nullptr;
    m_fileOpen = false;

    return Error::None;
}

ysAudioFile::Error ysWindowsAudioWaveFile::GenericRead(SampleOffset offset, SampleOffset size, void *buffer) {
    const Error error = ysAudioFile::GenericRead(offset, size, buffer);
    if (error != Error::None) return error;

    const size_t bytes = m_audioParameters.GetSizeFromSamples(size);
    fseek(m_file, static_cast<long>(m_audioParameters.GetSizeFromSamples(offset)) + m_dataSegmentOffset, SEEK_SET);

    return fread(buffer, 1, bytes, m_file) == bytes
        ? Error::None
        : Error::FileReadError;
}
