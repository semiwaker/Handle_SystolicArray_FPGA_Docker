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

float get_accuracy(vector<short> &A, vector<short> &B)
{
    float diff_sum = 0.0;
    for (unsigned i = 0; i != A.size(); ++i)
    {
        diff_sum += float(abs(A[i] - B[i])) / (abs(A[i]) + 1e-6);
    }
    return diff_sum / A.size();
}

void run_golden(int K, int C, int W, int H, int RX, int RY, vector<short> &input, vector<short> &weight, vector<short> &output)
{
    for (int c = 0; c != C; ++c)
        for (int w = 0; w != W; ++w)
            for (int h = 0; h != H; ++h)
                output[c * W * H + h * W + w] = 0;
    for (int c = 0; c != C; ++c)
        for (int k = 0; k != K; ++k)
            for (int w = 0; w != W; ++w)
                for (int h = 0; h != H; ++h)
                    for (int rx = 0; rx != RX; ++rx)
                        for (int ry = 0; ry != RY; ++ry)
                            output[c * W * H + h * W + w] += ((int(input[k * (W + RX - 1) * (H + RY - 1) + (h + ry) * (W + RX - 1) + w + rx]) * int(weight[c * (K * RX * RY) + ry * (K * RX) + rx * K + k])) >> 8) & 0xffff;
}

int main(int argc, char **argv)
{
    if (argc < 7)
    {
        cout << "Usage: ./cpu_compare input_file weight_file output_file K C W H" << endl;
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
    vector<short> output(C * W * H);
    vector<short> output_kernel(C * W * H);

    ifstream input_file(argv[1], ios::binary);
    ifstream weight_file(argv[2], ios::binary);
    input_file.read(reinterpret_cast<char *>(input.data()), input.size() * sizeof(short));
    weight_file.read(reinterpret_cast<char *>(weight.data()), weight.size() * sizeof(short));

    ifstream output_file(argv[3], ios::binary);
    output_file.read(reinterpret_cast<char *>(output_kernel.data()), output_kernel.size() * sizeof(short));

    cout << "Running CPU results" << endl;
    auto t = chrono::high_resolution_clock::now();
    run_golden(K, C, W, H, RX, RY, input, weight, output);
    chrono::duration<double> t_golden = chrono::high_resolution_clock::now() - t;
    cout << "Finished using " << t_golden.count() << "s" << endl;

    auto avg_diff = get_accuracy(output, output_kernel);
    cout << setprecision(4) << "Avg difference: " << avg_diff << endl;

    return 0;
}
