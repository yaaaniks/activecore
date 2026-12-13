#include "fft.h"
#include "fft_twiddle_q15.h"

typedef struct {
    int32_t re;
    int32_t im;
} complex_wide;

/* Round to nearest */
static int32_t round_shift(int32_t value, unsigned bits)
{
    const int32_t magnitude = value < 0 ? -value : value;
    const int32_t half = INT32_C(1) << (bits - 1u);
    const int32_t rounded = (magnitude + half) >> bits;
    return value < 0 ? -rounded : rounded;
}

static int16_t narrow_q15(int32_t value)
{
    if (value > INT16_MAX)
        return INT16_MAX;
    if (value < INT16_MIN)
        return INT16_MIN;
    return (int16_t)value;
}

static size_t bit_reverse(size_t value, unsigned bits)
{
    size_t reversed = 0;
    for (unsigned i = 0; i < bits; ++i) {
        reversed = (reversed << 1u) | (value & 1u);
        value >>= 1u;
    }
    return reversed;
}

/* Reconstruct exp(-2*pi*i*k/FFT_MAX_SIZE) */
static fft_complex_q15 twiddle(size_t k)
{
    const size_t quarter = FFT_MAX_SIZE / 4u;
    const int32_t sine = k <= quarter ? sine_q15[k] : sine_q15[2u * quarter - k];
    const int32_t cosine = k <= quarter ? sine_q15[quarter - k] : -(int32_t)sine_q15[k - quarter];
    const fft_complex_q15 result = {narrow_q15(cosine), narrow_q15(-sine)};
    return result;
}

/* b is a twiddle, |b| ~= 2^15, so each sum is at most sqrt(2) * 2^30 and fits int32_t */
static complex_wide multiply_q15(fft_complex_q15 a, fft_complex_q15 b)
{
    const int32_t re = (int32_t)a.re * b.re - (int32_t)a.im * b.im;
    const int32_t im = (int32_t)a.re * b.im + (int32_t)a.im * b.re;
    const complex_wide result = {round_shift(re, 15), round_shift(im, 15)};
    return result;
}

fft_result fft_forward_q15(fft_complex_q15 *data, size_t n)
{
    if (data == NULL || n == 0 || n > FFT_MAX_SIZE || (n & (n - 1u)) != 0)
        return FFT_INVALID_ARGUMENT;
    if (n == 1)
        return FFT_OK;

    unsigned bits = 0;
    for (size_t size = n; size > 1; size >>= 1u)
        ++bits;
    for (size_t i = 0; i < n; ++i) {
        const size_t q = bit_reverse(i, bits);
        if (i < q) {
            const fft_complex_q15 temporary = data[i];
            data[i] = data[q];
            data[q] = temporary;
        }
    }

    for (size_t length = 2; length <= n; length <<= 1u) {
        const size_t half = length / 2u;
        const size_t stride = FFT_MAX_SIZE / length;
        for (size_t base = 0; base < n; base += length) {
            for (size_t r = 0; r < half; ++r) {
                const size_t i = base + r;
                const fft_complex_q15 u = data[i];
                const complex_wide t = multiply_q15(data[i + half], twiddle(r * stride));
                data[i].re = narrow_q15(round_shift(u.re + t.re, 1));
                data[i].im = narrow_q15(round_shift(u.im + t.im, 1));
                data[i + half].re = narrow_q15(round_shift(u.re - t.re, 1));
                data[i + half].im = narrow_q15(round_shift(u.im - t.im, 1));
            }
        }
    }
    return FFT_OK;
}
