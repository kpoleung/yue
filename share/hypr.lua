-- Yue push-to-talk. Hold Left Alt alone, speak, let go.
-- Left Alt stays a modifier: Alt+Tab and every other chord keep working.
-- Right Alt stays on Superwhisper.
--
-- Listeners survive a config reload, so this state is one shared global.

pcall(function() hl.unbind("SUPER + H") end)

-- The dashboard writes this file. Default is Left Alt (evdev 56 + 8).
-- Right Alt, Shift, and Super are refused here as well as in the app.
local function yue_hotkey()
  local home = os.getenv("HOME") or ""
  local f = io.open(home .. "/.config/yue/hotkey", "r")
  if not f then return 64 end
  local n = tonumber(f:read("*n"))
  f:close()
  if type(n) ~= "number" then return 64 end
  n = math.floor(n)
  local ok = n == 64 or n == 37 or n == 105 or n == 66 or (n >= 67 and n <= 76) or n == 95 or n == 96
  if not ok then return 64 end
  return n
end

local alt = rawget(_G, "__yue_alt_state")
if not alt then
  alt = { down_at = nil, other = false, started = false, down = {}, dir_ready = false }
  rawset(_G, "__yue_alt_state", alt)
end

local yue_state = (os.getenv("XDG_STATE_HOME") or ((os.getenv("HOME") or "") .. "/.local/state")) .. "/yue"

local function yue_hold(on)
  local path = yue_state .. "/hold"
  if on then
    if not alt.dir_ready then
      os.execute("mkdir -p " .. string.format("%q", yue_state))
      alt.dir_ready = true
    end
    local file = io.open(path, "w")
    if file then
      file:write("1\n")
      file:close()
    end
  else
    os.remove(path)
  end
end

pcall(function()
  hl.on("input.keyboard.key", function(keycode, _, key_state)
    local hotkey = alt.key or yue_hotkey()
    if key_state == 1 then
      if keycode == hotkey then
        if not alt.down_at then
          alt.key = hotkey
          alt.down_at = true
          alt.other = next(alt.down) ~= nil
          alt.started = false
          if not alt.other then
            alt.started = true
            yue_hold(true)
            hl.exec_cmd("yue press --armed")
          end
        end
      else
        alt.down[keycode] = true
        if alt.down_at and not alt.other then
          alt.other = true
          if alt.started then
            alt.started = false
            yue_hold(false)
            hl.exec_cmd("yue cancel")
          end
        end
      end
    elseif keycode == hotkey then
      local down_at = alt.down_at
      local other = alt.other
      local started = alt.started
      alt.down_at = nil
      alt.other = false
      alt.started = false
      alt.key = nil
      if down_at and started and not other then
        hl.exec_cmd("yue release")
      end
    else
      alt.down[keycode] = nil
    end
  end)
end)
