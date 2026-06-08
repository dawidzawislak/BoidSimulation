#define GLM_ENABLE_EXPERIMENTAL
#define GLM_FORCE_INTRINSICS

#include "Application.h"

#include <iostream>

int main() {
    Application app(1280, 720);

    app.run();

    return 0;
}

/* TODO list */
// // --------
// Improvements
// 1. Add scenes manager to switch between different setups (standard, obstacles/leader/hunter examples)
// 2. Add spawning boids
// 3. Add different types of boids
// 4. Add targets
// 5. Implement different simulation views (toggle skymap, draw boids differently, add some vectors etc. to visualization)