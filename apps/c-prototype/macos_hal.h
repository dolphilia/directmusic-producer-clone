#pragma once

#include "bridge.h"

typedef struct PrototypeHalOutput PrototypeHalOutput;

PrototypeHalOutput *prototype_hal_open(ProducerPrototype *project, const char *device_uid,
                                       unsigned requested_frames, bool log_audio,
                                       char *error, size_t error_size);
// Poll on the window thread. Returns a status message when the device or its availability changes.
const char *prototype_hal_poll(PrototypeHalOutput *output, ProducerPrototype *project);
uint64_t prototype_hal_dropped_blocks(const PrototypeHalOutput *output);
uint64_t prototype_hal_last_onset_ns(const PrototypeHalOutput *output);
bool prototype_hal_close(PrototypeHalOutput *output, ProducerPrototype *project);
