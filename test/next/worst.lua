-- A probe for pinesy-harness, with costs.lua: the busiest scene that the rules allow, held still. All eight cars are near,
-- on both sides, with a sign, the start line and a car in the mirrors. From frame MANSELL_FROM - 60 on.
local pinesy = ...
loadfile(os.getenv("MANSELL_TESTS") .. "/costs.lua")(pinesy)
local mem = manager.machine.devices[":maincpu"].spaces["program"]
local FROM = tonumber(os.getenv("MANSELL_FROM") or "100") - 60
-- car_t is 27 bytes: ahead, view, lane, ... src/rules/rules.h.
local SIZE = tonumber(os.getenv("MANSELL_CAR") or "27")
worst_sub = emu.add_machine_frame_notifier(function()
    if flow_n < FROM then return end
    local a = address.cars
    for i = 0, 7 do
        mem:write_u8(a + SIZE * i, 5 + 2 * i)
        mem:write_u8(a + SIZE * i + 1, 0)
        mem:write_u8(a + SIZE * i + 3, (i % 2 == 0) and 4 or 252)
    end
    mem:write_u8(address.race + tonumber(os.getenv("MANSELL_SEEN")), 255)
end)
