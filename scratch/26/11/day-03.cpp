#include <iostream>
#include <vector>

template <std::size_t N>
class ScoreTracker {
    std::array<int, N> scores;
    int total = 0;
    int size = 0;
public:
    void add_score(int score) {
        ++scores[score];
        total += score;
        ++size;
    }

    double get_mean() {
        return total / static_cast<double>(size);
    }

    double get_median() {
        int lower, higher;
        lower = higher = 1 + size / 2;

        if (size % 2 == 0) --lower;

        int lower_val, higher_val;
        lower_val = higher_val = -1;

        for (int i = 0; i < N; ++i) {
            if (lower > 0) {
                lower -= scores[i];

                if (lower < 1) {
                    lower_val = i;
                }
            }

            if (higher > 0) {
                higher -= scores[i];

                if (higher < 1) {
                    higher_val = i;
                }
            }

            if (lower < 1 && higher < 1) break;
        }

        return (lower_val + higher_val) / 2.0;
    }
};

struct TestCases {
    std::vector<int> scores;
    double mean;
    double med;
};

int main() {
    std::vector<TestCases> tests = {
        {
            {0},
            0,
            0
        },
        {
            {1, 1},
            1,
            1
        },
        {
            {1, 3},
            2,
            2
        },
        {
            {1, 100, 100},
            67,
            100
        }
    };

    int wrong = 0;

    for (const auto& test : tests) {
        ScoreTracker<101> scores{};

        for (const auto& score : test.scores) {
            scores.add_score(score);
        }

        double mean = scores.get_mean();
        double med = scores.get_median();

        if (mean != test.mean || med != test.med) {
            std::cout << "scores: ";
            for (const auto& score : test.scores) {
                std::cout << score << " ";
            }
            std::cout << "\n";
            std::cout << "mean: got " << mean << ", wanted " << test.mean << "\n";
            std::cout << "median: got " << med << ", wanted " << test.med << "\n\n";
            ++wrong;
        }
    }

    if (!wrong) {
        std::cout << "It worked!\n";
    }

    return 0;
}