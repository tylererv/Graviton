#include <SDL2/SDL.h>
#include <cmath>
#include <vector>
#include <iostream>
#include <random>

const int WINDOW_WIDTH = 1200;
const int WINDOW_HEIGHT = 800;
const float G = 50.0f; // Gravitational constant (scaled for simulation)
const float DAMPING = 0.9999f; // Velocity damping
const float TIME_STEP = 0.01f;
const float SOFTENING = 10.0f; // Prevents singularities

struct Vector2 {
    float x, y;
    
    Vector2(float x = 0, float y = 0) : x(x), y(y) {}
    Vector2 operator+(const Vector2& v) const { return Vector2(x + v.x, y + v.y); }
    Vector2 operator-(const Vector2& v) const { return Vector2(x - v.x, y - v.y); }
    Vector2 operator*(float s) const { return Vector2(x * s, y * s); }
    Vector2& operator+=(const Vector2& v) { x += v.x; y += v.y; return *this; }
    float dot(const Vector2& v) const { return x * v.x + y * v.y; }
    float length() const { return std::sqrt(x * x + y * y); }
    float distanceSq(const Vector2& v) const { 
        float dx = x - v.x, dy = y - v.y;
        return dx * dx + dy * dy;
    }
};

struct Object {
    Vector2 pos;
    Vector2 vel;
    Vector2 acc;
    float mass;
    float radius;
    SDL_Color color;
    
    Object(Vector2 pos, float mass, SDL_Color color)
        : pos(pos), vel(0, 0), acc(0, 0), mass(mass), color(color) {
        radius = std::cbrt(mass / 3.0f) * 3.5f; // Larger visual scaling
    }
    
    void addForce(Vector2 force) {
        acc += force * (1.0f / mass);
    }
    
    void update(float dt) {
        vel += acc * dt;
        vel = vel * DAMPING;
        pos += vel * dt;
        acc = Vector2(0, 0);
        
        // Keep in bounds with bouncing
        if (pos.x - radius < 0) {
            pos.x = radius;
            vel.x = -vel.x * 0.8f;
        }
        if (pos.x + radius > WINDOW_WIDTH) {
            pos.x = WINDOW_WIDTH - radius;
            vel.x = -vel.x * 0.8f;
        }
        if (pos.y - radius < 0) {
            pos.y = radius;
            vel.y = -vel.y * 0.8f;
        }
        if (pos.y + radius > WINDOW_HEIGHT) {
            pos.y = WINDOW_HEIGHT - radius;
            vel.y = -vel.y * 0.8f;
        }
    }
};

void calculateGravity(std::vector<Object>& objects) {
    for (size_t i = 0; i < objects.size(); i++) {
        for (size_t j = i + 1; j < objects.size(); j++) {
            Vector2 delta = objects[j].pos - objects[i].pos;
            float distSq = delta.distanceSq(objects[i].pos);
            distSq += SOFTENING * SOFTENING;
            
            float dist = std::sqrt(distSq);
            float forceMagnitude = G * objects[i].mass * objects[j].mass / distSq;
            Vector2 force = delta * (forceMagnitude / (dist + 0.0001f));
            
            objects[i].addForce(force);
            objects[j].addForce(force * -1.0f);
        }
    }
}

void drawCircle(SDL_Renderer* renderer, int centerX, int centerY, int radius, SDL_Color color) {
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
    
    for (int w = 0; w < radius * 2; w++) {
        for (int h = 0; h < radius * 2; h++) {
            int dx = radius - w;
            int dy = radius - h;
            if (dx * dx + dy * dy <= radius * radius) {
                SDL_RenderDrawPoint(renderer, centerX + dx, centerY + dy);
            }
        }
    }
}

