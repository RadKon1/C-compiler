#pragma once

// lets std::visit take one lambda per variant alternative
template<class... Ts>
struct overloaded : Ts... { using Ts::operator()...; };
