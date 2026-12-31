#pragma once

#include "Tunings.h"
#include <array>
#include <atomic>

/*
** The frequencies of a tuning's notes, handed from the thread that makes the tuning to the one that plays:
** neither waits for the other
*/
class Frequencies
{
public:
    void set( const Tunings::Tuning &tuning )
    {
        auto &table = tables[writing];
        for( int i=0; i<(int) table.size(); ++i )
        {
            auto f = tuning.frequencyForMidiNote( i - middle );
            table[i] = f > 0 ? std::min( f, 1e6 ) : 0.0; // a scale can have numbers that make none
        }
        writing = waiting.exchange( writing | fresh ) & 3;
    }

    // The thread that plays, between blocks. True if there are new ones
    bool update()
    {
        if( ( waiting.load() & fresh ) == 0 )
            return false;
        playing = waiting.exchange( playing ) & 3;
        return true;
    }

    double get( int note ) const { return tables[playing][std::min( std::max( 0, note + middle ), (int) tables[playing].size() - 1 )]; }

private:
    static constexpr int middle = 256, fresh = 4;
    std::array<std::array<double, 512>, 3> tables {};
    int playing = 0, writing = 1;
    std::atomic<int> waiting { 2 };
};
