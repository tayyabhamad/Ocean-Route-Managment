#pragma once
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <SFML/Window.hpp>
#include <iostream>
#include <random>
#include <fstream>
#include <cmath>
#include <string>
#include <ctime>
#include <sstream>
#include<iomanip>
using namespace sf;

Font airal;

namespace Palette
{
	// Base
	const sf::Color Transparent(0, 0, 0, 0);
	const sf::Color White(255, 255, 255);
	const sf::Color Black(0, 0, 0);
	const sf::Color Grey(128, 128, 128);
	const sf::Color Silver(192, 192, 192);
	const sf::Color DimGrey(105, 105, 105);
	const sf::Color SlateGrey(112, 128, 144);
	const sf::Color DarkSlateGrey(47, 79, 79);
	const sf::Color LightGrey(211, 211, 211);
	const sf::Color Gainsboro(220, 220, 220);

	// Reds
	const sf::Color Red(255, 0, 0);
	const sf::Color Crimson(220, 20, 60);
	const sf::Color Maroon(128, 0, 0);
	const sf::Color FireBrick(178, 34, 34);
	const sf::Color Tomato(255, 99, 71);
	const sf::Color Salmon(250, 128, 114);
	const sf::Color Coral(255, 127, 80);
	const sf::Color Pink(255, 192, 203);
	const sf::Color HotPink(255, 105, 180);
	const sf::Color DeepPink(255, 20, 147);

	// Orange / Yellow
	const sf::Color Orange(255, 165, 0);
	const sf::Color DarkOrange(255, 140, 0);
	const sf::Color Gold(255, 215, 0);
	const sf::Color Yellow(255, 255, 0);
	const sf::Color LightYellow(255, 255, 224);
	const sf::Color Khaki(240, 230, 140);
	const sf::Color Moccasin(255, 228, 181);
	const sf::Color Peach(255, 218, 185);

	// Greens
	const sf::Color Green(0, 128, 0);
	const sf::Color Lime(0, 255, 0);
	const sf::Color LimeGreen(50, 205, 50);
	const sf::Color ForestGreen(34, 139, 34);
	const sf::Color DarkGreen(0, 100, 0);
	const sf::Color Olive(128, 128, 0);
	const sf::Color SeaGreen(46, 139, 87);
	const sf::Color SpringGreen(0, 255, 127);
	const sf::Color Teal(0, 128, 128);
	const sf::Color Mint(189, 252, 201);

	// Blues
	const sf::Color Blue(0, 0, 255);
	const sf::Color Navy(0, 0, 128);
	const sf::Color RoyalBlue(65, 105, 225);
	const sf::Color DodgerBlue(30, 144, 255);
	const sf::Color DeepSkyBlue(0, 191, 255);
	const sf::Color SkyBlue(135, 206, 235);
	const sf::Color Cyan(0, 255, 255);
	const sf::Color Aqua(0, 255, 255);
	const sf::Color SteelBlue(70, 130, 180);
	const sf::Color MidnightBlue(25, 25, 112);
	const sf::Color Cornflower(100, 149, 237);

	// Purple / Pink
	const sf::Color Purple(128, 0, 128);
	const sf::Color Magenta(255, 0, 255);
	const sf::Color Violet(238, 130, 238);
	const sf::Color Indigo(75, 0, 130);
	const sf::Color Lavender(230, 230, 250);
	const sf::Color Plum(221, 160, 221);
	const sf::Color Orchid(218, 112, 214);

	// Material Colors (first versions kept)
	const sf::Color MatRed(244, 67, 54);
	const sf::Color MatPink(233, 30, 99);
	const sf::Color MatPurple(156, 39, 176);
	const sf::Color MatDeepPurple(103, 58, 183);
	const sf::Color MatIndigo(63, 81, 181);
	const sf::Color MatBlue(33, 150, 243);
	const sf::Color MatLightBlue(3, 169, 244);
	const sf::Color MatCyan(0, 188, 212);
	const sf::Color MatTeal(0, 150, 136);
	const sf::Color MatGreen(76, 175, 80);
	const sf::Color MatLightGreen(139, 195, 74);
	const sf::Color MatLime(205, 220, 57);
	const sf::Color MatYellow(255, 235, 59);
	const sf::Color NeonCyan(0, 255, 255);
	const sf::Color NeonBlue(0, 100, 255);
	const sf::Color NeonPulse(0, 255, 255, 100);
	const sf::Color MatAmber(255, 193, 7);
	const sf::Color MatOrange(255, 152, 0);
	const sf::Color MatDeepOrange(255, 87, 34);
	const sf::Color MatBrown(121, 85, 72);
	const sf::Color MatGrey(158, 158, 158);
	const sf::Color MatBlueGrey(96, 125, 139);

	// Extra themes
	const sf::Color NeonPink(255, 20, 147);
	const sf::Color NeonGreen(57, 255, 20);
	const sf::Color RetroCream(245, 245, 220);
	const sf::Color RetroBrown(101, 67, 33);

