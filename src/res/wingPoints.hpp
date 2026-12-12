// wingPoints.hpp
#pragma once
#include <vector>

struct Point {
    float x;
    float y;

    Point() : x(0.0), y(0.0) {}   // <--- Default
    Point(float x, float y) : x(x), y(y) {}
};

struct AeroPoint {
    float angle;   // Angle of attack
    float Cl;      // Drag coefficient
    float Cd;      // Lift coefficient
};

extern std::vector<Point> wingPointsClarkY;
extern std::vector<AeroPoint> polarClarkY5;
extern std::vector<AeroPoint> polarClarkY10;
extern std::vector<AeroPoint> polarClarkY20;