#include <producer/music/channel_routing.h>

#include <stdlib.h>

enum { maximum_routes = 2000000 };

typedef struct RouteChange {
    int64_t time;
    uint32_t channel;
    uint32_t groups;
    uint32_t target;
    uint32_t order;
} RouteChange;

typedef struct RouteLane {
    uint32_t channel;
    uint32_t groups;
    size_t begin;
    size_t end;
} RouteLane;

struct ProducerChannelRouting {
    RouteChange *changes;
    RouteLane *lanes;
    size_t lane_count;
};

static int compare_changes(const void *left, const void *right)
{
    const RouteChange *a = left;
    const RouteChange *b = right;
    if (a->channel != b->channel) return a->channel < b->channel ? -1 : 1;
    if (a->groups != b->groups) return a->groups < b->groups ? -1 : 1;
    if (a->time != b->time) return a->time < b->time ? -1 : 1;
    return (a->order > b->order) - (a->order < b->order);
}

static bool share_lane(const RouteChange *a, const RouteChange *b)
{
    return a->channel == b->channel && a->groups == b->groups;
}

ProducerChannelRoutingResult producer_channel_routing_create(const ProducerChannelRoute *routes,
    size_t count, ProducerChannelRouting **result)
{
    *result = NULL;
    if (count > maximum_routes) return PRODUCER_CHANNEL_ROUTING_CAPACITY_EXCEEDED;

    size_t enabled = 0;
    for (size_t i = 0; i < count; ++i) {
        const ProducerChannelRoute *route = &routes[i];
        if (route->channel >= UINT32_C(0xfffffffc) ||
            (route->target >= UINT32_C(0xfffffffc) && route->target != UINT32_MAX))
            return PRODUCER_CHANNEL_ROUTING_INVALID_CHANNEL;
        if (route->groups) ++enabled;
    }
    if (!enabled) return PRODUCER_CHANNEL_ROUTING_OK;

    ProducerChannelRouting *routing = malloc(sizeof(*routing));
    if (!routing) return PRODUCER_CHANNEL_ROUTING_OUT_OF_MEMORY;
    *routing = (ProducerChannelRouting){0};
    routing->changes = malloc(enabled * sizeof(*routing->changes));
    if (!routing->changes) {
        producer_channel_routing_destroy(routing);
        return PRODUCER_CHANNEL_ROUTING_OUT_OF_MEMORY;
    }
    RouteChange *changes = routing->changes;
    for (size_t i = 0, next = 0; i < count; ++i) {
        const ProducerChannelRoute *route = &routes[i];
        if (route->groups)
            changes[next++] = (RouteChange){route->time, route->channel, route->groups, route->target, (uint32_t)i};
    }
    qsort(changes, enabled, sizeof(*changes), compare_changes);

    size_t lane_count = 1;
    for (size_t i = 1; i < enabled; ++i)
        if (!share_lane(&changes[i - 1], &changes[i])) ++lane_count;
    routing->lanes = malloc(lane_count * sizeof(*routing->lanes));
    if (!routing->lanes) {
        producer_channel_routing_destroy(routing);
        return PRODUCER_CHANNEL_ROUTING_OUT_OF_MEMORY;
    }
    routing->lane_count = lane_count;
    for (size_t first = 0, lane = 0; first < enabled; ++lane) {
        size_t end = first + 1;
        while (end < enabled && share_lane(&changes[first], &changes[end])) ++end;
        routing->lanes[lane] = (RouteLane){changes[first].channel, changes[first].groups, first, end};
        first = end;
    }

    *result = routing;
    return PRODUCER_CHANNEL_ROUTING_OK;
}

void producer_channel_routing_destroy(ProducerChannelRouting *routing)
{
    if (!routing) return;
    free(routing->lanes);
    free(routing->changes);
    free(routing);
}

static size_t first_channel(const ProducerChannelRouting *routing, uint32_t channel)
{
    size_t first = 0;
    size_t end = routing->lane_count;
    while (first < end) {
        const size_t middle = first + (end - first) / 2;
        if (routing->lanes[middle].channel < channel) first = middle + 1;
        else end = middle;
    }
    return first;
}

static const RouteChange *last_change(const RouteChange *changes, const RouteLane *lane, int64_t time)
{
    size_t first = lane->begin;
    size_t end = lane->end;
    while (first < end) {
        const size_t middle = first + (end - first) / 2;
        if (changes[middle].time <= time) first = middle + 1;
        else end = middle;
    }
    return first == lane->begin ? NULL : &changes[first - 1];
}

bool producer_channel_routing_lookup(const ProducerChannelRouting *routing, uint32_t channel,
    uint32_t groups, int64_t time, uint32_t *target)
{
    if (!routing || !groups) return false;
    const RouteChange *latest = NULL;
    for (size_t i = first_channel(routing, channel); i < routing->lane_count; ++i) {
        const RouteLane *lane = &routing->lanes[i];
        if (lane->channel != channel) break;
        if (!(lane->groups & groups)) continue;
        const RouteChange *change = last_change(routing->changes, lane, time);
        if (change && (!latest || change->time > latest->time ||
            (change->time == latest->time && change->order > latest->order))) latest = change;
    }
    if (!latest) return false;
    *target = latest->target;
    return true;
}
