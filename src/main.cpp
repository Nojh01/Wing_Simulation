#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <string>
#include <cmath>
#include <iostream>
#include <vector>

#include <wingPoints.hpp>
#define M_PI 3.14159265358979323846

/*
*
*
*Graphics:
*
*
*/

//Point Struct is in wingPoints.hpp

Point MirrorPoint (Point a) {
    Point ret = Point(-a.x, a.y);
    return ret;
}

Point computeRotation(Point m, Point a, float angle ) {

    float hyp = sqrt((a.x - m.x)*(a.x - m.x) + (a.y - m.y)*(a.y - m.y)); // Distance M to A;

    
    float ogAngle = atan2(a.y - m.y, a.x - m.x); // Rotation needs to be added onto the already existing angle
    ogAngle = ogAngle * (180/M_PI); // convert rads to degrees

    angle = angle + ogAngle;

    Point ret = Point();

    ret.x = (cos(angle * (M_PI/180)) * hyp) + m.x;
    ret.y = (sin(angle * (M_PI/180)) * hyp) + m.y;

    return ret;
}

void DrawFilledCircle(SDL_Renderer* renderer, float cx, float cy, float radius)
{
    for (float y = -radius; y <= radius; y++) {
        float dx = SDL_sqrtf(radius * radius - y * y);
        SDL_RenderLine(renderer, cx - dx, cy + y, cx + dx, cy + y);
    }
}

void DrawThickLine(SDL_Renderer* r, float x1, float y1, float x2, float y2, float thickness){
    float dx = x2 - x1;
    float dy = y2 - y1;
    float len = SDL_sqrtf(dx*dx + dy*dy);

    if (len == 0) return;

    float nx = -dy / len * (thickness / 2);
    float ny =  dx / len * (thickness / 2);

    SDL_Vertex verts[4] = {
        { { x1 + nx, y1 + ny }, {0,0,255,255}, {0,0} },
        { { x1 - nx, y1 - ny }, {0,0,255,255}, {0,0} },
        { { x2 - nx, y2 - ny }, {0,0,255,255}, {0,0} },
        { { x2 + nx, y2 + ny }, {0,0,255,255}, {0,0} }
    };

    int indices[6] = { 0, 1, 2, 0, 2, 3 };

    SDL_RenderGeometry(r, NULL, verts, 4, indices, 6);
}

void RotateRectangle(SDL_Renderer* r, float x1, float y1, float x2, float y2, float thickness) {

    //Distance between Points as height of regular rectangle

    float dx = x2 - x1;
    float dy = y2 - y1;

    float length = sqrt(dx * dx + dy * dy);

    Point a = Point(x1 - thickness/2, y1);
    Point b = Point(x1 + thickness/2, y1);
    Point c = Point(x1 + thickness/2, y1 - length);
    Point d = Point(x1 - thickness/2, y1 - length);

    float angle = atan2(dy, dx) * (180.0f / M_PI) + 90;
    if (angle < 0) angle += 360.0f;
    
    a = computeRotation(Point(x1, y1), a, angle);
    b = computeRotation(Point(x1, y1), b, angle);
    c = computeRotation(Point(x1, y1), c, angle);
    d = computeRotation(Point(x1, y1), d, angle);

    SDL_Vertex verts[4] = {
        { { a.x, a.y }, {0,0,255,255}, {0,0} },
        { { b.x, b.y }, {0,0,255,255}, {0,0} },
        { { c.x, c.y }, {0,0,255,255}, {0,0} },
        { { d.x, d.y }, {0,0,255,255}, {0,0} }
    };

    int indices[6] = { 0, 1, 2, 0, 2, 3 };

    SDL_RenderGeometry(r, NULL, verts, 4, indices, 6);
}

void DrawShape(SDL_Renderer* r, float x, float y, std::vector<Point> points,float angle) {
    if (!(angle <= 0.1 && angle >= -0.1)) {
        for (int i = 0; i<points.size(); i++) {
            points[i] = computeRotation(Point(0, 0), points[i], angle);
        }
    }

    for (int i = 0; i < points.size() - 1; i++) {
        SDL_RenderLine(
            r,
            x + points[i].x,     y - points[i].y,
            x + points[i+1].x,   y - points[i+1].y
        );
    }

    SDL_RenderLine(
        r,
        x + points.back().x, y - points.back().y,
        x + points.front().x, y - points.front().y
    );

}