	// Environment
	const sf::Color Water(0, 119, 190);
	const sf::Color WaterDeep(0, 24, 72);
	const sf::Color WaterShallow(0, 255, 255);
	const sf::Color SkyDay(135, 206, 235);
	const sf::Color SkyNoon(0, 191, 255);
	const sf::Color SkyNight(25, 25, 112);
	const sf::Color SkySunset(253, 94, 83);
	const sf::Color Grass(50, 205, 50);
	const sf::Color GrassLight(124, 252, 0);
	const sf::Color GrassDark(0, 100, 0);
	const sf::Color Fire(255, 69, 0);
	const sf::Color Lava(207, 16, 32);
	const sf::Color Ice(224, 255, 255);
	const sf::Color WoodOak(139, 69, 19);
	const sf::Color WoodSpruce(93, 64, 55);
	const sf::Color WoodBirch(222, 184, 135);
	const sf::Color Stone(128, 128, 128);
	const sf::Color StoneDark(105, 105, 105);
	const sf::Color Cobble(169, 169, 169);
	const sf::Color Sand(244, 164, 96);
	const sf::Color Dirt(101, 67, 33);
	const sf::Color Mud(70, 50, 40);
	const sf::Color Metal(192, 192, 192);
	const sf::Color GoldBar(255, 215, 0);

	// Unique extras
	const sf::Color LightRed(255, 102, 102);
	const sf::Color DarkRed(139, 0, 0);

	const sf::Color LightBlue(173, 216, 230);
	const sf::Color DarkBlue(0, 0, 139);

	const sf::Color LightGreen(144, 238, 144);

	const sf::Color DarkYellow(204, 204, 0);
	const sf::Color LightOrange(255, 200, 100);

	const sf::Color LightPurple(221, 160, 221);
	const sf::Color DarkPurple(75, 0, 130);

	const sf::Color DarkGrey(64, 64, 64);

	const sf::Color Cream(255, 253, 208);
	const sf::Color Beige(245, 245, 220);
	const sf::Color Charcoal(54, 69, 79);
	const sf::Color OffWhite(245, 245, 245);

	const sf::Color MatDark(44, 62, 80);
}
// --- THEME ---
namespace GuiTheme {
	const sf::Color PanelBg(10, 20, 35, 210);
	const sf::Color DropdownBg(5, 15, 25, 255);
	const sf::Color BorderBlue(0, 200, 255, 180);
	const sf::Color ButtonFill(10, 50, 70, 255);
	const sf::Color ActiveCyan(0, 200, 255);
	const sf::Color WarningRed(255, 50, 50, 255);
	const sf::Color TextWhite(255, 255, 255, 255);
}

inline Texture* loadTexture(const std::string& path)
{
	Texture* tex = new Texture();
	if (!tex->loadFromFile(path))
	{
		std::cout << "[ERROR] Cannot load texture: " << path << "\n";
		delete tex;
		return nullptr;
	}
	return tex;
}

inline Sprite setupSprite(Texture& texture, std::string path, Vector2f position, Vector2f size, float angle)
{

	if (!texture.loadFromFile(path))
	{
		std::cout << "[ERROR] Cannot load texture in setupSprite: " << path << "\n";
	}

	Sprite sprite(texture);

	FloatRect bounds = sprite.getLocalBounds();
	sprite.setOrigin(bounds.width / 2.f, bounds.height / 2.f);

	sprite.setPosition(position);

	Vector2u imgSize = texture.getSize();
	sprite.setScale(size.x / static_cast<float>(imgSize.x), size.y / static_cast<float>(imgSize.y));

	sprite.setRotation(angle);

	return sprite;
}

inline Font* loadFont(const std::string& path)
{
	Font* font = new Font();
	if (!font->loadFromFile(path))
	{
		std::cout << "[ERROR] Failed to load font: " << path << std::endl;
		delete font;
		return nullptr;
	}
	return font;
}

inline SoundBuffer* loadSound(const std::string& path)
{
	SoundBuffer* snd = new SoundBuffer();
	if (!snd->loadFromFile(path))
	{
		std::cout << "[ERROR] Cannot load sound: " << path << "\n";
		delete snd;
		return nullptr;
	}
	return snd;
}

inline Image* loadImage(const std::string& path)
{
	Image* img = new Image();
	if (!img->loadFromFile(path))
	{
		std::cout << "[ERROR] Cannot load image: " << path << "\n";
		delete img;
		return nullptr;
	}
	return img;
}

inline void centerOrigin(Sprite& sprite)
{
	auto bounds = sprite.getLocalBounds();
	sprite.setOrigin(bounds.left + bounds.width / 2.f, bounds.top + bounds.height / 2.f);
}

inline void centerOrigin(Text& text)
{
	auto bounds = text.getLocalBounds();
	text.setOrigin(bounds.left + bounds.width / 2.f, bounds.top + bounds.height / 2.f);
}

inline float clamp(float value, float minVal, float maxVal)
{
	return std::max(minVal, std::min(value, maxVal));
}

inline int randomInt(int min, int max)
{
	static std::mt19937 rng(std::random_device{}());
	std::uniform_int_distribution<int> dist(min, max);
	return dist(rng);
}

