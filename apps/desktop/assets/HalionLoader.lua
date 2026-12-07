local maxRequest = 1048575
local activeRequests = {}

local function folder(number)
    local base = getUserSubPresetPath()
    local _, finish = base:find("/Steinberg/", 1, true)
    if finish then
        return base:sub(1, finish) .. "DirectMusic Producer/Requests/" ..
            string.format("%d/", math.floor(number + 0.5))
    end
end

local function report(path, outcome)
    savePreset(path .. outcome .. ".vstpreset", this.program)
end

local function receive(number)
    if number < 1 or number > maxRequest then return end
    local path = folder(number)
    if not path then return end
    local request = io.open(path .. "load.txt", "r")
    if not request then return end
    local channels = request:read("*l")
    local preset = request:read("*l")
    local mode = request:read("*l")
    request:close()
    if not channels or not channels:match("^%d[%d,]*$") or not preset
        or (preset ~= "local" and preset:sub(1, 11) ~= "vstsound://") then
        report(path, "failed")
        return
    end

    local instance = this.program.instance
    local slots = {}
    local count, last = 0, 0
    for field in channels:gmatch("%d+") do
        local channel = tonumber(field)
        if channel < 1 or channel > 32 or channel == 17 or slots[channel] then
            report(path, "failed")
            return
        end
        slots[channel] = instance:getSlot(channel)
        if not slots[channel] then
            report(path, "failed")
            return
        end
        count, last = count + 1, channel
    end
    if count ~= 1 and mode ~= "initial" then
        report(path, "failed")
        return
    end
    if preset == "local" then preset = path .. "program.vstpreset" end
    for channel in pairs(slots) do activeRequests[channel] = number end
    local ok, progress = pcall(loadPresetAsync, preset, function(result)
        for channel in pairs(slots) do
            if activeRequests[channel] ~= number then return end
        end
        local current = io.open(path .. "load.txt", "r")
        if not current then return end
        current:close()
        local assigned, reason = pcall(function()
            if not result.root then error("Preset not found") end
            -- The startup sounds and the part-specific rows stay separate.
            local row = slots[10] and 34 or 33
            if mode ~= "initial" then
                row = 64 + 2 * last
                local function available(index)
                    local program = instance:getProgram(index)
                    return not program or #program.assignedSlots == 0
                end
                if not available(row) then row = row + 1 end
                if not available(row) then error("Both Program Table rows are in use") end
            end
            instance:setProgram(result.root, row)
            local program = instance:getProgram(row)
            for _, slot in pairs(slots) do slot:setProgram(program) end
        end)
        if not assigned then print(reason) end
        report(path, assigned and "assigned" or "failed")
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
