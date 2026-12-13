#include "fft.h"
#include "fft_bench_input.h"
#include "io.h"

int main(void)
{
#ifndef FFT_BENCH_BASELINE
    if (fft_forward_q15(fft_bench_data, FFT_BENCH_SIZE) != FFT_OK) {
        IO_LED = 0xbad;
        while (1) {
        }
    }
#endif
    for (int i = 0; i < FFT_BENCH_SIZE; ++i) {
        io_buf_uint[i] = ((unsigned)(uint16_t)fft_bench_data[i].im << 16u) |
                         (uint16_t)fft_bench_data[i].re;
    }
    IO_LED = 0x55aa55aa;
    while (1) {
    }
}
