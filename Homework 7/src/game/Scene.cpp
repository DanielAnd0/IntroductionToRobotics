

#include "Scene.hpp"
#include "esp_timer.h"
#include "esp_random.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "drivers/Buzzer.hpp"
#include "drivers/LCD.hpp"

// These functions are provided by your LCD driver.
extern void lcdCommand(uint8_t command);
extern void lcdSetCursor(uint8_t column, uint8_t row);
extern void lcdPrint(const char *text);

Scene::Scene()
{
    gameRunning_ = false;
}

bool Scene::IsRunning() const
{
    return gameRunning_;
}

void Scene::ShowStartMessage()
{
    lcdCommand(0x01);

    lcdSetCursor(0, 0);
    lcdPrint("Traffic Racer");

    lcdSetCursor(0, 1);
    lcdPrint("Move hand to go");
}

void Scene::ShowDeathMessage()
{
    lcdCommand(0x01);

    lcdSetCursor(0, 0);
    lcdPrint("Car crashed!");
    playGameOverSound();
    lcdSetCursor(0, 1);
    lcdPrint("Move hand to retry");
   
    gameRunning_ = false;
}

void Scene::Restart()
{
    for (int r = 0; r < 2; r++)
    {
        for (int c = 0; c < 16; c++)
        {
            contents_[r][c] = ' ';
        }

        contents_[r][16] = '\0';
    }

    contents_[0][0] = car_;

    frameStepMs_ = 300;
    totalFrames_ = 0;
    previousFrameUs_ = esp_timer_get_time();

    gameRunning_ = true;

    Render();
}
void Scene::Render()
{
    for (int row = 0; row < 2; row++)
    {
        lcdSetCursor(0, row);

        for (int col = 0; col < 16; col++)
        {
            if (contents_[row][col] == car_)
                lcdData(0);
            else
                lcdData(contents_[row][col]);
        }
    }
}

void Scene::MoveCar(int direction)
{
    if (!gameRunning_)
        return;

    int currentRow = -1;

    for (int r = 0; r < 2; r++)
    {
        if (contents_[r][0] == car_)
        {
            currentRow = r;
            break;
        }
    }

    if (currentRow == -1)
        return;

    int newRow = currentRow + direction;

    if (newRow < 0 || newRow > 1)
        return;

    if (contents_[newRow][0] == obstacle_)
    {
        ShowDeathMessage();
        return;
    }

    contents_[newRow][0] = car_;
    contents_[currentRow][0] = ' ';

    Render();
}

void Scene::Update(bool brake)
{
    if (!gameRunning_)
        return;

    int64_t now = esp_timer_get_time();

    int intervalMs = frameStepMs_;

    if (brake)
        intervalMs += 150;

    if (now - previousFrameUs_ < intervalMs * 1000LL)
        return;

    previousFrameUs_ = now;

    // Check collision.
    for (int r = 0; r < 2; r++)
    {
        if (contents_[r][0] == car_ &&
            contents_[r][1] == obstacle_)
        {
            ShowDeathMessage();
            return;
        }
    }

    // Move obstacles to the left.
    for (int r = 0; r < 2; r++)
    {
        for (int c = 0; c < 15; c++)
        {
            if (contents_[r][c] != car_)
                contents_[r][c] = contents_[r][c + 1];
        }
    }

    // Generate a new obstacle.
    int randomValue = esp_random() % 4;

    contents_[0][15] = ' ';
    contents_[1][15] = ' ';

    if (randomValue == 0)
        contents_[0][15] = obstacle_;

    else if (randomValue == 1)
        contents_[1][15] = obstacle_;

    // Avoid creating an unavoidable obstacle pattern.
    for (int r = 0; r < 2; r++)
    {
        if (contents_[r][14] == obstacle_)
            contents_[1 - r][15] = ' ';
    }

    totalFrames_++;

    if (totalFrames_ % 10 == 0 && frameStepMs_ > 200) //increase difficulty over time   
        frameStepMs_ -= 20;

    Render();
}

void Scene::HandleTilt(int direction)
{
    // Suntem în Game Over.
    if (!gameRunning_)
    {
        // Așteptăm revenirea la poziția neutră.
        if (direction == 0)
        {
            restartArmed_ = true;
            return;
        }

        // O nouă înclinare pornește jocul.
        if (restartArmed_)
        {
            playRestartSound();

            Restart();

            restartArmed_ = false;
            lastDirection_ = direction;
        }
        return;
    }

    // Suntem în joc.
    if (direction == 0)
    {
        lastDirection_ = 0;
        return;
    }

    if (direction == lastDirection_)
        return;

    MoveCar(direction);

    lastDirection_ = direction;
}