-- A7800 autoboot script for tools/reference/a7800.py: after each frame in
-- A7800_FRAMES (comma-separated), a snapshot NNNNN.png and NNNNN.ram (the 4 KB
-- at $1800-$27FF, as atari7800_headless's A78_RAM logs ours) in the snapshot
-- directory; exits after the last. No input.
-- frame_number() is one behind the frames completed.
if not a7800_registered then
  a7800_registered = true
  local snaps, last = {}, 0
  for f in os.getenv("A7800_FRAMES"):gmatch("%d+") do
    snaps[tonumber(f)] = true
    if tonumber(f) > last then last = tonumber(f) end
  end
  -- A7800 5.2 has MAME's older Lua API, where machine and options are functions
  local machine = type(manager.machine) == "function" and manager:machine() or manager.machine
  local options = type(manager.options) == "function" and manager:options() or manager.options
  emu.register_frame_done(function()
    local screen = machine.screens[":screen"]
    local c = screen:frame_number() + 1
    if snaps[c] then
      screen:snapshot(string.format("%05d.png", c))
      local space = machine.devices[":maincpu"].spaces["program"]
      local bytes = {}
      for i = 0x1800, 0x27ff do bytes[#bytes + 1] = string.char(space:read_u8(i)) end
      local dir = options.entries["snapshot_directory"]:value()
      local file = io.open(string.format("%s/%05d.ram", dir, c), "wb")
      if file then file:write(table.concat(bytes)) file:close() end
    end
    if c >= last then machine:exit() end
  end)
end
