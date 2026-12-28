// Chapter 2: references, const and overloading.
#include "cpptest.hpp"

namespace
{

struct Score {
    int points;
    int lives;
};

// A reference parameter changes the caller's object; a const reference only reads it.
void add_points(Score &score, int points)
{
    score.points += points;
}

bool game_over(const Score &score)
{
    return score.lives <= 0;
}

void swap_values(int &a, int &b)
{
    const int old_a = a;
    a = b;
    b = old_a;
}

// Overloading: one name, different parameter types.
int length_of(const char *text)
{
    return static_cast<int>(strlen(text));
}

int length_of(int number)
{
    int digits = number < 0 ? 2 : 1;
    while (number / 10 != 0) {
        number /= 10;
        ++digits;
    }
    return digits;
}

} // namespace

int main()
{
    Score score = {0, 1};
    add_points(score, 50);
    CHECK_EQ(score.points, 50);
    CHECK(!game_over(score));

    int a = 1, b = 2;
    swap_values(a, b);
    CHECK_EQ(a, 2);
    CHECK_EQ(b, 1);

    CHECK_EQ(length_of("score"), 5);
    CHECK_EQ(length_of(0), 1);
    CHECK_EQ(length_of(-120), 4);
    return cpptest::report();
}
