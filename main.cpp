#include <iostream>
#include <vector>
#include <chrono>
#include <random>
#include "vector.h"

using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    fast_vector<int> v;
    v.reserve(n);

    for (int i = 0; i < n; ++i) {
        int x;
        cin >> x;
        v.push_back(x);
    }

    long long sum = 0;
    for (size_t i = 0; i < v.size(); ++i) {
        sum += v[i];
    }

    cout << sum << "\n";

    return 0;
}