#include <iostream>
#include <vector>
#include <algorithm>
#include <optional>
#include <queue>
#include <format>

using namespace std;

template<typename... Args>
void print(format_string<Args...> fmt, Args&&... args) {
    cout << format(fmt, forward<Args>(args)...);
}

template<typename... Args>
void println(format_string<Args...> fmt, Args&&... args) {
    print(fmt, forward<Args>(args)...);
    cout << '\n';
}

struct TestCase {
    vector<vector<int>> courses;
    int answer;
};

int schedule(vector<vector<int>>& courses) {
    sort(courses.begin(), courses.end(), [](const auto& a, const auto& b) {
        return a[1] < b[1];
    });

    // for (const auto& course : courses) {
    //     print("({}, {}) ", course[0], course[1]);
    // }
    // println("");

    priority_queue<int> q;

    int day = 0;
    int took = 0;

    for (const auto& course : courses) {
        if (day + course[0] <= course[1]) {
            day += course[0];
            q.push(course[0]);
            took++;
            continue;
        }

        if (!q.empty() && course[0] < q.top() && day - q.top() + course[0] <= course[1]) {
            day -= q.top() - course[0];
            q.pop();
            q.push(course[0]);
        }
    }

    return took;
}

int main() {
    vector<TestCase> cases = {
        {
            {{100, 200}, {200, 1300}, {1000, 1250}, {2000, 3200}},
            3
        },
        {
            {{1, 2}},
            1
        },
        {
            {{3, 2}, {4, 3}},
            0
        },
        {
            {{100, 100}, {1, 101}, {2, 102}, {3, 103}},
            3
        },
        {
            {{7, 17}, {3, 12}, {10, 20}, {9, 10}, {5, 20}, {10, 19}, {4, 18}},
            4
        }
    };

    optional<int> t = nullopt;
    // t = 4;

    if (t.has_value()) {
        auto test = cases[*t];

        int actual = schedule(test.courses);

        if (actual != test.answer) {
            cout << "Idiot\n";
        }
    } else {
        for (auto& test: cases) {
            int actual = schedule(test.courses);

            if (actual != test.answer) {
                cout << "Idiot\n";
            } else {
                cout << "YES!\n";
            }
        }
    }

    return 0;
}