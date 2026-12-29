#include "../include/convolution_filter.h"

#include <assert.h>
#include <string.h>

namespace {
    // Independent partial sums allow the compiler to vectorize the loop, which
    // it can't do with a single sum since float addition isn't associative
    float dotProduct(const float *a, const float *b, int n) {
        constexpr int Lanes = 32;

        float sums[Lanes] = {};
        int i = 0;
        for (; i + Lanes <= n; i += Lanes) {
            for (int j = 0; j < Lanes; ++j) {
                sums[j] += a[i + j] * b[i + j];
            }
        }

        float result = 0;
        for (int j = 0; j < Lanes; ++j) {
            result += sums[j];
        }

        for (; i < n; ++i) {
            result += a[i] * b[i];
        }

        return result;
    }
} /* namespace */

ConvolutionFilter::ConvolutionFilter() {
    m_shiftRegister = nullptr;
    m_impulseResponse = nullptr;

    m_shiftOffset = 0;
    m_sampleCount = 0;
}

ConvolutionFilter::~ConvolutionFilter() {
    assert(m_shiftRegister == nullptr);
    assert(m_impulseResponse == nullptr);
}

void ConvolutionFilter::initialize(int samples) {
    m_sampleCount = samples;
    m_shiftOffset = 0;
    m_shiftRegister = new float[(size_t)samples * 2];
    m_impulseResponse = new float[samples];

    memset(m_shiftRegister, 0, sizeof(float) * samples * 2);
    memset(m_impulseResponse, 0, sizeof(float) * samples);
}

void ConvolutionFilter::destroy() {
    delete[] m_shiftRegister;
    delete[] m_impulseResponse;

    m_shiftRegister = nullptr;
    m_impulseResponse = nullptr;
    m_shiftOffset = 0;
    m_sampleCount = 0;
}

float ConvolutionFilter::f(float sample) {
    if (m_sampleCount == 0) return 0;

    // Each sample is stored twice so that the most recent m_sampleCount samples
    // are always contiguous
    m_shiftRegister[m_shiftOffset] = sample;
    m_shiftRegister[m_shiftOffset + m_sampleCount] = sample;

    const float result =
        dotProduct(m_impulseResponse, m_shiftRegister + m_shiftOffset, m_sampleCount);

    m_shiftOffset = (m_shiftOffset == 0)
        ? m_sampleCount - 1
        : m_shiftOffset - 1;

    return result;
}