int main(int argc, char* argv[]) {
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        std::cerr << "SDL could not initialize: " << SDL_GetError() << std::endl;
        return 1;
    }
    
    SDL_Window* window = SDL_CreateWindow(
        "Gravity Simulation",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        WINDOW_WIDTH,
        WINDOW_HEIGHT,
        SDL_WINDOW_SHOWN
    );
    
    if (!window) {
        std::cerr << "Window could not be created: " << SDL_GetError() << std::endl;
        SDL_Quit();
        return 1;
    }
    
    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
    if (!renderer) {
        std::cerr << "Renderer could not be created: " << SDL_GetError() << std::endl;
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    
    std::vector<Object> objects;
    std::vector<Object> initialObjects; // Store initial state for reset
    std::mt19937 gen(42);
    std::uniform_real_distribution<> disX(50, WINDOW_WIDTH - 50);
    std::uniform_real_distribution<> disY(50, WINDOW_HEIGHT - 50);
    std::uniform_real_distribution<> disMass(30, 80); // Bigger masses
    
    // Create initial objects in orbit around center
    Vector2 center(WINDOW_WIDTH / 2.0f, WINDOW_HEIGHT / 2.0f);
    
    // Add a central mass for objects to orbit around
    objects.emplace_back(center, 200.0f, SDL_Color{255, 200, 100, 255});
    initialObjects.emplace_back(center, 200.0f, SDL_Color{255, 200, 100, 255});
    
    int numObjects = 3;
    const float PI = 3.14159265f;
    for (int i = 0; i < numObjects; i++) {
        float mass = disMass(gen);
        // Arrange objects in orbital pattern
        float angle = (2.0f * PI * i) / numObjects;
        float distance = 200.0f + (i % 3) * 70.0f;
        Vector2 pos(
            center.x + distance * std::cos(angle),
            center.y + distance * std::sin(angle)
        );
        // Calculate orbital velocity: v = sqrt(G*M/r)
        float orbitalSpeed = std::sqrt(G * 200.0f / distance) * 0.9f;
        Vector2 vel(
            -orbitalSpeed * std::sin(angle),
            orbitalSpeed * std::cos(angle)
        );
        SDL_Color color = {
            static_cast<Uint8>(100 + i * 10),
            static_cast<Uint8>(50 + (i * 15) % 200),
            static_cast<Uint8>(200 - (i * 10) % 200),
            255
        };
        objects.emplace_back(pos, mass, color);
        objects.back().vel = vel;
        initialObjects.emplace_back(pos, mass, color);
        initialObjects.back().vel = vel;
    }
    
    bool running = true;
    SDL_Event event;
    Uint32 lastTime = SDL_GetTicks();
    int frameCount = 0;
    int lastSpawnedIndex = -1; // Track last spawned object
    std::uniform_int_distribution<> disColor(50, 255); // For random colors
    
    std::cout << "Gravity Simulation Running" << std::endl;
    std::cout << "ESC to quit, SPACE to create new object, CLICK to add massive object" << std::endl;
    std::cout << "RIGHT-CLICK to reset to orbital state" << std::endl;
    
    while (running) {
        Uint32 currentTime = SDL_GetTicks();
        float deltaTime = (currentTime - lastTime) / 1000.0f;
        lastTime = currentTime;
        
        while (SDL_PollEvent(&event)) {
            switch (event.type) {
                case SDL_QUIT:
                    running = false;
                    break;
                case SDL_KEYDOWN:
                    if (event.key.keysym.sym == SDLK_ESCAPE) {
                        running = false;
                    } else if (event.key.keysym.sym == SDLK_SPACE) {
                        float mass = disMass(gen);
                        Vector2 pos(disX(gen), disY(gen));
                        SDL_Color randomColor = {
                            static_cast<Uint8>(disColor(gen)),
                            static_cast<Uint8>(disColor(gen)),
                            static_cast<Uint8>(disColor(gen)),
                            255
                        };
                        objects.emplace_back(pos, mass, randomColor);
                        lastSpawnedIndex = objects.size() - 1;
                    } else if (event.key.keysym.sym == SDLK_LCTRL || event.key.keysym.sym == SDLK_RCTRL) {
                        // Increase mass of last spawned object
                        if (lastSpawnedIndex >= 0 && lastSpawnedIndex < static_cast<int>(objects.size())) {
                            objects[lastSpawnedIndex].mass *= 1.5f;
                            objects[lastSpawnedIndex].radius = std::cbrt(objects[lastSpawnedIndex].mass / 3.0f) * 3.5f;
                        }
                    }
                    break;
                case SDL_MOUSEBUTTONDOWN:
                    if (event.button.button == SDL_BUTTON_LEFT) {
                        int x, y;
                        SDL_GetMouseState(&x, &y);
                        float randomMass = disMass(gen);
                        SDL_Color randomColor = {
                            static_cast<Uint8>(disColor(gen)),
                            static_cast<Uint8>(disColor(gen)),
                            static_cast<Uint8>(disColor(gen)),
                            255
                        };
                        objects.emplace_back(Vector2(x, y), randomMass, randomColor);
                        lastSpawnedIndex = objects.size() - 1;
                    } else if (event.button.button == SDL_BUTTON_RIGHT) {
                        // Reset to initial orbital state
                        objects = initialObjects;
                        lastSpawnedIndex = -1;
                    }
                    break;
            }
        }
        
        // Physics update
        calculateGravity(objects);
        for (auto& obj : objects) {
            obj.update(TIME_STEP);
        }
        
        // Render
        SDL_SetRenderDrawColor(renderer, 10, 10, 20, 255);
        SDL_RenderClear(renderer);
        
        for (auto& obj : objects) {
            drawCircle(renderer, static_cast<int>(obj.pos.x), static_cast<int>(obj.pos.y),
                      static_cast<int>(obj.radius), obj.color);
        }
        
        SDL_RenderPresent(renderer);
        frameCount++;
        
        if (frameCount % 60 == 0) {
            std::cout << "Objects: " << objects.size() << " | Frame: " << frameCount << std::endl;
        }
    }
    
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    
    std::cout << "Simulation closed." << std::endl;
    return 0;
}
