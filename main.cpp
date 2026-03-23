#include "raylib.h"
#include "rlgl.h"
#include <array>
#include <random>
#include <algorithm>

int main()
{
    constexpr auto screenWidth = 1280;
    constexpr auto screenHeight = 720;
    constexpr auto gridWidth = 512;
    constexpr auto gridHeight = 512;
    constexpr auto targetFPS = 60;

    constexpr auto baseInterval = 0.05f;
    constexpr auto minSpeed = 1;
    constexpr auto maxSpeed = 30;

    constexpr auto zoomMin = 0.1f;
    constexpr auto zoomMax = 5.0f;
    constexpr auto zoomStep = 0.1f;
    constexpr auto defaultZoom = 1.0f;
    constexpr auto viewScale = 2.0f;

    constexpr auto uiPadding = 10;
    constexpr auto uiFontSize = 20;
    constexpr auto uiSmallFontSize = 14;
    constexpr auto uiLineHeight = 25;
    constexpr auto uiControlsFontSize = 16;

    InitWindow(screenWidth, screenHeight, "Conway's Game of Life");
    SetTargetFPS(targetFPS);

    std::array<RenderTexture2D, 2> buffers{
        LoadRenderTexture(gridWidth, gridHeight),
        LoadRenderTexture(gridWidth, gridHeight)
    };
    auto currentBuffer = std::size_t{0};

    for (auto& buffer : buffers) {
        BeginTextureMode(buffer);
        ClearBackground(BLACK);
        EndTextureMode();
    }

    auto gameOfLifeShader = LoadShader(0, "game_of_life.fs");

    auto resolutionLoc = GetShaderLocation(gameOfLifeShader, "resolution");
    auto resolution = Vector2{static_cast<float>(gridWidth), static_cast<float>(gridHeight)};
    SetShaderValue(gameOfLifeShader, resolutionLoc, &resolution, SHADER_UNIFORM_VEC2);

    auto zoom = defaultZoom;
    auto pan = Vector2{0.0f, 0.0f};
    auto isPanning = false;
    auto panStart = Vector2{0.0f, 0.0f};

    auto paused = false;
    auto speedMultiplier = minSpeed;
    auto timer = 0.0f;

    auto isDrawing = false;
    auto isErasing = false;

    auto ScreenToGrid = [&](Vector2 screenPos) -> Vector2 {
        auto centerX = static_cast<float>(screenWidth) / 2.0f + pan.x;
        auto centerY = static_cast<float>(screenHeight) / 2.0f + pan.y;
        auto scale = zoom * viewScale;

        auto gridX = (screenPos.x - centerX) / scale + static_cast<float>(gridWidth) / 2.0f;
        auto gridY = (screenPos.y - centerY) / scale + static_cast<float>(gridHeight) / 2.0f;

        return {gridX, gridY};
    };

    auto SetCell = [&](int x, int y, bool alive) {
        if (x < 0 || x >= gridWidth || y < 0 || y >= gridHeight) return;

        auto cellImage = GenImageColor(1, 1, alive ? GREEN : BLACK);
        auto cellTex = LoadTextureFromImage(cellImage);
        UnloadImage(cellImage);

        BeginTextureMode(buffers[currentBuffer]);
        DrawTexture(cellTex, x, y, WHITE);
        EndTextureMode();

        UnloadTexture(cellTex);
    };

    auto RandomizeGrid = [&]() {
        auto randomImage = GenImageColor(gridWidth, gridHeight, BLACK);
        auto* pixels = static_cast<Color*>(randomImage.data);

        auto rd = std::random_device{};
        auto gen = std::mt19937{rd()};
        auto dis = std::uniform_int_distribution<>{0, 1};

        auto cellCount = gridWidth * gridHeight;
        for (auto i = 0; i < cellCount; ++i) {
            pixels[i] = dis(gen) ? GREEN : BLACK;
        }

        auto randomTex = LoadTextureFromImage(randomImage);
        UnloadImage(randomImage);

        BeginTextureMode(buffers[currentBuffer]);
        ClearBackground(BLACK);
        DrawTexture(randomTex, 0, 0, WHITE);
        EndTextureMode();

        UnloadTexture(randomTex);
    };

    auto ClearGrid = [&]() {
        BeginTextureMode(buffers[currentBuffer]);
        ClearBackground(BLACK);
        EndTextureMode();
    };

    auto HomeView = [&]() {
        zoom = defaultZoom;
        pan = {0.0f, 0.0f};
    };

    RandomizeGrid();

    while (!WindowShouldClose())
    {
        auto deltaTime = GetFrameTime();
        auto mousePos = GetMousePosition();

        if (IsKeyPressed(KEY_SPACE)) {
            paused = !paused;
        }

        if (IsKeyPressed(KEY_R)) {
            RandomizeGrid();
        }

        if (IsKeyPressed(KEY_C)) {
            ClearGrid();
        }

        if (IsKeyPressed(KEY_H)) {
            HomeView();
        }

        if (IsKeyPressed(KEY_UP)) {
            speedMultiplier = std::min(speedMultiplier + 1, maxSpeed);
        }
        if (IsKeyPressed(KEY_DOWN)) {
            speedMultiplier = std::max(speedMultiplier - 1, minSpeed);
        }

        auto wheel = GetMouseWheelMove();
        if (wheel != 0.0f) {
            zoom = std::clamp(zoom + wheel * zoomStep, zoomMin, zoomMax);
        }

        if (IsMouseButtonPressed(MOUSE_BUTTON_MIDDLE)) {
            isPanning = true;
            panStart = mousePos;
        }
        if (IsMouseButtonReleased(MOUSE_BUTTON_MIDDLE)) {
            isPanning = false;
        }
        if (isPanning) {
            auto delta = Vector2{mousePos.x - panStart.x, mousePos.y - panStart.y};
            pan.x += delta.x;
            pan.y += delta.y;
            panStart = mousePos;
        }

        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            isDrawing = true;
        }
        if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
            isDrawing = false;
        }

        if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) {
            isErasing = true;
        }
        if (IsMouseButtonReleased(MOUSE_BUTTON_RIGHT)) {
            isErasing = false;
        }

        if (isDrawing || isErasing) {
            auto gridPos = ScreenToGrid(mousePos);
            auto gx = static_cast<int>(gridPos.x);
            auto gy = static_cast<int>(gridPos.y);

            if (gx >= 0 && gx < gridWidth && gy >= 0 && gy < gridHeight) {
                SetCell(gx, gy, isDrawing);
            }
        }

        if (!paused) {
            timer += deltaTime;
            if (timer >= baseInterval / static_cast<float>(speedMultiplier)) {
                timer = 0.0f;

                auto srcBuffer = currentBuffer;
                auto dstBuffer = 1u - currentBuffer;

                BeginTextureMode(buffers[dstBuffer]);
                BeginShaderMode(gameOfLifeShader);

                auto source = Rectangle{0, 0, static_cast<float>(gridWidth), static_cast<float>(gridHeight)};
                auto dest = Rectangle{0, 0, static_cast<float>(gridWidth), static_cast<float>(gridHeight)};
                auto origin = Vector2{0.0f, 0.0f};

                source.height = -source.height;

                DrawTexturePro(buffers[srcBuffer].texture, source, dest, origin, 0.0f, WHITE);

                EndShaderMode();
                EndTextureMode();

                currentBuffer = dstBuffer;
            }
        }

        BeginDrawing();
        ClearBackground(DARKGRAY);

        auto scale = zoom * viewScale;
        auto displayWidth = static_cast<float>(gridWidth) * scale;
        auto displayHeight = static_cast<float>(gridHeight) * scale;
        auto displayX = (static_cast<float>(screenWidth) - displayWidth) / 2.0f + pan.x;
        auto displayY = (static_cast<float>(screenHeight) - displayHeight) / 2.0f + pan.y;

        auto sourceRect = Rectangle{0, 0, static_cast<float>(gridWidth), static_cast<float>(gridHeight)};
        auto destRect = Rectangle{displayX, displayY, displayWidth, displayHeight};
        auto originRect = Vector2{0.0f, 0.0f};

        sourceRect.height = -sourceRect.height;

        DrawTexturePro(buffers[currentBuffer].texture, sourceRect, destRect, originRect, 0.0f, WHITE);

        auto uiY = uiPadding;
        DrawText(TextFormat("FPS: %d", GetFPS()), uiPadding, uiY, uiFontSize, WHITE);
        uiY += uiLineHeight;
        DrawText(paused ? "PAUSED" : "RUNNING", uiPadding, uiY, uiFontSize, paused ? RED : GREEN);
        uiY += uiLineHeight;
        DrawText(TextFormat("Speed: %dx", speedMultiplier), uiPadding, uiY, uiFontSize, WHITE);
        uiY += uiLineHeight;
        DrawText(TextFormat("Zoom: %.1fx", zoom), uiPadding, uiY, uiFontSize, WHITE);

        auto controlsY = screenHeight - 7 * uiLineHeight;
        DrawText("Controls:", uiPadding, controlsY, uiControlsFontSize, YELLOW);
        controlsY += uiLineHeight;
        DrawText("SPACE: Pause/Resume", uiPadding, controlsY, uiSmallFontSize, WHITE);
        controlsY += uiLineHeight;
        DrawText("R: Random  C: Clear  H: Home", uiPadding, controlsY, uiSmallFontSize, WHITE);
        controlsY += uiLineHeight;
        DrawText("UP/DOWN: Speed", uiPadding, controlsY, uiSmallFontSize, WHITE);
        controlsY += uiLineHeight;
        DrawText("Scroll: Zoom", uiPadding, controlsY, uiSmallFontSize, WHITE);
        controlsY += uiLineHeight;
        DrawText("Middle Mouse: Pan", uiPadding, controlsY, uiSmallFontSize, WHITE);
        controlsY += uiLineHeight;
        DrawText("Left Click: Draw  Right Click: Erase", uiPadding, controlsY, uiSmallFontSize, WHITE);

        EndDrawing();
    }

    UnloadShader(gameOfLifeShader);
    for (auto& buffer : buffers) {
        UnloadRenderTexture(buffer);
    }
    CloseWindow();

    return 0;
}
