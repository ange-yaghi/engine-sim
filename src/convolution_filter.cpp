#include "../include/convolution_filter.h"

#include <assert.h>
#include <string.h>

#if defined(__APPLE__)
#include <Accelerate/Accelerate.h>
#else
#define POCKETFFT_NO_MULTITHREADING
#define POCKETFFT_CACHE_SIZE 0
#include "../dependencies/pocketfft/pocketfft_hdronly.h"

#include <new>
#endif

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
    m_shiftRegister = new float[samples];
    m_impulseResponse = new float[samples];

    memset(m_shiftRegister, 0, sizeof(float) * samples);
    memset(m_impulseResponse, 0, sizeof(float) * samples);
}

void ConvolutionFilter::destroy() {
    delete[] m_shiftRegister;
    delete[] m_impulseResponse;
    m_shiftRegister = nullptr;
    m_impulseResponse = nullptr;
#if defined(__APPLE__)
    if (m_fftSetup != nullptr) vDSP_destroy_fftsetup(static_cast<FFTSetup>(m_fftSetup));
    m_fftSetup = nullptr;
    delete[] m_hRe;
    delete[] m_hIm;
    delete[] m_xRe;
    delete[] m_xIm;
    m_hRe = m_hIm = m_xRe = m_xIm = nullptr;
    m_fftTried = m_fftReady = false;
#else
    delete static_cast<pocketfft::detail::pocketfft_r<float> *>(m_fftPlan);
    m_fftPlan = nullptr;
    delete[] m_hRe;
    delete[] m_hIm;
    delete[] m_xRe;
    delete[] m_xIm;
    m_hRe = m_hIm = m_xRe = m_xIm = nullptr;
    m_fftTried = m_fftReady = false;
#endif
}

#if defined(__APPLE__)
// nfs-mac: called on the first sample (the synthesizer fills the impulse response after initialize()).
bool ConvolutionFilter::prepareFft() {
    m_fftTried = true;
    if (m_sampleCount < 2 * kBlock) return false;
    constexpr int log2n = 8;  // FFT size 2 x kBlock = 256
    static_assert((1 << log2n) == 2 * kBlock, "FFT size");
    FFTSetup setup = vDSP_create_fftsetup(log2n, FFT_RADIX2);
    if (setup == nullptr) return false;
    m_fftSetup = setup;
    m_partitions = (m_sampleCount + kBlock - 1) / kBlock;
    const size_t n = size_t(m_partitions) * kBlock;
    m_hRe = new float[n];
    m_hIm = new float[n];
    m_xRe = new float[n]();
    m_xIm = new float[n]();
    for (int p = 0; p < m_partitions; ++p) {
        memset(m_tmp, 0, sizeof m_tmp);
        const int left = m_sampleCount - p * kBlock;
        const int count = left < kBlock ? left : kBlock;
        memcpy(m_tmp, m_impulseResponse + p * kBlock, sizeof(float) * size_t(count));
        DSPSplitComplex h = {m_hRe + p * kBlock, m_hIm + p * kBlock};
        vDSP_ctoz(reinterpret_cast<const DSPComplex *>(m_tmp), 2, &h, 1, kBlock);
        vDSP_fft_zrip(setup, &h, 1, log2n, FFT_FORWARD);
    }
    memset(m_in, 0, sizeof m_in);
    memset(m_out, 0, sizeof m_out);
    m_fdlPos = 0;
    m_pos = 0;
    return true;
}

// nfs-mac: one block through every partition (overlap-save: the last kBlock samples of the inverse are valid).
void ConvolutionFilter::processBlock() {
    constexpr int log2n = 8;
    FFTSetup setup = static_cast<FFTSetup>(m_fftSetup);
    DSPSplitComplex x = {m_xRe + m_fdlPos * kBlock, m_xIm + m_fdlPos * kBlock};
    vDSP_ctoz(reinterpret_cast<const DSPComplex *>(m_in), 2, &x, 1, kBlock);
    vDSP_fft_zrip(setup, &x, 1, log2n, FFT_FORWARD);

    memset(m_accRe, 0, sizeof m_accRe);
    memset(m_accIm, 0, sizeof m_accIm);
    float dc = 0, nyquist = 0;  // packed: element 0 holds DC (real part) and Nyquist (imaginary part), both real
    DSPSplitComplex acc = {m_accRe + 1, m_accIm + 1};
    for (int p = 0; p < m_partitions; ++p) {
        const int q = (m_fdlPos - p + m_partitions) % m_partitions;  // the input block p blocks ago
        float *xr = m_xRe + q * kBlock, *xi = m_xIm + q * kBlock;
        float *hr = m_hRe + p * kBlock, *hi = m_hIm + p * kBlock;
        dc += xr[0] * hr[0];
        nyquist += xi[0] * hi[0];
        DSPSplitComplex xs = {xr + 1, xi + 1}, hs = {hr + 1, hi + 1};
        vDSP_zvma(&xs, 1, &hs, 1, &acc, 1, &acc, 1, kBlock - 1);
    }
    m_accRe[0] = dc;
    m_accIm[0] = nyquist;
    DSPSplitComplex y = {m_accRe, m_accIm};
    vDSP_fft_zrip(setup, &y, 1, log2n, FFT_INVERSE);
    vDSP_ztoc(&y, 1, reinterpret_cast<DSPComplex *>(m_tmp), 2, kBlock);
    // vDSP's forward real FFT is 2x the DFT (input and IR: 4x) and its inverse N x: 1 / (4 N), N = 2 kBlock.
    const float scale = 1.0f / (8.0f * kBlock);
    vDSP_vsmul(m_tmp + kBlock, 1, &scale, m_out, 1, kBlock);

    m_fdlPos = (m_fdlPos + 1) % m_partitions;
    memcpy(m_in, m_in + kBlock, sizeof(float) * kBlock);
}
#else
// nfs-mac: the vDSP path above, with pocketfft's real FFT. pocketfft works in place in FFTPACK's half-complex order
// [r0, r1, i1, ..., r(N/2-1), i(N/2-1), r(N/2)]; the spectra are kept split (re[0] = DC, im[0] = Nyquist, as vDSP
// packs them) so the multiply-accumulate over partitions is a plain loop the compiler vectorizes. pocketfft is
// unnormalized: forward 1, inverse N, so the inverse is scaled by 1 / N, N = 2 kBlock. Each exec() allocates a
// 2 kBlock scratch buffer (two small allocations per kBlock samples).
namespace {
    using RealFft = pocketfft::detail::pocketfft_r<float>;

