//
// Created by seb on 12/02/19.
//

#include <optional>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics/CircleShape.hpp>
#include <SFML/Window/Event.hpp>
#include "Graphical.hpp"

struct Graphical::Impl {
	Impl(int size, int width) :
		window(sf::VideoMode({static_cast<unsigned>(width * 2), static_cast<unsigned>(width)}), "AI Battle",
		       sf::Style::Close, sf::State::Windowed, antiAliased()),
		widthMap(size), widthCircle(static_cast<float>(width) / static_cast<float>(size + 2)) {}

	static sf::ContextSettings antiAliased() {
		sf::ContextSettings settings;
		settings.antiAliasingLevel = 10;
		return settings;
	}

	sf::RenderWindow 	window;
	sf::CircleShape		circle;
	int 			widthMap;
	float 			widthCircle;
};

Graphical::Graphical(int size, int width) : impl(std::make_unique<Impl>(size, width)) {
	impl->circle.setRadius(impl->widthCircle / 2 - 1.f);
	impl->circle.setFillColor(sf::Color::Black);
	//circle.setOutlineThickness(1.f);
	//circle.setOutlineColor(sf::Color(211,211,211,255));
}

Graphical::~Graphical() = default;

void Graphical::drawGround(int width) {
	int i = width / 2 + 3;
	for (int x = 0; x < width; x++) {
		for (int y = 0; y < width; y++) {
			impl->circle.setFillColor(sf::Color(50, 50, 50, 255));
			impl->circle.setPosition({static_cast<float>(i + x) * impl->widthCircle, static_cast<float>(y + 1) * impl->widthCircle});
			impl->window.draw(impl->circle);
		}
	}
}

void Graphical::draw(std::vector<char> const &tableau, int width, Color snakeColor) {
	int i = width / 2 + 3;
	for (int x = 0; x < width; x++) {
		for (int y = 0; y < width; y++) {
			if (tableau[y * width + x] == 'S')
				impl->circle.setFillColor(sf::Color(snakeColor.r, snakeColor.g, snakeColor.b));
			else if (tableau[y * width + x] == 'A')
				impl->circle.setFillColor(sf::Color::Red);
			else
				continue;
			impl->circle.setPosition({static_cast<float>(i + x) * impl->widthCircle, static_cast<float>(y + 1) * impl->widthCircle});
			impl->window.draw(impl->circle);
		}
	}
}

void Graphical::update() {
	while (const std::optional event = impl->window.pollEvent()) {
		if (event->is<sf::Event::Closed>())
			impl->window.close();
	}
	impl->window.display();
	impl->window.clear();
}

bool Graphical::isOpen() const {
	return impl->window.isOpen();
}
