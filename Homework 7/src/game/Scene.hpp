
#pragma once

#include <cstdint>

class Scene
{
public:
    Scene();

    void ShowStartMessage();
    void ShowDeathMessage();
    void Restart();
    void Render();

    void Update(bool brake);
    void MoveCar(int direction);
    void HandleTilt(int direction);
    bool IsRunning() const;

private:
    char contents_[2][17];
    int lastDirection_ = 0;
    bool restartArmed_ = false;
    const char car_ = '>';
    const char obstacle_ = 'O';

    bool gameRunning_ = false;

    int frameStepMs_ = 300;
    int64_t previousFrameUs_ = 0;
    int totalFrames_ = 0;
};
