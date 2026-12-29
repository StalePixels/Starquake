-- The harness's probe of play.py. It plays with keys by chance, and logs what the
-- rules got and the state after each pass: C the clock, K the keys, P the state,
-- T the time. replay.c runs the same rules on another computer with them.
--   SQ_MAP, SQ_OUT, SQ_PASSES, SQ_SEED   SQ_60 1: the video at 60 Hz
--   SQ_WORST 1: 12 whole platforms, 6 zappers and 4 carried things in each pass
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem, io_space = cpu.spaces["program"], cpu.spaces["io"]
local at = {}
for l in io.lines(os.getenv("SQ_MAP")) do
    local n, a = l:match("^_([%w_]+)%s+= %$(%x+) ;")
    if n then at[n] = tonumber(a, 16) end
end
local out = assert(io.open(os.getenv("SQ_OUT"), "w"))
local PASSES, seed = tonumber(os.getenv("SQ_PASSES")), tonumber(os.getenv("SQ_SEED"))
local function rd(a) return mem:read_u8(a) end
local function hex(a, n) local t = {}; for i = 0, n - 1 do t[#t + 1] = string.format("%02x", rd(a + i)) end return table.concat(t) end
local function chance(n) seed = (seed * 1103515245 + 12345) % 2147483648; return (seed >> 12) % n end
local keys, hold, passes, stopped, begun = 0, 0, 0, false, false
local frames, still = 0, 0
T = {}
local function finish(why)
    if stopped then return end
    stopped = true
    out:write("END ", why, "\n"); out:close()
end
local function pass()
    if stopped then return end
    begun = true
    still = 0
    passes = passes + 1
    local sum = 0
    for i = 192, 767 do
        local v = rd(at.cell + i)
        sum = (sum * 3 + (v & 64) + (v == 0x64 and 1 or 0)) % 65521
    end
    out:write(string.format("P %s %s %s %s %s %s %s %s %d\n", hex(at.room, 2), hex(at.lives, 1), hex(at.power, 3), hex(at.rnd, 6), hex(at.digit, 6),
        hex(at.blob, 22), hex(at.being + 19, 95), hex(at.voice, 9), sum))
    out:write(string.format("T %.6f\n", m.time:as_double()))
    if os.getenv("SQ_GOD") then for i = 0, 2 do if rd(at.power + i) < 20 then mem:write_u8(at.power + i, 127); out:write("G ", i, "\n") end end end
    if passes >= PASSES then finish(string.format("%d passes, %d frames", passes, frames)) return end
    if os.getenv("SQ_WORST") == "1" then
        for i = 0, 11 do
            local p = at.steps + 4 * i
            mem:write_u8(p, 2 + 2 * i); mem:write_u8(p + 1, 7 + i); mem:write_u8(p + 2, 0); mem:write_u8(p + 3, 9)
        end
        for i = 0, 5 do
            local p = at.zap + 5 * i
            mem:write_u8(p, 3 + 4 * i); mem:write_u8(p + 1, 6); mem:write_u8(p + 2, 9); mem:write_u8(p + 3, 9); mem:write_u8(p + 4, 1)
        end
        mem:write_u8(at.nzaps, 6)
        for i = 1, 4 do mem:write_u8(at.held + 2 * i, 25 + i); mem:write_u8(at.held + 2 * i + 1, 2 + i) end
        mem:write_u8(at.lives, 4)
    end
    if hold > 0 then hold = hold - 1 return end
    hold = chance(chance(3) > 0 and 12 or 90)
    keys = chance(8) > 0 and 1 + chance(2) or 0
    if chance(4) == 0 then keys = keys | 4 elseif chance(3) == 0 then keys = keys | 8 end
    if chance(3) == 0 then keys = keys | 16 end
    if chance(9) == 0 then keys = 8 end
    if chance(9) == 0 then keys = 4 end
end
T.go = emu.add_machine_frame_notifier(function()
    if begun and not stopped then
        frames, still = frames + 1, still + 1
        if still > 200 then finish(string.format("%d passes, then a panel waits for a key", passes)) end
    end
    if T.set or m.time:as_double() < 11 then return end
    T.set = true
    T.pass = mem:install_write_tap(at.passes + 1, at.passes + 1, "pass", function() T.todo = true end)
    T.clock = mem:install_write_tap(at.clock_given + 1, at.clock_given + 1, "clock", function(_, v)
        if not stopped then out:write(string.format("C %d\n", v << 8 | rd(at.clock_given))) end
    end)
    T.keys_out = mem:install_write_tap(at.keys_given, at.keys_given, "keys", function(_, v) if not stopped then out:write("K ", v, "\n") end end)
    T.keys_in = io_space:install_read_tap(0, 0xffff, "row", function(a, v)
        if a & 1 == 1 or not begun or stopped then return end
        v = 0xff
        if a & 0x8000 == 0 and keys & 16 > 0 then v = v & ~4 end
        if a & 0x2000 == 0 then
            if keys & 2 > 0 then v = v & ~2 end
            if keys & 1 > 0 then v = v & ~1 end
        end
        if a & 0x0400 == 0 and keys & 8 > 0 then v = v & ~1 end
        if a & 0x0200 == 0 and keys & 4 > 0 then v = v & ~1 end
        return v
    end)
    -- The state is whole when the pass counter changes: read it at the next write.
    T.sprites = mem:install_write_tap(at.passes, at.passes, "pass low", function() pass() end)
end)
if os.getenv("SQ_60") == "1" then
    local n = 0
    T.sixty = emu.add_machine_frame_notifier(function()
        n = n + 1
        if n == 370 then
            io_space:write_u8(0x243b, 5)
            io_space:write_u8(0x253b, io_space:read_u8(0x253b) | 4)
        end
    end)
end
