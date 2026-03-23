#pragma once
#include "imgui/imgui.h"
#include "imgui/imgui_internal.h"
namespace ImGui
{
	template <class t>
	bool RangeSlider(const char* id, const t& min, const t& max, t& low, t& high);
	bool RangeSliderInt(const char* id, int* low, int* high, const int& min, const int& max);
	bool RangeSliderFloat(const char* id, float* low, float* high, const float& min, const float& max);
}