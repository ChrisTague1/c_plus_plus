#include <iostream>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <optional>
#include <queue>

using namespace std;

int find_city(int n, const vector<vector<int>>& edges, int distance_threshold) {
    unordered_map<int, vector<pair<int, int>>> node_to_edges;

    for (const auto& edge : edges) {
        int a = edge[0];
        int b = edge[1];
        int w = edge[2];

        node_to_edges[a].emplace_back(b, w);
        node_to_edges[b].emplace_back(a, w);
    }

    for (const auto& [k, v] : node_to_edges) {
        cout << k << ":";
        for (const auto& [a, b] : v) {
            cout << " (" << a << ", " << b << ")";
        }
        cout << "\n";
    }

    int answer = 0;
    optional<int> count = nullopt;

    for (const auto& i : {2, 7}) {
    // for (int i = 0; i < n; ++i) {
        cout << "i = " << i << "\n";
        unordered_set<int> cities = {i};
        queue<pair<int, int>> next;
        next.emplace(i, distance_threshold);

        while (!next.empty()) {
            auto [a, w] = std::move(next.front());
            next.pop();

            cout << "\ta = " << a << ", w = " << w << "\n";

            for (const auto& [b, w2] : node_to_edges[a]) {
                if (w < w2) continue;

                auto it = cities.find(b);
                if (it != cities.end()) continue;

                cout << "\t\t" << b << " with " << (w - w2) << "\n";

                cities.insert(b);
                next.emplace(b, w - w2);
            }
        }

        if (!count.has_value() || cities.size() <= *count) {
            answer = i;
            count = cities.size();
        }
    }

    return answer;
}

struct TestCase {
    vector<vector<int>> edges;
    int n;
    int distance;
    int answer;
};

int main() {
    vector<TestCase> test_cases = {
        // {
        //     {{0, 1, 3}, {1, 2, 1}, {1, 3, 4}, {2, 3, 1}},
        //     4,
        //     4,
        //     3
        // },
        // {
        //     {{0, 1, 2}, {0, 4, 8}, {1, 2, 3}, {1, 4, 2}, {2, 3, 1}, {3, 4, 1}},
        //     5,
        //     2,
        //     0
        // },
        {
            {{3, 5, 9558}, {1, 2, 1079}, {1, 3, 8040}, {0, 1, 9258}, {4, 7, 7558}, {5, 6, 8196}, {3, 4, 7284}, {1, 5, 6327}, {0, 4, 5966}, {3, 6, 8575}, {2, 5, 8604}, {1, 7, 7782}, {4, 6, 2857}, {3, 7, 2336}, {0, 6, 6}, {5, 7, 2870}, {4, 5, 5055}, {0, 7, 2904}, {1, 6, 2458}, {0, 5, 3399}, {6, 7, 2202}, {0, 2, 3996}, {0, 3, 7495}, {1, 4, 2262}, {2, 6, 1390}},
            8,
            7937,
            7
        }
    };

    for (const auto& test_case : test_cases) {
        int answer = find_city(test_case.n, test_case.edges, test_case.distance);

        if (answer != test_case.answer) {
            cout << "Retard! " << answer << "\n";
        }
    }

    return 0;
}