inline float randomFloat(float min, float max)
{
	static std::mt19937 rng(std::random_device{}());
	std::uniform_real_distribution<float> dist(min, max);
	return dist(rng);
}

inline void log(const std::string& msg)
{
	std::cout << "[LOG] " << msg << "\n";
}

inline float getDeltaTime(Clock& clock)
{
	return clock.restart().asSeconds();
}

struct RouteData {
	bool clicked = false; // False by default, becomes true if button pressed
	string origin;
	string destination;
	string date;
	Vector<string> avoidPorts;
	Vector<string> selectedCompanies; 
	bool avoidWeather;
	string maxCost, minCost;
	string maxTime, minTime;
	int selectedSortOption; // 1 = Min Time, 2 = Min Cost
	void DisplayRouteData() {
		cout << "\n===== ROUTE SUMMARY =====" << endl;

		if (!clicked) {
			cout << "Status: Not Submitted (Button not clicked)" << endl;
			cout << "=========================" << endl;
			return;
		}

		cout << "From:         " << origin << endl;
		cout << "To:           " << destination << endl;
		cout << "Date:         " << date << endl;

		// Ternary operator ( ? : ) used for simple Yes/No check
		cout << "Avoid Weather:" << (avoidWeather ? "Yes" : "No") << endl;

		cout << "Budget:       $" << minCost << " - $" <<maxCost << endl;
		cout << "Time Limit:   " << minTime << "h - " << maxTime << "h" << endl;

		cout << "Priority:     " << (selectedSortOption == 1 ? "Fastest (Min Time)" : "Cheapest (Min Cost)") << endl;

		cout << "Avoid Ports:  ";
		if (avoidPorts.empty()) {
			cout << "None";
		}
		else {
			// Loop through the list of ports
			for (const string& port : avoidPorts) {
				cout << "[" << port << "] ";
			}
		}
		cout << "Selected Companies: ";
		if (selectedCompanies.empty()) {
			cout << "None";
		}
		else {
			// Loop through the list of ports
			for (const string& port : selectedCompanies) {
				cout << "[" << port << "] ";
			}
		}
		cout << "\n=========================\n" << endl;
	}
};


void appendThickLine(VertexArray& va, Vector2f p1, Vector2f p2, float thickness, Color color) {
	Vector2f dir = p2 - p1;
	float len = sqrt(dir.x * dir.x + dir.y * dir.y);
	if (len <= 0.0001f) return;

	Vector2f normal(-dir.y / len, dir.x / len);
	normal *= (thickness * 0.5f);

	va.append(Vertex(p1 + normal, color));
	va.append(Vertex(p2 + normal, color));
	va.append(Vertex(p2 - normal, color));

	va.append(Vertex(p1 + normal, color));
	va.append(Vertex(p2 - normal, color));
	va.append(Vertex(p1 - normal, color));
}

void appendJoint(VertexArray& va, Vector2f center, float radius, Color color) {
	int num_segments = 16;
	float angle_step = 2 * 3.14159265f / num_segments;

	for (int i = 0; i < num_segments; ++i) {
		float angle1 = i * angle_step;
		float angle2 = (i + 1) * angle_step;

		Vector2f p1(center.x + radius * cos(angle1), center.y + radius * sin(angle1));
		Vector2f p2(center.x + radius * cos(angle2), center.y + radius * sin(angle2));

		va.append(Vertex(center, color));
		va.append(Vertex(p1, color));
		va.append(Vertex(p2, color));
	}
}

//time_t convertToTimestamp(string date, string time) {
//	std::tm t = {};
//	std::istringstream ss(date + " " + time);
//	// Format: Day/Month/Year Hour:Minute
//	ss >> std::get_time(&t, "%d/%m/%Y %H:%M");
//	return mktime(&t);
//}
//
//long long GetAbsoluteMinutes(string date, string time) {
//	try {
//		// 1. Parse Date: 22/12/2024
//		int d = stoi(date.substr(0, 2));
//		int m = stoi(date.substr(3, 2));
//		// We ignore Year for simplicity or assume it's same year. 
//		// Adding simplistic month offset (assuming 30 days per month for rough calculation)
//		// For a perfect calendar, this needs a complex library, but this works for comparisons.
//		long long totalDays = (m * 30) + d;
//
//		// 2. Parse Time: 09:30
//		int hour = stoi(time.substr(0, 2));
//		int min = stoi(time.substr(3, 2));
//
//		// 3. Combine
//		return (totalDays * 24 * 60) + (hour * 60) + min;
//	}
//	catch (...) {
//		return 0;
//	}
//}
//
//
//Vector2f GetSplinePoint(float t, Vector2f p0, Vector2f p1, Vector2f p2, Vector2f p3) {
//	float t2 = t * t;
//	float t3 = t2 * t;
//	return 0.5f * ((2.0f * p1) + (-p0 + p2) * t + (2.0f * p0 - 5.0f * p1 + 4.0f * p2 - p3) * t2 + (-p0 + 3.0f * p1 - 3.0f * p2 + p3) * t3);
//}
