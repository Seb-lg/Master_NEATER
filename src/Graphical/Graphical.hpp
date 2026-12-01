//
// Created by seb on 12/02/19.
//

#pragma once

#include <memory>
#include <vector>
#include <include/Color.hpp>

/// Window showing the best snake of every specie.
/// No SFML in this header: the SFML 3 backend lives in Graphical.cpp (NEATER_GRAPHICS=ON),
/// GraphicalNone.cpp replaces it with no-ops when the project is built without graphics.
class Graphical {
public:
	Graphical() = delete;

	Graphical(int size, int width);
	~Graphical();

	void drawGround(int width);
	void draw(std::vector<char> const &tableau, int width, Color snakeColor);

	void update();

	bool isOpen() const;

private:
	struct Impl;
	std::unique_ptr<Impl> impl;
};
