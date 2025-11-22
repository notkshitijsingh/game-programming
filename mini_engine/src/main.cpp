#include <SFML/Graphics.hpp>
#include <SFML/System.hpp>
#include <SFML/Window.hpp>

#include <imgui.h>
#include <imgui-SFML.h>

#include <vector>
#include <cmath>
#include <algorithm>

// ----- Simple physics structs -----
struct RigidBody {
    sf::Vector2f position;
    sf::Vector2f velocity;
    sf::Vector2f size;   // width, height
    bool isStatic = false;
};

struct World {
    std::vector<RigidBody> bodies;
    sf::FloatRect bounds;     // in SFML 3: has .position and .size
    sf::Vector2f gravity;     // pixels per second^2
};

// ----- Physics step -----
void stepWorld(World& world, float dt) {
    auto boundsPos  = world.bounds.position;
    auto boundsSize = world.bounds.size;

    float bottom = boundsPos.y + boundsSize.y;

    for (auto& body : world.bodies) {
        if (body.isStatic) continue;

        // Apply gravity
        body.velocity += world.gravity * dt;

        // Integrate
        body.position += body.velocity * dt;

        // Simple collision with bottom only
        float halfHeight = body.size.y * 0.5f;

        if (body.position.y + halfHeight > bottom) {
            body.position.y = bottom - halfHeight;
            body.velocity.y *= -0.3f; // bounce with damping

            if (std::abs(body.velocity.y) < 10.f) {
                body.velocity.y = 0.f; // settle
            }
        }
    }
}

// ----- Drawing -----
void drawWorld(sf::RenderWindow& window, const World& world) {
    auto boundsPos  = world.bounds.position;
    auto boundsSize = world.bounds.size;

    // Draw world bounds
    sf::RectangleShape box;
    box.setPosition(boundsPos);
    box.setSize(boundsSize);
    box.setFillColor(sf::Color::Transparent);
    box.setOutlineThickness(2.f);
    box.setOutlineColor(sf::Color::White);
    window.draw(box);

    // Draw bodies
    for (const auto& body : world.bodies) {
        sf::RectangleShape rect;
        rect.setSize(body.size);
        rect.setOrigin(body.size * 0.5f);
        rect.setPosition(body.position);
        rect.setFillColor(body.isStatic ? sf::Color(100, 100, 100)
                                        : sf::Color::Cyan);
        window.draw(rect);
    }
}

// ----- ImGui UI -----
void drawUI(World& world, bool& spawnRequested, float& spawnSize, bool& paused) {
    ImGui::Begin("Physics Controls");

    ImGui::Text("World");
    ImGui::Checkbox("Paused", &paused);
    ImGui::SliderFloat("Gravity Y", &world.gravity.y, -2000.0f, 2000.0f);

    ImGui::Separator();

    ImGui::Text("Spawn");
    ImGui::SliderFloat("Spawn Size", &spawnSize, 10.0f, 200.0f);
    if (ImGui::Button("Spawn Box")) {
        spawnRequested = true;
    }

    if (ImGui::Button("Clear Dynamic Bodies")) {
        world.bodies.erase(
            std::remove_if(
                world.bodies.begin(), world.bodies.end(),
                [](const RigidBody& rb) { return !rb.isStatic; }
            ),
            world.bodies.end()
        );
    }

    ImGui::End();
}

int main() {
    // SFML 3: VideoMode takes a Vector2u size
    sf::RenderWindow window(sf::VideoMode({1280u, 720u}), "Mini Engine");
    window.setFramerateLimit(60);

    if (!ImGui::SFML::Init(window)) {
        return -1;
    }

    World world;

    // SFML 3: FloatRect uses {position, size}
    world.bounds = sf::FloatRect({100.f, 50.f}, {800.f, 600.f});
    world.gravity = {0.f, 500.f};

    // Static "ground" body (visual platform at bottom)
    {
        auto boundsPos  = world.bounds.position;
        auto boundsSize = world.bounds.size;

        RigidBody ground;
        ground.isStatic = true;
        ground.size = {boundsSize.x, 20.f};
        ground.position = {
            boundsPos.x + boundsSize.x * 0.5f,
            boundsPos.y + boundsSize.y - 10.f
        };
        ground.velocity = {0.f, 0.f};
        world.bodies.push_back(ground);
    }

    sf::Clock deltaClock;
    float spawnSize = 50.f;
    bool paused = false;

    while (window.isOpen()) {
        // SFML 3: pollEvent returns std::optional<sf::Event>
        while (const auto event = window.pollEvent()) {
            ImGui::SFML::ProcessEvent(window, *event);

            if (event->is<sf::Event::Closed>()) {
                window.close();
            }
        }

        sf::Time dt = deltaClock.restart();

        ImGui::SFML::Update(window, dt);

        bool spawnRequested = false;
        drawUI(world, spawnRequested, spawnSize, paused);

        if (spawnRequested) {
            auto boundsPos  = world.bounds.position;
            auto boundsSize = world.bounds.size;

            RigidBody rb;
            rb.size = {spawnSize, spawnSize};
            rb.position = {
                boundsPos.x + boundsSize.x * 0.5f,
                boundsPos.y + rb.size.y
            };
            rb.velocity = {0.f, 0.f};
            rb.isStatic = false;
            world.bodies.push_back(rb);
        }

        if (!paused) {
            stepWorld(world, dt.asSeconds());
        }

        window.clear(sf::Color::Black);
        drawWorld(window, world);
        ImGui::SFML::Render(window);
        window.display();
    }

    ImGui::SFML::Shutdown();
    return 0;
}
