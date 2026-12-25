#pragma once

#include "Generator.h"

/// @brief 柱の並ぶ大きな広間と、まわりの小部屋
class GreatHall : public Generator
{
public:
    void generate();
};

/// @brief 影のいない階に使う、小さな休み場
class RestHollow : public Generator
{
public:
    void generate();
};
