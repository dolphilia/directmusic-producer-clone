local maxRequest = 1048575
local activeRequest

local function report(path, status)
    savePreset(path .. status .. ".vstpreset", this.program)
end

local function receive(number)
    local base = getUserSubPresetPath():match("^(.-/Steinberg/)")
    if not base then return end
    local path = base .. "DirectMusic Producer/Requests/" .. string.format("%.0f/", number)
    local file = io.open(path .. "load.txt", "r")
    if not file then return end
    local _, uri = file:read("*l", "*l")
    file:close()
    if not uri or uri:sub(1, 11) ~= "vstsound://" then return report(path, "failed") end

    activeRequest = number
    local ok, progress = pcall(loadPresetAsync, uri, function(result)
        if activeRequest ~= number then return end
        local request = io.open(path .. "load.txt", "r")
        if not request then return end
        request:close()
        local saved = pcall(function()
            savePreset(path .. "export.vstpreset", assert(result.root), "HS", "program")
        end)
        report(path, saved and "assigned" or "failed")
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
