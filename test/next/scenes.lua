-- The harness's probe of scenes.py: goes through the scenes of the game, and saves a
-- picture of each. It moves BLOB by writing the state, and presses keys.
--   SQ_MAP, SQ_OUT   SQ_TOUR: which tour
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem, io_space = cpu.spaces["program"], cpu.spaces["io"]
local at = {}
for l in io.lines(os.getenv("SQ_MAP")) do
    local n, a = l:match("^_([%w_]+)%s+= %$(%x+) ;")
    if n then at[n] = tonumber(a, 16) end
end
local out = assert(io.open(os.getenv("SQ_OUT"), "w"))
local function rd(a) return mem:read_u8(a) end
local function wr(a, v) mem:write_u8(a, v & 255) end
local function rd2(a) return rd(a) | rd(a + 1) << 8 end
local ROWS = { "\1ZXCV", "ASDFG", "QWERT", "12345", "09876", "POIUY", "\2LKJH", " \3MNB" }
local down = ""
T = {}
T.keys = io_space:install_read_tap(0, 0xffff, "row", function(a, v)
    if a & 1 == 1 or down == "" then return end
    v = 0xff
    for r = 1, 8 do
        if (a >> 8) & (1 << (r - 1)) == 0 then
            for k = 1, 5 do if down:find(ROWS[r]:sub(k, k), 1, true) then v = v & ~(1 << (k - 1)) end end
        end
    end
    return v
end)
local function wait(n) for _ = 1, n do coroutine.yield() end end
local function passes(n) local p, k = rd2(at.passes), 0; while (rd2(at.passes) - p) & 0xffff < n do coroutine.yield(); k = k + 1; if k > 3000 then error("no pass") end end end
local function press(k, n) down = k; wait(n or 8); down = ""; wait(8) end
local function note(...) out:write(string.format(...), "\n"); out:flush() end
local function snap(name) wait(2); m.video:snapshot(); note("snap %s pc %04x room %d", name, cpu.state["PC"].value, rd2(at.room)) end
local function held(n, id, colour) wr(at.held + 2 * n, id); wr(at.held + 2 * n + 1, colour) end
local function strong() for i = 0, 2 do wr(at.power + i, 127) end; wr(at.lives, 4) end

-- Into a room from its left side.
local function go(room, last)
    strong()
    wr(at.room, (room - 1)); wr(at.room + 1, (room - 1) >> 8)
    wr(at.blob, 0xF0); wr(at.blob + 1, 0x7F); wr(at.blob + 5, 2)
    down = "P"
    local k = 0
    while rd2(at.room) ~= room do coroutine.yield(); k = k + 1; if k > 200 then error("room") end end
    down = ""
    if not last then passes(3) end
end
-- BLOB at the first object of a type, with keys down, until the passes stop.
local function use(type, keys)
    for i = 0, rd(at.nobjects) - 1 do
        local o = at.object + 3 * i
        if rd(o + 2) == type then
            local p = rd2(at.passes)
            for _ = 1, 60 do
                wr(at.blob, rd(o)); wr(at.blob + 1, rd(o + 1)); wr(at.blob + 5, 0)
                down = keys
                coroutine.yield()
            end
            down = ""
            return true
        end
    end
    note("no object %d in room %d", type, rd2(at.room))
end

