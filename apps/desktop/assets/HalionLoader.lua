local maxRequest = 1048575
local activeRequests = {}

local function report(path, status)
    savePreset(path .. status .. ".vstpreset", this.program)
end

local function readRequest(path)
    local file = io.open(path .. "load.txt", "r")
    if not file then return end
    local channels, preset, mode, output = file:read("*l", "*l", "*l", "*l")
    file:close()
    return channels, preset, mode, output
end

local function receive(number)
    local base = getUserSubPresetPath():match("^(.-/Steinberg/)")
    if not base then return end
    local path = base .. "DirectMusic Producer/Requests/" .. string.format("%.0f/", number)
    local channels, preset, mode, output = readRequest(path)
    if not channels then return end
    if not channels:match("^%d[%d,]*$") or not preset
        or (preset ~= "local" and preset:sub(1, 11) ~= "vstsound://") then
        return report(path, "failed")
    end

    local rack = this.program.instance
    local slots, last = {}, 0
    for field in channels:gmatch("%d+") do
        local n = tonumber(field)
        if n < 1 or n > 32 or n == 17 or slots[n] or (last > 0 and mode ~= "initial") then
            return report(path, "failed")
        end
        slots[n] = rack:getSlot(n)
        if not slots[n] then return report(path, "failed") end
        last = n
    end
    if output then
        output = tonumber(output)
        if not output or output % 1 ~= 0 or output < 1 or output > 16
            or last < 18 or mode ~= "program" then
            return report(path, "unrouted")
        end
    end

    if preset == "local" then preset = path .. "program.vstpreset" end
    for n in pairs(slots) do activeRequests[n] = number end
    local function free(row)
        local program = rack:getProgram(row)
        return not program or #program.assignedSlots == 0
    end
    local ok, progress = pcall(loadPresetAsync, preset, function(result)
        for n in pairs(slots) do
            if activeRequests[n] ~= number then return end
        end
        if not readRequest(path) then return end
        local assigned = pcall(function()
            assert(result.root)
            local row = slots[10] and 34 or 33
            if mode ~= "initial" then
                row = 64 + 2 * last
                if not free(row) then row = row + 1 end
                assert(free(row))
            end
            rack:setProgram(result.root, row)
            local program = rack:getProgram(row)
            for _, slot in pairs(slots) do slot:setProgram(program) end
        end)
        if not assigned then return report(path, "failed") end
        if not output then return report(path, "assigned") end

        local copied, same = pcall(function()
            local expected = rack:getSlot(output):getBus():getOutputBus()
            local bus = slots[last]:getBus()
            bus:setOutputBus(expected)
            local actual = bus:getOutputBus()
            return (actual and actual.name) == (expected and expected.name)
        end)
        report(path, copied and same and "routed" or "unrouted")
    end)
    if not ok or not progress then report(path, "failed") end
end

defineParameter{
    name = "ProducerFactoryRequest",
    longName = "Producer Program Request",
    default = 0, min = 0, max = maxRequest, increment = 1,
    onChanged = function() runAsync(receive, ProducerFactoryRequest) end,
    processorCallback = true,
    persistent = false,
}

function onLoadIntoSlot()
    assignAutomation(this, "ProducerFactoryRequest", 1, this.program)
end

function onController(event)
    postEvent(event)
end
