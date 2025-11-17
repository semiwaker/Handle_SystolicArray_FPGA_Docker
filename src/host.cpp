#include <xrt/xrt_device.h>
#include <experimental/xrt_xclbin.h>
#include <xrt/xrt_bo.h>
#include <xrt/xrt_kernel.h>

#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <algorithm>
#include <vector>
#include <random>
#include <tuple>
#include <chrono>
#include <iostream>
#include <iomanip>
#include <fstream>

using namespace std;

const int KERNEL_K = 8;
const int KERNEL_C = 8;
const int KERNEL_W = 28;
const int KERNEL_H = 28;
const int KERNEL_RX = 3;
const int KERNEL_RY = 3;
const int KERNEL_W1 = KERNEL_W + KERNEL_RX - 1;
const int KERNEL_H1 = KERNEL_H + KERNEL_RY - 1;

void calcIncs(int n, const unsigned int *ranges, const long long *coefs, long long *incs)
{
    for (int i = 0; i < n; ++i)
    {
        long long result = coefs[i];
        for (int j = 0; j < i; ++j)
            result -= (long long)(ranges[j] - 1) * coefs[j];
        incs[i] = result;
    }
}
void run_kernel(int K, int C, int W, int H, int RX, int RY, vector<short> &Input, vector<short> &Weight, vector<short> &Output, const char *path)
{
    unsigned int dev_index = 0;
    auto device = xrt::device(dev_index);
    cout << "Loading xclbin " << path << endl;
    auto xclbin_uuid = device.load_xclbin(path);
    cout << "Loading Kernel" << endl;
    auto krnl = xrt::kernel(device, xclbin_uuid, "rubickConv");

    auto bank_grp_arg0 = krnl.group_id(0);
    auto bank_grp_arg1 = krnl.group_id(1);
    auto bank_grp_arg2 = krnl.group_id(2);

    auto input_buffer = xrt::bo(device, K * KERNEL_W1 * KERNEL_H1 * (W / KERNEL_W) * (H / KERNEL_H) * 2, bank_grp_arg0);
    auto weight_buffer = xrt::bo(device, K * C * RX * RY * 2, bank_grp_arg1);
    auto output_buffer = xrt::bo(device, C * W * H * 2, bank_grp_arg2);

    auto input_map = input_buffer.map<short *>();
    auto weight_map = weight_buffer.map<short *>();
    auto output_map = output_buffer.map<short *>();

    cout << "Running accerlerator result" << endl;
    auto t = chrono::high_resolution_clock::now();

    int W1 = W + RX - 1;
    int H1 = H + RY - 1;

    for (int ox1 = 0; ox1 < W / KERNEL_W; ++ox1)
        for (int oy1 = 0; oy1 < H / KERNEL_H; ++oy1)
            for (int i = 0; i < K / KERNEL_K; ++i)
                for (int k = 0; k < KERNEL_K; ++k)
                    for (int iy = 0; iy < KERNEL_H1; ++iy)
                        copy(Input.begin() + ((i * KERNEL_K + k) * H1 + oy1 * KERNEL_H + iy) * W1 + ox1 * KERNEL_W,
                             Input.begin() + ((i * KERNEL_K + k) * H1 + oy1 * KERNEL_H + iy) * W1 + ox1 * KERNEL_W + KERNEL_W1,
                             input_map + ((((ox1 * (H / KERNEL_H) + oy1) * (K / KERNEL_K) + i) * KERNEL_K + k) * KERNEL_H1 + iy) * KERNEL_W1);

    for (int ox1 = 0; ox1 < W / KERNEL_W; ++ox1)
        for (int oy1 = 0; oy1 < H / KERNEL_H; ++oy1)
            for (int j = 0; j < C / KERNEL_C; ++j)
                for (int c = 0; c < KERNEL_C; ++c)
                    for (int oy = 0; oy < KERNEL_H; ++oy)
                        copy(Output.begin() + ((j * KERNEL_C + c) * H + oy1 * KERNEL_H + oy) * W + ox1 * KERNEL_W,
                             Output.begin() + ((j * KERNEL_C + c) * H + oy1 * KERNEL_H + oy) * W + ox1 * KERNEL_W + KERNEL_W,
                             output_map + ((((ox1 * (H / KERNEL_H) + oy1) * (C / KERNEL_C) + j) * KERNEL_C + c) * KERNEL_H + oy) * KERNEL_W);

    for (int j = 0; j < C / KERNEL_C; ++j)
        for (int i = 0; i < K / KERNEL_K; ++i)
            for (int c = 0; c < KERNEL_C; ++c)
                for (int rx = 0; rx < RX; ++rx)
                    for (int ry = 0; ry < RX; ++ry)
                        copy(Weight.begin() + (((j * KERNEL_C + c) * RY + ry) * RX + rx) * K + i * KERNEL_K,
                             Weight.begin() + (((j * KERNEL_C + c) * RY + ry) * RX + rx) * K + i * KERNEL_K + KERNEL_K,
                             weight_map + ((((j * (K / KERNEL_K) + i) * KERNEL_C + c) * RY + ry) * RX + rx) * KERNEL_K);

    const unsigned int ranges[4] = {unsigned(K / KERNEL_K), unsigned(C / KERNEL_C), unsigned(H / KERNEL_H), unsigned(W / KERNEL_W)};
    const long long iCoefs[4] = {KERNEL_K * KERNEL_H1 * KERNEL_W1 * 2, 0, K * KERNEL_H1 * KERNEL_W1 * 2, (H / KERNEL_H) * K * KERNEL_H1 * KERNEL_W1 * 2};
    const long long wCoefs[4] = {KERNEL_K * KERNEL_C * RX * RY * 2, K * KERNEL_C * RX * RY * 2, 0, 0};
    const long long oCoefs[4] = {0, KERNEL_C * KERNEL_H * KERNEL_W * 2, C * KERNEL_H * KERNEL_W * 2, H * C * KERNEL_W * 2};

    long long iIncs[4], wIncs[4], oIncs[4];
    calcIncs(4, ranges, iCoefs, iIncs);
    calcIncs(4, ranges, wCoefs, wIncs);
    calcIncs(4, ranges, oCoefs, oIncs);
    // for (int i = 0; i != 4; ++i)
    //     printf("%u ", ranges[i]);
    // printf("\n");
    // for (int i = 0; i != 4; ++i)
    //     printf("%lld ", iIncs[i]);
    // printf("\n");
    // for (int i = 0; i != 4; ++i)
    //     printf("%lld ", wIncs[i]);
    // printf("\n");
    // for (int i = 0; i != 4; ++i)
    //     printf("%lld ", oIncs[i]);
    // printf("\n");

    input_buffer.sync(XCL_BO_SYNC_BO_TO_DEVICE);
    weight_buffer.sync(XCL_BO_SYNC_BO_TO_DEVICE);
    output_buffer.sync(XCL_BO_SYNC_BO_TO_DEVICE);
    auto run = krnl(
        input_buffer,
        weight_buffer,
        output_buffer,
        ranges[0], ranges[1], ranges[2], ranges[3],
        iIncs[0], iIncs[1], iIncs[2], iIncs[3],
        wIncs[0], wIncs[1], wIncs[2], wIncs[3],
        oIncs[0], oIncs[1], oIncs[2], oIncs[3]);
    run.wait();

    output_buffer.sync(XCL_BO_SYNC_BO_FROM_DEVICE);

    for (int ox1 = 0; ox1 < W / KERNEL_W; ++ox1)
        for (int oy1 = 0; oy1 < H / KERNEL_H; ++oy1)
            for (int j = 0; j < C / KERNEL_C; ++j)
                for (int c = 0; c < KERNEL_C; ++c)
                    for (int oy = 0; oy < KERNEL_H; ++oy)
                        copy(output_map + ((((ox1 * (H / KERNEL_H) + oy1) * (C / KERNEL_C) + j) * KERNEL_C + c) * KERNEL_H + oy) * KERNEL_W,
                             output_map + ((((ox1 * (H / KERNEL_H) + oy1) * (C / KERNEL_C) + j) * KERNEL_C + c) * KERNEL_H + oy + 1) * KERNEL_W,
                             Output.begin() + ((j * KERNEL_C + c) * H + oy1 * KERNEL_H + oy) * W + ox1 * KERNEL_W);

    chrono::duration<double> t_kernel = chrono::high_resolution_clock::now() - t;
    cout << "Finished using " << t_kernel.count() << "s" << endl;
}

