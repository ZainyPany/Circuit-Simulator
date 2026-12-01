#pragma once
#include <SFML/Graphics.hpp>
#include <string>

float distanceBetween(sf::Vector2f a, sf::Vector2f b);
float pointToSegmentDistance(sf::Vector2f p, sf::Vector2f a, sf::Vector2f b);

void drawBox(sf::RenderWindow& window, sf::FloatRect rect,
             sf::Color fill, sf::Color outline, float outlineThickness = 1.5f);

void drawCenteredText(sf::RenderWindow& window, const sf::Font& font,
                      const std::string& str, unsigned int size,
                      sf::Color color, float x, float y);

void drawLeftText(sf::RenderWindow& window, const sf::Font& font,
                  const std::string& str, unsigned int size,
                  sf::Color color, float x, float y);

void drawThickLine(sf::RenderWindow& window, sf::Vector2f a, sf::Vector2f b,
                   float thickness, sf::Color color);

std::string formatVoltage(float volts);
