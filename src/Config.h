// Preferiti sulla schiena (Favorites on your back)
// Copyright (C) 2026 Seck506
//
// This program is free software: you can redistribute it and/or modify it under the terms of the
// GNU General Public License as published by the Free Software Foundation, either version 3 of the
// License, or (at your option) any later version, with the exceptions in LICENSE-EXCEPTIONS.md.
//
// This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without
// even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU
// General Public License (LICENSE.txt) for more details.

#pragma once
// Lettura del file .ini (solo libreria standard).

#include "Placement.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <istream>
#include <string>

struct SlotConfig
{
	bool            enabled{ true };
	std::string     bone;
	Placement::Pose pose;
	float           extraDistance{ 0.0f };  // più lontano dalla schiena se c'è uno spadone
	bool            showEquipped{ true };   // scudo: sulla schiena anche se equipaggiato, ad arma rinfoderata
};

struct Config
{
	static constexpr const char* kChest = "NPC Spine2 [Spn2]";
	static constexpr const char* kWaist = "NPC Spine [Spn0]";

	SlotConfig twoHandedA{ true, kChest, { { 0.0f, -7.0f, 2.0f }, 215.0f, false, 1.0f } };
	SlotConfig twoHandedB{ true, kChest, { { 0.0f, -9.5f, 2.0f }, 145.0f, false, 1.0f } };
	SlotConfig bow{ true, kChest, { { 0.0f, -12.0f, -4.0f }, 90.0f, true, 1.0f } };
	SlotConfig shield{ true, kChest, { { 0.0f, -14.0f, 4.0f }, 0.0f, false, 1.0f } };
	SlotConfig ammo{ true, kWaist, { { 0.0f, -9.0f, -3.0f }, 270.0f, true, 1.0f }, 2.0f };

	void Load(std::istream& a_in)
	{
		SlotConfig* section = nullptr;
		std::string line;
		while (std::getline(a_in, line)) {
			if (line.starts_with("\xEF\xBB\xBF")) {
				line.erase(0, 3);
			}
			if (const auto c = line.find(';'); c != std::string::npos) {
				line.erase(c);
			}
			line = Trim(line);
			if (line.empty()) {
				continue;
			}
			if (line.front() == '[' && line.back() == ']') {
				section = Find(Lower(Trim(line.substr(1, line.size() - 2))));
				continue;
			}
			const auto eq = line.find('=');
			if (!section || eq == std::string::npos) {
				continue;
			}
			Set(*section, Lower(Trim(line.substr(0, eq))), Trim(line.substr(eq + 1)));
		}
	}

private:
	SlotConfig* Find(const std::string& a_name)
	{
		if (a_name == "spadone1") return &twoHandedA;
		if (a_name == "spadone2") return &twoHandedB;
		if (a_name == "arco") return &bow;
		if (a_name == "scudo") return &shield;
		if (a_name == "frecce") return &ammo;
		return nullptr;
	}

	static void Set(SlotConfig& a_slot, const std::string& a_key, const std::string& a_value)
	{
		if (a_key == "osso") {
			if (!a_value.empty()) {
				a_slot.bone = a_value;
			}
			return;
		}

		float value = 0.0f;
		try {
			value = std::stof(a_value);
		} catch (...) {
			return;  // valore non valido: resta quello di prima
		}
		if (!std::isfinite(value)) {
			return;
		}

		if (a_key == "attivo") a_slot.enabled = value != 0.0f;
		else if (a_key == "x") a_slot.pose.pos.x = value;
		else if (a_key == "y") a_slot.pose.pos.y = value;
		else if (a_key == "z") a_slot.pose.pos.z = value;
		else if (a_key == "distanzaconspadoni") a_slot.extraDistance = value;
		else if (a_key == "ancheequipaggiato") a_slot.showEquipped = value != 0.0f;
		else if (a_key == "angolo") a_slot.pose.angle = value;
		else if (a_key == "capovolgi") a_slot.pose.flip = value != 0.0f;
		else if (a_key == "scala" && value > 0.0f) a_slot.pose.scale = value;
	}

	static std::string Trim(const std::string& a_str)
	{
		const auto first = a_str.find_first_not_of(" \t\r\n");
		if (first == std::string::npos) {
			return {};
		}
		return a_str.substr(first, a_str.find_last_not_of(" \t\r\n") - first + 1);
	}

	static std::string Lower(std::string a_str)
	{
		std::ranges::transform(a_str, a_str.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
		return a_str;
	}
};
