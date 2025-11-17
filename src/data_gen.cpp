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

int main(int argc, char **argv)
{
    if (argc < 7)
    {
        cout << "Usage: ./datagen input_file weight_file K C W H" << endl;
        return 1;
    }
    int K, C, W, H, RX = 3, RY = 3;
    K = atoi(argv[3]);
    C = atoi(argv[4]);
    W = atoi(argv[5]);
    H = atoi(argv[6]);
    int W1 = W + RX - 1;
    int H1 = H + RY - 1;
    vector<short> input(K * W1 * H1);
    vector<short> weight(K * C * RX * RY);

    random_device rd;
    auto randGen = mt19937(rd());
    auto dist = uniform_int_distribution<>(-256, 256);

    for (auto &i : input)
        i = dist(randGen);
    for (auto &i : weight)
        i = dist(randGen);

    ofstream input_file(argv[1], ios::binary);
    ofstream weight_file(argv[2], ios::binary);

    input_file.write(reinterpret_cast<const char *>(input.data()), input.size() * sizeof(short));
    weight_file.write(reinterpret_cast<const char *>(weight.data()), weight.size() * sizeof(short));

    return 0;
}