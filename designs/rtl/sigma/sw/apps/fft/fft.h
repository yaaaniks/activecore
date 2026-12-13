#ifndef SIGMA_FFT_H
#define SIGMA_FFT_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define FFT_MAX_SIZE 1024u

typedef struct {
    int16_t re;
    int16_t im;
} fft_complex_q15;

typedef enum { FFT_OK = 0, FFT_INVALID_ARGUMENT = -1 } fft_result;

fft_result fft_forward_q15(fft_complex_q15 *data, size_t n);

#ifdef __cplusplus
}
#endif

#endif
