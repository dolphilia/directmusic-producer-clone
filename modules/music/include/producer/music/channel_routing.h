#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ProducerChannelRoute {
    int64_t time;
    uint32_t channel;
    uint32_t target;
#ifdef __cplusplus
    uint32_t groups = 1;
#else
    uint32_t groups;
#endif
} ProducerChannelRoute;

typedef struct ProducerChannelRouting ProducerChannelRouting;

typedef enum ProducerChannelRoutingResult {
    PRODUCER_CHANNEL_ROUTING_OK,
    PRODUCER_CHANNEL_ROUTING_INVALID_CHANNEL,
    PRODUCER_CHANNEL_ROUTING_CAPACITY_EXCEEDED,
    PRODUCER_CHANNEL_ROUTING_OUT_OF_MEMORY
} ProducerChannelRoutingResult;

/* Build an immutable index. An empty index is represented by NULL. */
ProducerChannelRoutingResult producer_channel_routing_create(const ProducerChannelRoute *routes,
    size_t count, ProducerChannelRouting **result);
void producer_channel_routing_destroy(ProducerChannelRouting *routing);

/* Lookup allocates no memory. A mute is returned as UINT32_MAX. When no
   matching change applies, return false and leave target untouched. */
bool producer_channel_routing_lookup(const ProducerChannelRouting *routing, uint32_t channel,
    uint32_t groups, int64_t time, uint32_t *target);

#ifdef __cplusplus
}
#endif
