/****************************************************************************************
 * File:        visual.cpp
 * Author:      elie.ravoux
 * Company:     Politecnico di Torino
 * Division:    Department of Control and Computer Engineering (DAUIN)
 *
 * Description:
 *    Visualisation 3D (Raylib) de la simulation et des risques de collision.
 ****************************************************************************************/

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <exception>
#include <iostream>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "Catalogue.h"
#include "raylib.h"
#include "raymath.h"
#include "cpu.h"

using namespace std;
using namespace std::chrono;

static void runSimulationWorker(
    Catalogue &catalogue,
    mutex &stateMutex,
    vector<SatelliteState> &latestSnapshot,
    atomic<uint64_t> &snapshotVersion,
    atomic<bool> &stopRequested,
    atomic<bool> &workerDone,
    int nbStep,
    double timeBetween2Steps,
    double trigger)
{
    const auto pauseDuration = duration<double>(timeBetween2Steps);

    try
    {
        for (int step = 1; step <= nbStep && !stopRequested.load(memory_order_relaxed); ++step)
        {
            cout << "[Worker] step " << step << "/" << nbStep << " -> optimizedCpu start\n" << flush;
            const auto start = steady_clock::now();
            optimizedCpu(catalogue, timeBetween2Steps, trigger);
            const auto end = steady_clock::now();
            const double calcMs = duration<double, milli>(end - start).count();

            cout << "[Worker] step " << step << "/" << nbStep << " -> saveSatellites start\n" << flush;
            uint64_t newVersion = 0;
            {
                lock_guard<mutex> lock(stateMutex);
                catalogue.saveSatellites();
                latestSnapshot = catalogue.getSatellitesStateBackup();
                newVersion = snapshotVersion.fetch_add(1, memory_order_release) + 1;
            }

            cout << "[Step " << step << "/" << nbStep << "] calcul: " << calcMs << " ms"
                 << " | states: " << latestSnapshot.size()
                 << " | snap v" << newVersion << "\n" << flush;

            if (step < nbStep && timeBetween2Steps > 0.0)
            {
                const auto sleepEnd = steady_clock::now() + pauseDuration;
                while (!stopRequested.load(memory_order_relaxed) && steady_clock::now() < sleepEnd)
                {
                    this_thread::sleep_for(milliseconds(20));
                }
            }
        }
    }
    catch (const exception &e)
    {
        cerr << "[Worker] exception: " << e.what() << "\n" << flush;
    }
    catch (...)
    {
        cerr << "[Worker] unknown exception\n" << flush;
    }

    workerDone.store(true, memory_order_release);
    cout << "[Worker] finished\n" << flush;
}

static Camera3D makeDefaultCamera()
{
    Camera3D camera{};
    camera.position = {22.0f, 18.0f, 22.0f};
    camera.target = {0.0f, 0.0f, 0.0f};
    camera.up = {0.0f, 1.0f, 0.0f};
    camera.fovy = 45.0f;
    camera.projection = CAMERA_PERSPECTIVE;
    return camera;
}

