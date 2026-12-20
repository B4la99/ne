#pragma once
#include "platform/input.hpp"
#include <functional>

class Mainloop {
public:
    // frame wird jeden Durchlauf aufgerufen, false = beenden
    void run(const std::function<bool(float dt, const Input& input)>& frame);

private:
    void getTime();

    Input input;
    Uint64 last = 0;
    float dt = 0.0f;
};
