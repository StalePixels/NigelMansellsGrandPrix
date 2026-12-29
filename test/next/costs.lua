-- A probe for pinesy-harness, with flow.lua: the time of the parts of a picture, in lines of the display.
-- MANSELL_FROM and MANSELL_TO are frames of flow.lua. It prints a table at the end of them.
local pinesy = ...
loadfile(os.getenv("MANSELL_TESTS") .. "/flow.lua")(pinesy)
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem = cpu.spaces["program"]
local FROM, TO = tonumber(os.getenv("MANSELL_FROM") or "100"), tonumber(os.getenv("MANSELL_TO") or "600")
local marks = "rules_frame rules_part view_pass panel_draw view_draw view_show frame_wait"
local banks = " horizon_draw road_draw mirrors_draw dash_draw things_make things_send"
local sums, most, count, what, from = {}, {}, {}, nil, nil
local flips, last, frames, gaps = 0, nil, 0, {}
local far
costs_taps = {}
costs_sub = emu.add_machine_frame_notifier(function()
    if #costs_taps == 0 and flow_n > 0 then
        for n in (marks .. banks):gmatch("%S+") do
            local a = assert(address[n], n)
            costs_taps[#costs_taps + 1] = mem:install_read_tap(a, a, n, function()
                if cpu.state["PC"].value ~= a then return end
                local t = m.time:as_double() * 50 * 312
                if what and flow_n >= FROM and flow_n < TO then
                    sums[what] = (sums[what] or 0) + t - from
                    count[what] = (count[what] or 0) + 1
                    most[what] = math.max(most[what] or 0, t - from)
                end
                what, from = n, t
            end)
        end
    end
    if flow_n >= FROM and flow_n < TO then
        frames = frames + 1
        local s = mem:read_u8(address.shown)
        if s ~= last then flips = flips + 1 end
        last = s
    elseif flow_n == TO then
        for k, v in pairs(sums) do print(string.format("cost: %-14s calls %4d mean %6.1f most %6.1f lines, until the next one", k, count[k], v / count[k], most[k])) end
        print(string.format("cost: %d pictures in %d frames", flips, frames))
    end
end)