static void updateInteractiveCamera(Camera3D &camera, float dt)
{
    Vector3 offset = Vector3Subtract(camera.position, camera.target);
    float radius = Vector3Length(offset);
    if (radius < 1.0f)
    {
        radius = 1.0f;
    }

    // 1. Rotation manuelle au clic droit (ou clic gauche si tu préfères : remplace MOUSE_BUTTON_RIGHT)
    if (IsMouseButtonDown(MOUSE_BUTTON_RIGHT))
    {
        const Vector2 delta = GetMouseDelta();
        constexpr float rotateSpeed = 0.0045f;

        float yaw = atan2f(offset.x, offset.z);
        float pitch = asinf(Clamp(offset.y / radius, -0.98f, 0.98f));

        yaw -= delta.x * rotateSpeed;
        pitch = Clamp(pitch + delta.y * rotateSpeed, -1.48f, 1.48f);

        const float cosPitch = cosf(pitch);
        offset.x = radius * cosPitch * sinf(yaw);
        offset.y = radius * sinf(pitch);
        offset.z = radius * cosPitch * cosf(yaw);
    }

    // 2. Zoom à la molette (adaptatif à la distance)
    const float wheel = GetMouseWheelMove();
    if (wheel != 0.0f)
    {
        const float zoomFactor = 1.0f - wheel * 0.12f;
        radius = Clamp(radius * zoomFactor, 2.5f, 250.0f);
        offset = Vector3Scale(Vector3Normalize(offset), radius);
    }

    // 3. Panoramique (clic molette ou Shift + clic droit)
    if (IsMouseButtonDown(MOUSE_BUTTON_MIDDLE) ||
        (IsMouseButtonDown(MOUSE_BUTTON_RIGHT) && (IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT))))
    {
        const Vector2 delta = GetMouseDelta();
        const Vector3 forward = Vector3Normalize(Vector3Subtract(camera.target, camera.position));
        const Vector3 right = Vector3Normalize(Vector3CrossProduct(forward, camera.up));
        const Vector3 up = Vector3CrossProduct(right, forward);

        const float panSpeed = radius * 0.0018f;
        const Vector3 pan = Vector3Add(
            Vector3Scale(right, -delta.x * panSpeed),
            Vector3Scale(up, delta.y * panSpeed));

        camera.target = Vector3Add(camera.target, pan);
    }

    // 4. Déplacement clavier optionnel (ZQSD / flèches)
    const float moveSpeed = radius * 0.8f * dt;
    const Vector3 flatForward = Vector3Normalize({camera.target.x - camera.position.x, 0.0f, camera.target.z - camera.position.z});
    const Vector3 right = Vector3Normalize(Vector3CrossProduct(flatForward, camera.up));

    Vector3 move{0.0f, 0.0f, 0.0f};
    if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP))    move = Vector3Add(move, flatForward);
    if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN))  move = Vector3Subtract(move, flatForward);
    if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) move = Vector3Add(move, right);
    if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT))  move = Vector3Subtract(move, right);

    if (Vector3LengthSqr(move) > 0.0f)
    {
        const Vector3 deltaMove = Vector3Scale(Vector3Normalize(move), moveSpeed);
        camera.target = Vector3Add(camera.target, deltaMove);
    }

    camera.position = Vector3Add(camera.target, offset);
}

