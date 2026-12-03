-- MAME autoboot script for tools/reference/a5200_mame.py: player 1's input from the
-- script A5200_SCRIPT (the format atari5200_headless --script reads), and a
-- snapshot NNNNN.png (in the snapshot directory) after each "snap" frame;
-- exits after the last.
--   mame a5200 -rompath BIOS -cart GAME.a52 -snapshot_directory DIR
--        -autoboot_script a5200_mame.lua -video none -sound none -nothrottle
-- Inputs are set when a frame is done, for the next one: frame index c
-- (0 the first) gets the script's line when c is in [FRAME, FRAME+LENGTH).
-- frame_number() is one behind the frames completed.
if not a5200_registered then
  a5200_registered = true
  local KEYS = {start = {":keypad.3", "Start"}, pause = {":keypad.2", "Pause"}, reset = {":keypad.1", "Reset"},
                star = {":keypad.0", "[*]"}, hash = {":keypad.0", "[#]"}, ["0"] = {":keypad.0", "[0]"},
                ["1"] = {":keypad.3", "[1]"}, ["2"] = {":keypad.3", "[2]"}, ["3"] = {":keypad.3", "[3]"},
                ["4"] = {":keypad.2", "[4]"}, ["5"] = {":keypad.2", "[5]"}, ["6"] = {":keypad.2", "[6]"},
                ["7"] = {":keypad.1", "[7]"}, ["8"] = {":keypad.1", "[8]"}, ["9"] = {":keypad.1", "[9]"},
                fire1 = {":djoy_b", "P1 Button 1"}, fire2 = {":djoy_b", "P1 Button 2"}}
  local lines, snaps, last = {}, {}, 0
  for line in io.lines(os.getenv("A5200_SCRIPT")) do
    line = line:gsub("#.*", "")
    local words = {}
    for w in line:gmatch("%S+") do words[#words + 1] = w end
    if words[1] == "snap" then
      for i = 2, #words do
        local f = tonumber(words[i])
        snaps[f] = true
        if f > last then last = f end
      end
    elseif #words >= 3 then
      lines[#lines + 1] = {at = tonumber(words[1]), length = tonumber(words[2]), input = words[3], value = tonumber(words[4])}
    end
  end
  local ports = manager.machine.ioport.ports
  local function field(tag, name) return ports[tag].fields[name] end
  local x, y = field(":analog_0", "AD Stick X"), field(":analog_1", "AD Stick Y")
  local function set_inputs(c)
    local held = {}
    local sx, sy = 114, 114
    for _, l in ipairs(lines) do
      if c >= l.at and c < l.at + l.length then
        if l.input == "x" then sx = l.value
        elseif l.input == "y" then sy = l.value
        else held[l.input] = true end
      end
    end
    for name, where in pairs(KEYS) do field(where[1], where[2]):set_value(held[name] and 1 or 0) end
    x:set_value(sx)
    y:set_value(sy)
  end
  -- a script with no input lines leaves MAME's ports alone (setting them can count as input to the BIOS)
  if #lines == 0 then set_inputs = function() end end
  set_inputs(0)
  emu.register_frame_done(function()
    local c = manager.machine.screens[":screen"]:frame_number() + 1
    if snaps[c] then
      manager.machine.screens[":screen"]:snapshot(string.format("%05d.png", c))
      -- the 16 KB of RAM beside it, as atari5200_headless --snaps writes ours
      local space = manager.machine.devices[":maincpu"].spaces["program"]
      local bytes = {}
      for i = 0, 0x3fff do bytes[i + 1] = string.char(space:read_u8(i)) end
      local dir = manager.options.entries["snapshot_directory"]:value()
      local file = io.open(string.format("%s/%05d.ram", dir, c), "wb")
      if file then file:write(table.concat(bytes)) file:close() end
    end
    if c >= last then manager.machine:exit() return end
    set_inputs(c)
  end)
end
