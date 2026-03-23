#include <SDL3/SDL.h>
#include <vector>
#include <cmath>
#include <algorithm>

#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

// --- Configuration ---
const int DIM = 16;
const int NUM_VERTICES = 1 << DIM;
int windowWidth = 1280;
int windowHeight = 800;

struct Point8D {
    float coords[DIM];
    int hammingWeight;
};

struct Edge {
    int v1, v2;
};

struct ProjectedVertex {
    float x, y;
    SDL_Color color;
};

// --- State ---
std::vector<Point8D> hypercubeVertices;
std::vector<Edge> hypercubeEdges;
std::vector<ProjectedVertex> vertexBuffer;
float rotationAngle = 0.0f;
float zoom = 1.0f;
bool isPaused = false;

int countSetBits(int n) {
    int count = 0;
    while (n > 0) {
        n &= (n - 1);
        count++;
    }
    return count;
}

void initHypercube() {
    hypercubeVertices.clear();
    hypercubeEdges.clear();

    for (int i = 0; i < NUM_VERTICES; ++i) {
        Point8D p;
        p.hammingWeight = countSetBits(i);
        for (int j = 0; j < DIM; ++j) {
            p.coords[j] = (i & (1 << j)) ? 1.0f : -1.0f;
        }
        hypercubeVertices.push_back(p);

        for (int j = 0; j < DIM; ++j) {
            int neighbor = i ^ (1 << j);
            if (neighbor > i) {
                hypercubeEdges.push_back({ i, neighbor });
            }
        }
    }
    vertexBuffer.resize(NUM_VERTICES);
}

SDL_Color getPetrieColor(int weight) {
    switch (weight) {
    case 0: case 8: return { 255, 50, 50, 255 };
    case 1: case 7: return { 255, 165, 0, 255 };
    case 2: case 6: return { 255, 255, 0, 255 };
    case 3: case 5: return { 50, 255, 50, 255 };
    case 4:         return { 0, 255, 255, 255 };
    default:        return { 255, 255, 255, 255 };
    }
}

int main(int argc, char* argv[]) {
    SDL_Init(SDL_INIT_VIDEO);

    SDL_Window* window = SDL_CreateWindow("8-Cube Software Blending", windowWidth, windowHeight, SDL_WINDOW_RESIZABLE);

    // Explicitly requesting software renderer to ensure no-GPU compatibility
    SDL_Renderer* renderer = SDL_CreateRenderer(window, "software");

    initHypercube();

    bool running = true;
    SDL_Event e;

    while (running) {
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_EVENT_QUIT) running = false;
            if (e.type == SDL_EVENT_WINDOW_RESIZED) {
                windowWidth = e.window.data1;
                windowHeight = e.window.data2;
            }
            if (e.type == SDL_EVENT_MOUSE_WHEEL) {
                if (e.wheel.y > 0) zoom *= 1.1f;
                else if (e.wheel.y < 0) zoom /= 1.1f;
            }
            if (e.type == SDL_EVENT_KEY_DOWN) {
                if (e.key.key == SDLK_SPACE) isPaused = !isPaused;
            }
        }

        if (!isPaused) rotationAngle += 0.005f;

        // Clear Screen
        SDL_SetRenderDrawColor(renderer, 5, 5, 10, 255);
        SDL_RenderClear(renderer);

        float centerX = windowWidth / 2.0f;
        float centerY = windowHeight / 2.0f;
        float baseScale = (std::min(windowWidth, windowHeight) / 10.0f) * zoom;

        // Project 8D -> 2D
        for (int i = 0; i < NUM_VERTICES; ++i) {
            float projX = 0, projY = 0;
            const auto& v = hypercubeVertices[i];
            for (int j = 0; j < DIM; ++j) {
                float theta = 2.0f * (float)M_PI * j / DIM + rotationAngle;
                projX += v.coords[j] * cosf(theta);
                projY += v.coords[j] * sinf(theta);
            }
            vertexBuffer[i].x = projX * baseScale + centerX;
            vertexBuffer[i].y = projY * baseScale + centerY;
            vertexBuffer[i].color = getPetrieColor(v.hammingWeight);
        }

        // --- CRITICAL FIX FOR ALPHA BLENDING ---
        // 1. Set Blend Mode on the renderer
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);

        // 2. Draw Edges (Transparent Wireframe)
        // Note: Using a low alpha (e.g., 50) for the 'glow' look
        for (const auto& edge : hypercubeEdges) {
            const auto& v1 = vertexBuffer[edge.v1];
            const auto& v2 = vertexBuffer[edge.v2];

            // We use a dim cyan/white for the edges to make the vertex colors pop
            SDL_SetRenderDrawColor(renderer, 100, 200, 255, 40);
            SDL_RenderLine(renderer, v1.x, v1.y, v2.x, v2.y);
        }

        // 3. Draw Vertices (Solid Dots)
        for (int i = 0; i < NUM_VERTICES; ++i) {
            const auto& v = vertexBuffer[i];
            // Vertices are drawn at full opacity (255)
            SDL_SetRenderDrawColor(renderer, v.color.r, v.color.g, v.color.b, 255);

            SDL_FRect dot = { v.x - 2.5f, v.y - 2.5f, 5.0f, 5.0f };
            SDL_RenderFillRect(renderer, &dot);
        }

        SDL_RenderPresent(renderer);
        SDL_Delay(16); // Target ~60fps
    }

    SDL_Quit();
    return 0;
}
