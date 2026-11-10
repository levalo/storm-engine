#pragma once

#include "controls.h"

class CannonFireInput
{
  public:
    bool Update(CONTROL_STATE_TYPE state, bool enabled, bool fireRequested)
    {
        if (!enabled || state == CST_INACTIVE)
        {
            Reset();
            return false;
        }

        handled = handled || fireRequested;
        if (state == CST_ACTIVATED)
            armed = true;
        else if (state == CST_INACTIVATED)
        {
            const bool fire = armed && !handled;
            Reset();
            return fire;
        }
        return false;
    }

  private:
    void Reset()
    {
        armed = false;
        handled = false;
    }

    bool armed = false;
    bool handled = false;
};
