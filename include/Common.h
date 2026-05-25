#pragma once

#include "AppConfig.h"

class Common
{
private:
    
public:
    bool timeToRun(time_t &lastRunTime, uint32_t intervalMs)
    {
        const time_t now = millis();
        if ((now - lastRunTime) >= intervalMs)
        {
            lastRunTime = now;
            return true;
        }
        return false;
    }
};