int main(int argc, char *argv[])
{
    if (argc < 5)
    {
        cerr << "Usage : visual csvFile nbStep timeBetween2Steps(in s) trigger(in km)\n";
        return -1;
    }

    Catalogue catalogue(argv[1]);
    const int nbStep = stoi(argv[2]);
    const double timeBetween2Steps = stod(argv[3]);
    const double trigger = stod(argv[4]);

    // 1 unité Raylib = 1 000 km (LEO ~6.7-7.2, Terre ~6.37)
    constexpr float scale = 0.001f;
    constexpr float earthRadiusScaled = 6371.0f * scale;

    mutex stateMutex;
    vector<SatelliteState> displayStates;
    atomic<uint64_t> snapshotVersion{0};
    atomic<bool> stopRequested{false};
    atomic<bool> workerDone{false};

    {
        lock_guard<mutex> lock(stateMutex);
        displayStates = catalogue.getSatellitesStateBackup();
        if (!displayStates.empty())
        {
            snapshotVersion.store(1, memory_order_release);
        }
    }

    thread worker(
        runSimulationWorker,
        ref(catalogue),
        ref(stateMutex),
        ref(displayStates),
        ref(snapshotVersion),
        ref(stopRequested),
        ref(workerDone),
        nbStep,
        timeBetween2Steps,
        trigger);

    InitWindow(1280, 720, "Satellites 3D");
    SetTargetFPS(60);

    Camera3D camera = makeDefaultCamera();
    vector<SatelliteState> localCopy;
    uint64_t lastRenderedVersion = 0;
    double lastMaxDeltaKm = 0.0;
    auto lastDebugLog = steady_clock::now();

    while (!WindowShouldClose())
    {
        if (IsKeyPressed(KEY_R))
        {
            camera = makeDefaultCamera();
        }

        updateInteractiveCamera(camera, GetFrameTime());

        const uint64_t currentVersion = snapshotVersion.load(memory_order_acquire);
        if (currentVersion != lastRenderedVersion)
        {
            vector<SatelliteState> nextCopy;
            {
                lock_guard<mutex> lock(stateMutex);
                nextCopy = displayStates;
            }

            if (!localCopy.empty() && !nextCopy.empty())
            {
                double maxDelta = 0.0;
                const size_t n = min(localCopy.size(), nextCopy.size());
                for (size_t i = 0; i < n; ++i)
                {
                    const double dx = nextCopy[i].x - localCopy[i].x;
                    const double dy = nextCopy[i].y - localCopy[i].y;
                    const double dz = nextCopy[i].z - localCopy[i].z;
                    const double d = sqrt(dx * dx + dy * dy + dz * dz);
                    if (d > maxDelta)
                    {
                        maxDelta = d;
                    }
                }
                lastMaxDeltaKm = maxDelta;
            }

            localCopy = std::move(nextCopy);
            lastRenderedVersion = currentVersion;
        }

        int collidedCount = 0;
        int finiteCount = 0;

        BeginDrawing();
        ClearBackground(BLACK);

        BeginMode3D(camera);
        DrawSphereWires({0.0f, 0.0f, 0.0f}, earthRadiusScaled, 16, 16, DARKBLUE);
        DrawSphere({0.0f, 0.0f, 0.0f}, 0.25f, YELLOW);

        for (const auto &s : localCopy)
        {
            if (!std::isfinite(s.x) || !std::isfinite(s.y) || !std::isfinite(s.z))
            {
                continue;
            }
            ++finiteCount;

            const Vector3 pos{
                static_cast<float>(s.x) * scale,
                static_cast<float>(s.y) * scale,
                static_cast<float>(s.z) * scale};

            if (s.collided != 0)
            {
                ++collidedCount;
                DrawSphere(pos, 0.14f, RED);
            }
            else
            {
                DrawPoint3D(pos, SKYBLUE);
            }
        }

        EndMode3D();

        const bool done = workerDone.load(memory_order_acquire);
        DrawText(TextFormat("Satellites: %d | Collisions: %d | Scale: 1 = 1000 km", finiteCount, collidedCount), 12, 36, 18, RAYWHITE);
        DrawText(TextFormat("Snap v%llu | MaxDelta: %.2f km | Worker: %s",
                            static_cast<unsigned long long>(lastRenderedVersion),
                            lastMaxDeltaKm,
                            done ? "DONE" : "RUNNING"),
                 12, 60, 16, YELLOW);
        DrawText("RMB: orbit | Wheel: zoom | MMB/Shift+RMB: pan | ZQSD/Arrows: move | R: reset | ESC: quit", 12, 84, 16, LIGHTGRAY);
        DrawFPS(12, 12);
        EndDrawing();

        const auto now = steady_clock::now();
        if (duration<double>(now - lastDebugLog).count() >= 1.0)
        {
            lastDebugLog = now;
            cout << "[UI] snap=" << lastRenderedVersion
                 << " workerDone=" << done
                 << " localCopy=" << localCopy.size()
                 << " finite=" << finiteCount
                 << " collided=" << collidedCount
                 << " maxDeltaKm=" << lastMaxDeltaKm << "\n" << flush;
        }
    }

    stopRequested.store(true, memory_order_release);
    if (worker.joinable())
    {
        worker.join();
    }

    CloseWindow();
    return 0;
}