/*
*
*
*Calculations:
*
*
*/

double calculateResistanceValue(double velocity, double length, float angle) {
    //reynoldsNumber ifluences the value of cw;
    //the data is taken from wiki chart;
    
    double reynoldsNumber = (1.204 * velocity * length)/ 0.0000181;

    std::vector<AeroPoint> values;
    float value = 0.0;

    if (reynoldsNumber <= 50000) {
        values = polarClarkY5;
        float C_D5 = 0.0;
        for (int i = 0; i<polarClarkY5.size(); i++) {
            if (fabs(polarClarkY5[i].angle - angle) <= 0.250f) C_D5 = polarClarkY5[i].Cd;
        }
        value = C_D5;
    }

    if (reynoldsNumber > 50000 && reynoldsNumber <= 100000) {
        values = polarClarkY10;
        double weightOf5 = (100000 - reynoldsNumber)/50000; // How much of 50000 table is in result
        double weightOf10 = 1-weightOf5;

        float C_D10 = 0.0;
        float C_D5 = 0.0;

        for (int i = 0; i<polarClarkY10.size(); i++) {
            if (fabs(polarClarkY10[i].angle - angle) <= 0.250f) C_D10 = polarClarkY10[i].Cd;
        }

        for (int i = 0; i<polarClarkY5.size(); i++) {
            if (fabs(polarClarkY5[i].angle - angle) <= 0.250f) C_D5 = polarClarkY5[i].Cd;
        }

        value = C_D10 * weightOf10 + C_D5 * weightOf5;
    }

    if (reynoldsNumber > 100000 && reynoldsNumber <= 200000) {
        values = polarClarkY20;
        double weightOf10 = (200000 - reynoldsNumber)/100000; // How much of 100000 table is in result
        double weightOf20 = 1-weightOf10;

        float C_D20 = 0.0;
        float C_D10 = 0.0;

        for (int i = 0; i<polarClarkY20.size(); i++) {
            if (fabs(polarClarkY20[i].angle - angle) <= 0.250f) C_D20 = polarClarkY20[i].Cd;
        }

        for (int i = 0; i<polarClarkY10.size(); i++) {
            if (fabs(polarClarkY10[i].angle - angle) <= 0.250f) C_D10 = polarClarkY10[i].Cd;
        }

        value = C_D20 * weightOf20 + C_D10 * weightOf10;
    }

    if (reynoldsNumber > 200000) {
        values = polarClarkY20;
        float C_D20 = 0.0;
        for (int i = 0; i<polarClarkY20.size(); i++) {
            if (fabs(polarClarkY20[i].angle - angle) <= 0.250f) C_D20 = polarClarkY20[i].Cd;
        }
        value = C_D20;
    }

    return value;
}

