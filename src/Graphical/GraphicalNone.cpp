//
// Created by seb on 01/12/2026.
//

/// Graphical backend used when the project is built with NEATER_GRAPHICS=OFF: every call is a no-op,
/// so the core, the tests and the coverage build need no SFML at all.

#include <iostream>
#include <include/Helper.hpp>
#include "Graphical.hpp"

struct Graphical::Impl {};

Graphical::Graphical(int, int) : impl(std::make_unique<Impl>()) {
	std::cout << WARNING("Built without graphics (NEATER_GRAPHICS=OFF): nothing will be drawn") << std::endl;
}

Graphical::~Graphical() = default;

void Graphical::drawGround(int) {}

void Graphical::draw(std::vector<char> const &, int, Color) {}

void Graphical::update() {}

bool Graphical::isOpen() const {
	return false;
}
