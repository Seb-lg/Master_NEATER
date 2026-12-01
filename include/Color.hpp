//
// Created by seb on 01/12/2026.
//

#pragma once

#include <cstdint>
#include <random>

/// RGB colour of a specie. Kept free of SFML so the core builds and is tested without graphics.
struct Color {
	std::uint8_t r = 0;
	std::uint8_t g = 0;
	std::uint8_t b = 0;
};

/// Random colour, used to tell species apart on screen
inline Color randomColor() {
	std::random_device rd;
	std::mt19937 gen(rd());
	std::uniform_int_distribution<int> dis(0, 255);
	Color color;
	color.r = static_cast<std::uint8_t>(dis(gen));
	color.g = static_cast<std::uint8_t>(dis(gen));
	color.b = static_cast<std::uint8_t>(dis(gen));
	return color;
}