double calculateLift(double velocity, double area, double length, float angle) {
    //reynoldsNumber ifluences the value of cw;
    //the data is taken from wiki chart;
    
    double reynoldsNumber = (1.204 * velocity * length)/ 0.0000181;

    std::vector<AeroPoint> values;
    float value = 0.0;

    float angle1 = 0;
    float angle2 = 0;

    if (reynoldsNumber <= 50000) {
        values = polarClarkY5;
        float C_L5 = 0.0;

        for (int i = 0; i<polarClarkY5.size()-1; i++) {
            angle1 = polarClarkY5[i].angle;
            angle2 = polarClarkY5[i+1].angle;

            if (angle >= angle1 && angle <= angle2) {

                float totalDiff = angle2 - angle1;

                float weightOf1 = fabs(angle2 - angle) / totalDiff;
                float weightOf2 = fabs(angle1 - angle) / totalDiff;

                C_L5 = polarClarkY5[i].Cl*weightOf1 + polarClarkY5[i+1].Cl*weightOf2;
                break;
            }
        }
        value = C_L5;
    }

    if (reynoldsNumber > 50000 && reynoldsNumber <= 100000) {
        values = polarClarkY10;
        double weightOf5 = (100000 - reynoldsNumber)/50000; // How much of 50000 table is in result
        double weightOf10 = 1-weightOf5;

        float C_L10 = 0.0;
        float C_L5 = 0.0;

        for (int i = 0; i<polarClarkY10.size(); i++) {
            if (fabs(polarClarkY10[i].angle - angle) <= 0.250f) C_L10 = polarClarkY10[i].Cl;
        }

        for (int i = 0; i<polarClarkY5.size(); i++) {
            if (fabs(polarClarkY5[i].angle - angle) <= 0.250f) C_L5 = polarClarkY5[i].Cl;
        }

        value = C_L10 * weightOf10 + C_L5 * weightOf5;
    }

    if (reynoldsNumber > 100000 && reynoldsNumber <= 200000) {
        values = polarClarkY20;
        double weightOf10 = (200000 - reynoldsNumber)/100000; // How much of 100000 table is in result
        double weightOf20 = 1-weightOf10;

        float C_L20 = 0.0;
        float C_L10 = 0.0;

        for (int i = 0; i<polarClarkY20.size(); i++) {
            if (fabs(polarClarkY20[i].angle - angle) <= 0.250f) C_L20 = polarClarkY20[i].Cl;
        }

        for (int i = 0; i<polarClarkY10.size(); i++) {
            if (fabs(polarClarkY10[i].angle - angle) <= 0.250f) C_L10 = polarClarkY10[i].Cl;
        }

        value = C_L20 * weightOf20 + C_L10 * weightOf10;
    }

    if (reynoldsNumber > 200000) {
        values = polarClarkY20;
        float C_L20 = 0.0;
        for (int i = 0; i<polarClarkY20.size(); i++) {
            if (fabs(polarClarkY20[i].angle - angle) <= 0.250f) C_L20 = polarClarkY20[i].Cl;
        }
        value = C_L20;
    }

    double lift = 0;

    lift = 0.5*area*1.204 * velocity*velocity * value;

    std::cout<<"C_L" << value <<std::endl;
    return lift;
    
}

float calculateAirResistance(double velocity, double area, double length, float angle) {
    /*
    Formula:

    Drag[N] = 0.5 * densityOfFluid * velocity² * area * DragCoefficient
    */

    double resistanceValue = calculateResistanceValue(velocity, length, angle);

    double airResist = 0;

    airResist = 0.5*area*1.204 * velocity*velocity * resistanceValue;

    return airResist;
}