local tours = {
    front = function()
        wait(60); snap("menu")
        press("6"); wait(30); snap("keys")
        for k in ("ZXKMN "):gmatch(".") do press(k, 10); wait(12) end
        wait(20); snap("keys_done"); wait(60)
        press("4"); wait(20); press("0"); wait(30); snap("report")
        press("M"); passes(60); snap("start")
        for i = 0, 5 do wr(at.digit + i, i + 1) end
        wr(at.digit, 3)
        down = "ASDFG"; wait(20); down = ""; wait(30); snap("over")
        press("M"); wait(20); snap("name")
        press("S"); press("P"); press("O"); wait(30); snap("best")
        press("M"); wait(60); snap("menu_again")
    end,
    rooms = function()
        press("0"); wait(20); press("M"); passes(30)
        for _, r in ipairs { 40, 117, 189, 263, 338, 420, 477, 500 } do go(r); passes(60); snap("room" .. r) end
    end,
    doors = function()
        press("0"); wait(20); press("M"); passes(30)
        go(tonumber(os.getenv("SQ_DOOR"))); held(1, 15, 5); held(2, 3, 2); held(3, 16, 6)
        use(0, "O"); wait(60); snap("door"); wait(220); snap("door_open"); passes(20); snap("after_door")
        go(tonumber(os.getenv("SQ_DOOR"))); held(1, 28, 5); held(3, 30, 6)
        use(0, "O"); wait(340); snap("door_shut"); passes(5)
        go(tonumber(os.getenv("SQ_PORT")))
        use(13, "P"); wait(40); snap("port")
        for k in (os.getenv("SQ_NAME")):gmatch(".") do press(k, 10); wait(10) end
        snap("port_go"); passes(20); snap("port_there")
        held(1, 15, 5); held(2, 27, 3)
        go(tonumber(os.getenv("SQ_GIFT")))
        if rd(at.gift) ~= 0 then wr(at.gift, 25); use(1, "Q"); wait(320); snap("pyramid"); press("2", 12); wait(20); snap("pyramid_pick"); passes(10); snap("after_pyramid")
        else note("no gift") end
    end,
    core = function()
        press("0"); wait(20); press("M"); passes(30)
        for i = 0, 3 do held(i + 1, rd(at.core + i) & 127, 3 + i) end
        go(199); wait(30); snap("core"); wait(400); snap("core_guard")
        for i = 0, 8 do wr(at.core + i, i) end
        wr(at.core + 4, 0x80 + 4); wr(at.missing, 1); wr(at.guardians, 4)
        passes(30); snap("core_later")
        held(1, 4, 5); go(199, true); wait(100); snap("won"); wait(330); snap("won_page"); press("M"); wait(60); snap("over")
    end,
    -- Scenes for pictures of the game: BLOB on the pad with a shot, on the altar, and with things.
    shots = function()
        press("0"); wait(20); press("M"); passes(30)
        held(1, 4, 5); held(2, 10, 6); held(3, 16, 3)
        for i = 0, 5 do wr(at.digit + i, ({ 0, 1, 7, 4, 5, 0 })[i + 1]) end
        local function walk() wr(at.blob + 5, 0); wr(at.being + 4 * 19 + 1, 0) end      -- off the pad, and no pad there
        local function used() wr(at.power, 104); wr(at.power + 1, 76); wr(at.power + 2, 58) end
        go(189); used(); wr(at.blob, 0x70); wr(at.blob + 1, 0x77); down = "P"; passes(44); down = "PM"; passes(6); snap("shot1"); passes(10); snap("shot2")
        go(477); used(); walk(); wr(at.blob, 0x42); wr(at.blob + 1, 0x57); wr(at.blob + 13, 1); passes(70); down = "M"; passes(5); snap("altar1"); down = "P"; passes(4); down = "PM"; passes(4); snap("altar2")
        go(420); used(); wr(at.blob, 0x58); wr(at.blob + 1, 0x6F); passes(70); down = "P"; passes(3); down = "PM"; passes(8); snap("lift1")
        go(117); used(); walk(); wr(at.blob, 0x50); wr(at.blob + 1, 0x27); passes(60); down = "P"; passes(12); down = "PM"; passes(8); snap("cave")
        go(500); used(); walk(); wr(at.blob, 0x30); wr(at.blob + 1, 0x27); passes(60); down = "P"; passes(12); down = "PM"; passes(8); snap("roots")
    end,
    dead = function()
        press("0"); wait(20); press("M"); passes(30); go(263); passes(100)
        wr(at.power, 0); passes(20); snap("tired"); passes(50); snap("burst"); passes(80); snap("again")
        wr(at.lives, 0); wr(at.power, 0); wait(700); snap("over")
    end,
}
local tour = coroutine.create(function() tours[os.getenv("SQ_TOUR")](); note("END") end)
local begun
T.go = emu.add_machine_frame_notifier(function()
    if m.time:as_double() < 14.5 then return end
    begun = true
    if coroutine.status(tour) == "dead" then return end
    local ok, e = coroutine.resume(tour)
    if not ok then note("STOPPED %s", e) end
end)
