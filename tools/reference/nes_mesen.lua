-- Mesen2 test-runner script for tools/reference/nes_mesen.py: after each frame
-- in NES_FRAMES (comma-separated), NNNNN.ram (the 2 KB of CPU RAM, as
-- nes_headless's NES_RAM logs ours) and NNNNN.png in NES_OUT; stops after the
-- last. No input. Needs "AllowIoOsAccess" in Mesen's settings.json.
local snaps, last, n = {}, 0, 0
for f in os.getenv("NES_FRAMES"):gmatch("%d+") do
  snaps[tonumber(f)] = true
  if tonumber(f) > last then last = tonumber(f) end
end
local out = os.getenv("NES_OUT")
emu.addEventCallback(function()
  n = n + 1
  if snaps[n] then
    local bytes = {}
    for i = 0, 0x7ff do bytes[i + 1] = string.char(emu.read(i, emu.memType.nesInternalRam)) end
    local f = io.open(string.format("%s/%05d.ram", out, n), "wb")
    f:write(table.concat(bytes))
    f:close()
    f = io.open(string.format("%s/%05d.png", out, n), "wb")
    f:write(emu.takeScreenshot())
    f:close()
  end
  if n >= last then emu.stop(0) end
end, emu.eventType.endFrame)
