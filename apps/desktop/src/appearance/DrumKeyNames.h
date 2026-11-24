#pragma once

namespace desktop {

constexpr const char* drumKeyName(int pitch) {
    constexpr const char* names[]{
        "Scratch Push","Scratch Pull","Sticks","Square Click","Click Metronome","Bell Metronome","Kick Drum 2","Kick Drum 1",
        "Side Stick","Snare Drum 1","Hand Clap","Snare Drum 2","Low Tom 2","Closed Hi-Hat","Low Tom 1","Pedal Hi-Hat",
        "Low Tom","Open Hi-Hat","Low-Mid Tom","Hi-Mid Tom","Crash Cymbal 1","High Tom","Ride Cymbal 1","Chinese Cymbal",
        "Ride Bell","Tambourine","Splash Cymbal","Cowbell","Crash Cymbal 2","Vibraslap","Ride Cymbal 2","Hi Bongo",
        "Low Bongo","Mute Hi Conga","Open Hi Conga","Low Conga","High Timbale","Low Timbale","High Agogo","Low Agogo",
        "Cabasa","Maracas","Short Whistle","Long Whistle","Short Guiro","Long Guiro","Claves","Hi Wood Block",
        "Low Wood Block","Mute Cuica","Open Cuica","Mute Triangle","Open Triangle"};
    return pitch >= 29 && pitch <= 81 ? names[pitch - 29] : "";
}

}
