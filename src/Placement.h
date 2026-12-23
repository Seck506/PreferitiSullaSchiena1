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
// Geometria pura (nessuna dipendenza da Skyrim): si può testare ovunque.
//
// Assi delle ossa della schiena:  +X = destra del personaggio, +Y = avanti, +Z = alto.
// Assi dei modelli:               +Y = punta della lama / alto dello scudo, Z = spessore.

#include <array>
#include <cmath>

namespace Placement
{
	struct Vec3
	{
		float x{ 0.0f };
		float y{ 0.0f };
		float z{ 0.0f };
	};

	using Mat3 = std::array<std::array<float, 3>, 3>;  // [riga][colonna], v' = M * v

	struct Pose
	{
		Vec3  pos;                // centro dell'oggetto rispetto all'osso
		float angle{ 0.0f };      // gradi: 0 = +Y del modello in alto, 90 = a destra, 180 = in basso, 270 = a sinistra
		bool  flip{ false };      // gira l'oggetto sull'altra faccia
		float scale{ 1.0f };
	};

	struct Result
	{
		Mat3  rotate{};
		Vec3  translate;
		float scale{ 1.0f };
	};

	inline Vec3 Cross(const Vec3& a, const Vec3& b)
	{
		return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x };
	}

	inline Vec3 Mul(const Mat3& m, const Vec3& v)
	{
		return {
			m[0][0] * v.x + m[0][1] * v.y + m[0][2] * v.z,
			m[1][0] * v.x + m[1][1] * v.y + m[1][2] * v.z,
			m[2][0] * v.x + m[2][1] * v.y + m[2][2] * v.z
		};
	}

	// a_center: punto del modello, nelle sue coordinate, da portare in a_pose.pos.
	inline Result Compute(const Pose& a_pose, const Vec3& a_center)
	{
		constexpr float kDegToRad = 3.14159265358979f / 180.0f;
		const float     a = a_pose.angle * kDegToRad;

		const Vec3 yAxis{ std::sin(a), 0.0f, std::cos(a) };
		const Vec3 zAxis{ 0.0f, a_pose.flip ? -1.0f : 1.0f, 0.0f };
		const Vec3 xAxis = Cross(yAxis, zAxis);

		Result r;
		r.rotate = { { { xAxis.x, yAxis.x, zAxis.x },
			{ xAxis.y, yAxis.y, zAxis.y },
			{ xAxis.z, yAxis.z, zAxis.z } } };
		r.scale = a_pose.scale;

		const Vec3 c = Mul(r.rotate, a_center);
		r.translate = {
			a_pose.pos.x - c.x * r.scale,
			a_pose.pos.y - c.y * r.scale,
			a_pose.pos.z - c.z * r.scale
		};
		return r;
	}
}
