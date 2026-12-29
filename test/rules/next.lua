-- A probe for pinesy-harness, with flow.lua: the state of the rules before each call of them, to MANSELL_LOG. It also drives.
-- A record: the call (S setup, F frame, P part), the part, the random state, then race, cars, edge and mirror_edge.
local pinesy = ...
loadfile(os.getenv("MANSELL_TESTS") .. "/flow.lua")(pinesy)
local cpu = manager.machine.devices[":maincpu"]
local mem = cpu.spaces["program"]
local where = {}
for l in io.lines(os.getenv("MANSELL_MAP")) do
    local n, a = l:match("^([%w_]+)%s*= %$(%x+)")
    if n then where[n] = tonumber(a, 16) end
end
local O = {}
for n, v in os.getenv("MANSELL_OFFSETS"):gmatch("(%w+)=(%d+)") do O[n] = tonumber(v) end
local race, cars, edge, mirror = where._race & 0xFFFF, where._cars & 0xFFFF, where._edge & 0xFFFF, where._mirror_edge & 0xFFFF
local noise, part = where.main_c__noise & 0xFFFF, where._pass_part & 0xFFFF
local out = assert(io.open(os.getenv("MANSELL_LOG"), "wb"))
local STYLE = os.getenv("MANSELL_DRIVE") or ""
local function r(n) return mem:read_u8(race + O[n]) end
local function s8(v) return v > 127 and v - 256 or v end
local function drive()
    if STYLE == "" or r("mode") == 0x80 then return end
    local v, side = 0, s8(r("side"))
    if r("lights") ~= 0 and r("dead") == 0 then
        v = 4
        if r("gear") < 6 and r("wait") == 1 and r("revs") > (r("gear") == 0 and 40 or 92) then v = 20 end
        if r("bends") ~= 0 and r("speed") > 150 then v = 0 end
        if (r("lane") > 0 or side > 20) and r("steer") > 3 then v = v | 1 end
        if side < -20 and r("steer") < 13 then v = v | 2 end
    end
    mem:write_u8(race + O.input, v)
end
local last = ""
next_taps, next_sub = {}, emu.add_machine_frame_notifier(function()
    if #next_taps > 0 or flow_n == 0 then return end
    for name, kind in pairs({ _race_setup = "S", _race_frame = "F", _race_part = "P" }) do
        local a = where[name] & 0xFFFF
        local code = pinesy.ram_read(0x40000 + 32 * 0x2000 + (a & 0x3FFF), 6)
        next_taps[#next_taps + 1] = mem:install_read_tap(a, a, name, function()
            if cpu.state["PC"].value ~= a or mem:read_range(a, a + 5, 8) ~= code then return end
            if kind == "F" then drive() end
            local v = table.concat({ kind, string.char(mem:read_u8(part)), mem:read_range(noise, noise + 1, 8), mem:read_range(race, race + O.size - 1, 8),
                mem:read_range(cars, cars + 167, 8), mem:read_range(edge, edge + 59, 8), mem:read_range(mirror, mirror + 13, 8) })
            -- A tap can report one call more than once.
            if v ~= last then out:write(v) last = v end
        end)
    end
end)
