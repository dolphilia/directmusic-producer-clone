#pragma once
namespace producer::music {
// Seconds and linear sustain, independent of DLS encoding or audio devices.
struct Envelope {double attack=0.003,decay=0,sustain=1,release=0.015;};
}
