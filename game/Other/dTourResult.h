#pragma once

// the result of a tour (only what is used is here)
class TourResult
{
public:
    TourResult() = delete;

    static TourResult* s_pInstance; // can be NULL
};
