//
// Created by seb on 01/12/2026.
//

#include <algorithm>
#include <cmath>
#include <gtest/gtest.h>
#include <src/SnakeWrapper.hpp>

namespace {
	/// one-hot action: Up = 0, Down = 1, Left = 2, Right = 3
	std::vector<float> action(int direction) {
		std::vector<float> out(4, 0.0f);
		out[direction] = 1.0f;
		return out;
	}

	int countOf(SnakeWrapper const &snake, char c) {
		return static_cast<int>(std::count(snake.map.begin(), snake.map.end(), c));
	}
}

TEST(SnakeWrapper, StartsWithASnakeOfThreeAndOneApple) {
	SnakeWrapper snake(10, 10, 1234);
	EXPECT_EQ(snake.size, 3);
	EXPECT_EQ(snake.snake.size(), 3u);
	EXPECT_EQ(countOf(snake, 'S'), 3);
	EXPECT_EQ(countOf(snake, 'A'), 1);
	EXPECT_EQ(snake.getData().size(), 24u);
}

TEST(SnakeWrapper, SameSeedSameGame) {
	SnakeWrapper a(10, 10, 99);
	SnakeWrapper b(10, 10, 99);
	EXPECT_EQ(a.map, b.map);
}

TEST(SnakeWrapper, LidarValuesAreFinite) {
	SnakeWrapper snake(10, 10, 7);
	for (float value : snake.getData())
		EXPECT_TRUE(std::isfinite(value));
}

/// The head was read from the map before the bounds check: leaving the grid must end the game cleanly
TEST(SnakeWrapper, HittingAWallEndsTheGame) {
	for (unsigned long seed = 0; seed < 50; ++seed) {
		SnakeWrapper snake(10, 10, seed);
		float result = -1;
		int steps = 0;
		/// Up never hits the body (it trails to the right of the head), and reaches the top wall
		while (result == -1 && steps < 100) {
			result = snake.sendAction(action(0));
			++steps;
		}
		EXPECT_NE(result, -1) << "seed " << seed;
		EXPECT_LE(steps, 11) << "seed " << seed;
	}
}

TEST(SnakeWrapper, StarvingEndsTheGame) {
	SnakeWrapper snake(25, 25, 3);
	float result = -1;
	int steps = 0;
	/// turning in a 2x2 square never leaves the grid nor eats: food runs out
	int const square[] = {1, 3, 0, 2};
	while (result == -1 && steps < 10000) {
		result = snake.sendAction(action(square[steps % 4]));
		++steps;
	}
	EXPECT_NE(result, -1);
}

TEST(SnakeWrapper, MovingKeepsTheLength) {
	SnakeWrapper snake(20, 20, 5);
	int head = snake.snake.front();
	if (head / 20 == 0)
		GTEST_SKIP() << "head on the top row";
	snake.sendAction(action(0));
	EXPECT_EQ(snake.snake.front(), head - 20);
	EXPECT_EQ(countOf(snake, 'S') + (snake.snake.back() == -1 ? 1 : 0), static_cast<int>(snake.snake.size()));
}