int main(int argc, char **argv)
{
    if (argc < 8)
    {
        cout << "Usage: ./host input_file weight_file output_file K C W H" << endl;
        return 1;
    }
    int K, C, W, H, RX = 3, RY = 3;
    K = atoi(argv[4]);
    C = atoi(argv[5]);
    W = atoi(argv[6]);
    H = atoi(argv[7]);
    int W1 = W + RX - 1;
    int H1 = H + RY - 1;
    vector<short> input(K * W1 * H1);
    vector<short> weight(K * C * RX * RY);

    ifstream input_file(argv[1], ios::binary);
    ifstream weight_file(argv[2], ios::binary);
    input_file.read(reinterpret_cast<char *>(input.data()), input.size() * sizeof(short));
    weight_file.read(reinterpret_cast<char *>(weight.data()), weight.size() * sizeof(short));

    int W2 = (W / KERNEL_W + bool(W % KERNEL_W)) * KERNEL_W;
    int H2 = (H / KERNEL_H + bool(H % KERNEL_H)) * KERNEL_H;
    vector<short> input16(K * (W2 + RX - 1) * (H2 + RY - 1));
    vector<short> output16(C * W2 * H2);
    vector<short> output_kernel(C * W * H);

    for (int k = 0; k != K; ++k)
        for (int h = 0; h != (H2 + RY - 1); ++h)
            for (int w = 0; w != (W2 + RX - 1); ++w)
                input16[(k * (H2 + RY - 1) + h) * (W2 + RX - 1) + w] = (w < W1 && h < H1) ? input[(k * H1 + h) * W1 + w] : 0;
    fill(output16.begin(), output16.end(), 0);

    run_kernel(K, C, W2, H2, RX, RY, input16, weight, output16, "./rubickConv.xclbin");

    for (int c = 0; c != C; ++c)
        for (int h = 0; h != H; ++h)
            for (int w = 0; w != W; ++w)
                output_kernel[(c * H + h) * W + w] = output16[(c * H2 + h) * W2 + w];

    ofstream output_file(argv[3], ios::binary);
    output_file.write(reinterpret_cast<char *>(output_kernel.data()), output_kernel.size() * sizeof(short));

    return 0;
}