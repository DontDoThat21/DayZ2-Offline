#pragma once

class FRelayFootsteps
{
public:
    bool Step(double Now, bool Grounded, bool Moving, bool Crouched, bool Sprinting)
    {
        if (!Grounded || !Moving)
        {
            NextStep = Now;
            return false;
        }
        if (Now < NextStep) return false;
        NextStep = Now + (Crouched ? .65 : Sprinting ? .32 : .45);
        return true;
    }

private:
    double NextStep = 0;
};