int main(int argc, char* argv[])
{
    //SDL initialization

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Log("SDL_Init fehlgeschlagen: %s", SDL_GetError());
        return 1;
    }
    
    //Window creation

    const int WIDTH = 1320;
    const int HEIGHT = 825;

    SDL_Window* window = SDL_CreateWindow(
        "Mein SDL3 Fenster",  // Titel
        WIDTH,                // Breite
        HEIGHT,               // Höhe
        0                     // Flags (0 = Standard)
    );

    if (!window) {
        SDL_Log("Fenster konnte nicht erstellt werden: %s", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    //Renderer creation

    SDL_Renderer* renderer = SDL_CreateRenderer(window, nullptr);
    if (!renderer) {
        SDL_Log("Renderer fehlgeschlagen: %s", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    //Event - Loop

    bool running = true;
    SDL_Event event;

    std::vector<Point> pointsShape = wingPointsClarkY;

    double scale = 10.0;

    for (auto& p : pointsShape) {
        p.x *= scale;
        p.y *= scale;
    }

    for (int i = 0; i < pointsShape.size(); i++) {
        pointsShape[i] = MirrorPoint(pointsShape[i]);
    }


    int lastAngleChange = 0;
    float startAngle = 0;

    //Start Variables
    float fR = 0;           //Newton
    float fL = 0;           //Newton
    float lastCalc = 0;     //keeps track of last Calculation of fR in ms
    float velocity = 15;    //meters per second
    float length = 0.15;    //Chracteristic length of wing
    float mass = 1.0f;      //Kg
    float area = 0.20;      //m²
    float dt = 0.01;        //seconds
    float aOA = 4.0f;      //Angle of Attack in degrees
    float throtle = 2.5f;     //Newton

    float velocityX = velocity * cos(aOA * (M_PI/180)); 
    float velocityY = velocity * sin(aOA * (M_PI/180));
    float g = 9.18;
    float accel = throtle/mass;

    float x, y;
    x = 0;
    y = 0;

    float flightAngle = aOA;
    float aoa = aOA;

    //aOA - Winkel der Nase zur Ebene
    //aoa - angle of Attack, also Winkel der Luft Strömung
    //flightAngle - Winkel der Geschwindigkeiten


    //TTF

    

    std::string text = "";
    SDL_Texture* tex = nullptr;
    bool needsUpdate = true;


    while (running) {

        //EVENTS VERARBEITEN
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) {
                running = false;
            }
            if (event.type == SDL_EVENT_KEY_DOWN) {
                if (event.key.key == SDLK_ESCAPE) {
                    running = false;
                }
                if (event.key.key == SDLK_SPACE) {
                    SDL_Log("Leertaste gedrückt!");
                }
                if (event.key.scancode == SDL_SCANCODE_W) {
                    aOA += 0.5;
                }
                if (event.key.scancode == SDL_SCANCODE_S) {
                    aOA -= 0.5;
                }
                if (event.key.scancode == SDL_SCANCODE_A) {
                    accel += 0.5;
                }
                if (event.key.scancode == SDL_SCANCODE_D) {
                    accel -= 0.5;
                }
            }
        }

        // --- HINTERGRUND ---
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255); // Dunkelgrau
        SDL_RenderClear(renderer);

        Uint64 ms = SDL_GetTicks();
        float msF = (float) ms;

        // --- Berechnungen ---

        float ax = 0;
        float ay = 0;
        float liftX = 0;
        float liftY = 0;
        float dragX = 0;
        float dragY = 0;
        
        if (msF - lastCalc >= 10) {
            float invV = 1.0f / std::max(velocity, 0.0001f);

            
            fR = (calculateAirResistance(velocity, area, length, aoa));
            fL = (calculateLift(velocity, area, length, aoa)); 

            dragX = -fR * velocityX * invV;
            dragY = -fR * velocityY * invV;

            liftX =  fL * (-velocityY) * invV;
            liftY =  fL * ( velocityX) * invV;

            // Accelerations
            ax = (dragX + liftX)/mass + accel * cos(aOA * (M_PI/180));
            ay = (dragY + liftY)/mass - g + accel * sin (aOA * (M_PI/180));

            velocityX += ax * dt;
            velocityY += ay * dt;

            x += velocityX * dt;
            y += velocityY * dt;
                    
            velocity = sqrt(velocityX * velocityX + velocityY * velocityY);
            flightAngle = atan2(velocityY, velocityX) * (180/M_PI); // = n - radians

            aoa = aOA - flightAngle;
            //std::cout<< x << " ";
            //std::cout<< y << std::endl;

            lastCalc = msF;


            
            std::cout
                << "Velocity=" << velocity
                << "VelocityX" << velocityX
                << "velocityY" << velocityY
                << std::endl;
        }
        

        // --- FORMEN ZEICHNEN ---


        //Wing (Clark Y);

        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        
        DrawShape(renderer, 100.0f + x*10, 750.0f - y*10, pointsShape, aOA);
        if (msF - lastAngleChange >= 100) {startAngle++; lastAngleChange = msF;}

        float graphicX = 100.0f + x*10;
        float graphicY = 750.0f - y*10;

        //Vectors From wing;

        //Y - Vector
        SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255);

        SDL_FRect rectY = {graphicX, graphicY, 5.0f, -velocityY * 20.0f};
        SDL_RenderFillRect(renderer, &rectY);


        //X - Vector

        SDL_SetRenderDrawColor(renderer, 0, 255, 0, 255);

        SDL_FRect rectX = {graphicX, graphicY, velocityX * 20.0f, 5.0f};
        SDL_RenderFillRect(renderer, &rectX);

        //Velocity - Vector

        RotateRectangle(renderer, graphicX, graphicY,graphicX + velocityX * 20.0f, graphicY -velocityY * 20.0f, 2.5f);


        //COS

        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        SDL_FRect rectYPlane = {100.0f, 750.0f, 5.0f, -500.0f};
        SDL_RenderFillRect(renderer, &rectYPlane);

        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        SDL_FRect rectXPlane = {100.0f, 750.0f, 500.0f, 5.0f};
        SDL_RenderFillRect(renderer, &rectXPlane);

        // --- PRESENT ---

        SDL_RenderPresent(renderer);

    } //Ende Event - Loop

    // --- AUFRÄUMEN ---
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}