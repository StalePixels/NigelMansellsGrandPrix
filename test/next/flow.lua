-- A probe for pinesy-harness. It counts frames from the moment when the title is there, presses keys, writes variables and
-- takes pictures.
--   MANSELL_KEYS   "FRAME,KEY,FRAMES;..."     KEY is a letter, a digit, SPACE, ENTER, CAPS or SYM
--   MANSELL_SHOTS  "FRAME ..."
--   MANSELL_POKES  "FRAME,NAME,OFFSET,VALUE;..."   from FRAME on in each frame when FRAME has a + after it
--   MANSELL_SHOW   "NAME,OFFSET ..."  bytes that are printed each 25 frames
local pinesy = ...
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem = cpu.spaces["program"]
address = {}
for l in io.lines(os.getenv("MANSELL_MAP")) do
    local n, a = l:match("^(_[%w_]+)%s*= %$(%x+)")
    if n then address[n:sub(2)] = tonumber(a, 16) & 0xFFFF end
end
local L = { [0] = "CAPS Z X C V", "A S D F G", "Q W E R T", "1 2 3 4 5", "0 9 8 7 6", "P O I U Y", "ENTER L K J H", "SPACE SYM M N B" }
local row = {}
for i = 0, 7 do local b = 1 for k in L[i]:gmatch("%S+") do row[k] = { "LINE" .. i, b } b = b * 2 end end
local function key(name, down)
    local r = assert(row[name], name)
    for tag, port in pairs(m.ioport.ports) do
        if tag:match(r[1] .. "$") then
            for _, f in pairs(port.fields) do if f.mask == r[2] then if down then f:set_value(1) else f:clear_value() end end end
        end
    end
end
local keys, shots, pokes, show = {}, {}, {}, {}
for f, k, d in (os.getenv("MANSELL_KEYS") or ""):gmatch("(%d+),(%w+),(%d+)") do keys[#keys + 1] = { tonumber(f), k, tonumber(d) } end
for f in (os.getenv("MANSELL_SHOTS") or ""):gmatch("%d+") do shots[tonumber(f)] = true end
for f, p, n, o, v in (os.getenv("MANSELL_POKES") or ""):gmatch("(%d+)(%+?),([%w_]+),(%d+),(%d+)") do
    pokes[#pokes + 1] = { tonumber(f), p == "+", assert(address[n], n) + tonumber(o), tonumber(v) }
end
for n, o in (os.getenv("MANSELL_SHOW") or ""):gmatch("([%w_]+),(%d+)") do show[#show + 1] = { n .. "+" .. o, assert(address[n], n) + tonumber(o) } end
flow_n = 0
local flips, last = 0, 0
flow_sub = emu.add_machine_frame_notifier(function()
    -- The interrupt of the game counts only after the start-up.
    if flow_n == 0 and (cpu.state["SP"].value < 0xBC00 or cpu.state["IM"].value ~= 2) then return end
    flow_n = flow_n + 1
    local n = flow_n
    if n == 1 then print(string.format("flow: starts at %.2f", m.time:as_double())) end
    for _, k in ipairs(keys) do
        if n == k[1] then key(k[2], true) elseif n == k[1] + k[3] then key(k[2], false) end
    end
    for _, p in ipairs(pokes) do if n == p[1] or (p[2] and n > p[1]) then mem:write_u8(p[3], p[4]) end end
    if shots[n] then m.video:snapshot() end
    local s = mem:read_u8(address.shown)
    if s ~= last then flips = flips + 1 last = s end
    if n % 25 == 0 then
        local t = {}
        for _, v in ipairs(show) do t[#t + 1] = string.format("%s=%d", v[1], mem:read_u8(v[2])) end
        print(string.format("flow: %d pc %04x sp %04x flips %d %s", n, cpu.state["PC"].value, cpu.state["SP"].value, flips, table.concat(t, " ")))
        flips = 0
    end
end)