    void unpackHalfComplex(const float *c, float *re, float *im, int half) {
        re[0] = c[0];
        im[0] = c[2 * half - 1];
        for (int k = 1; k < half; ++k) {
            re[k] = c[2 * k - 1];
            im[k] = c[2 * k];
        }
    }

    void packHalfComplex(const float *re, const float *im, float *c, int half) {
        c[0] = re[0];
        c[2 * half - 1] = im[0];
        for (int k = 1; k < half; ++k) {
            c[2 * k - 1] = re[k];
            c[2 * k] = im[k];
        }
    }
}

// nfs-mac: called on the first sample (the synthesizer fills the impulse response after initialize()).
bool ConvolutionFilter::prepareFft() {
    m_fftTried = true;
    if (m_sampleCount < 2 * kBlock) return false;
    RealFft *plan = nullptr;
    try {
        plan = new RealFft(2 * kBlock);
    } catch (...) {
        return false;
    }
    m_fftPlan = plan;
    m_partitions = (m_sampleCount + kBlock - 1) / kBlock;
    const size_t n = size_t(m_partitions) * kBlock;
    m_hRe = new float[n];
    m_hIm = new float[n];
    m_xRe = new float[n]();
    m_xIm = new float[n]();
    for (int p = 0; p < m_partitions; ++p) {
        memset(m_tmp, 0, sizeof m_tmp);
        const int left = m_sampleCount - p * kBlock;
        const int count = left < kBlock ? left : kBlock;
        memcpy(m_tmp, m_impulseResponse + p * kBlock, sizeof(float) * size_t(count));
        plan->exec(m_tmp, 1.0f, true);
        unpackHalfComplex(m_tmp, m_hRe + p * kBlock, m_hIm + p * kBlock, kBlock);
    }
    memset(m_in, 0, sizeof m_in);
    memset(m_out, 0, sizeof m_out);
    m_fdlPos = 0;
    m_pos = 0;
    return true;
}

// nfs-mac: one block through every partition (overlap-save: the last kBlock samples of the inverse are valid).
void ConvolutionFilter::processBlock() {
    const RealFft *plan = static_cast<const RealFft *>(m_fftPlan);
    memcpy(m_tmp, m_in, sizeof m_tmp);
    plan->exec(m_tmp, 1.0f, true);
    unpackHalfComplex(m_tmp, m_xRe + m_fdlPos * kBlock, m_xIm + m_fdlPos * kBlock, kBlock);

    memset(m_accRe, 0, sizeof m_accRe);
    memset(m_accIm, 0, sizeof m_accIm);
    float dc = 0, nyquist = 0;
    for (int p = 0; p < m_partitions; ++p) {
        const int q = (m_fdlPos - p + m_partitions) % m_partitions;  // the input block p blocks ago
        const float *xr = m_xRe + q * kBlock, *xi = m_xIm + q * kBlock;
        const float *hr = m_hRe + p * kBlock, *hi = m_hIm + p * kBlock;
        dc += xr[0] * hr[0];
        nyquist += xi[0] * hi[0];
        for (int k = 1; k < kBlock; ++k) {
            const float ar = xr[k], ai = xi[k], br = hr[k], bi = hi[k];
            m_accRe[k] += ar * br - ai * bi;
            m_accIm[k] += ar * bi + ai * br;
        }
    }
    m_accRe[0] = dc;
    m_accIm[0] = nyquist;
    packHalfComplex(m_accRe, m_accIm, m_tmp, kBlock);
    plan->exec(m_tmp, 1.0f / (2 * kBlock), false);
    memcpy(m_out, m_tmp + kBlock, sizeof(float) * kBlock);

    m_fdlPos = (m_fdlPos + 1) % m_partitions;
    memcpy(m_in, m_in + kBlock, sizeof(float) * kBlock);
}
#endif

float ConvolutionFilter::f(float sample) {
    if (!m_fftTried) m_fftReady = prepareFft();
    if (m_fftReady) {  // nfs-mac: the FFT form (kBlock samples of latency)
        m_in[kBlock + m_pos] = sample;
        const float result = m_out[m_pos];
        if (++m_pos == kBlock) {
            processBlock();
            m_pos = 0;
        }
        return result;
    }
    m_shiftRegister[m_shiftOffset] = sample;

    float result = 0;
    for (int i = 0; i < m_sampleCount - m_shiftOffset; ++i) {
        result += m_impulseResponse[i] * m_shiftRegister[i + m_shiftOffset];
    }

    for (int i = m_sampleCount - m_shiftOffset; i < m_sampleCount; ++i) {
        result += m_impulseResponse[i] * m_shiftRegister[i - (m_sampleCount - m_shiftOffset)];
    }

    m_shiftOffset = (m_shiftOffset - 1 + m_sampleCount) % m_sampleCount;

    return result;
}
