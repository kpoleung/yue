-- Yue push-to-talk. Hold Left Alt alone, speak, let go.
-- Left Alt stays a modifier: Alt+Tab and every other chord keep working.
-- Right Alt stays on Superwhisper.
--
-- Listeners survive a config reload, so this state is one shared global.

pcall(function() hl.unbind("SUPER + H") end)

local KEY_LEFTALT = 64 -- evdev KEY_LEFTALT 56 + 8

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
    if key_state == 1 then
      if keycode == KEY_LEFTALT then
        if not alt.down_at then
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
    elseif keycode == KEY_LEFTALT then
      local down_at = alt.down_at
      local other = alt.other
      local started = alt.started
      alt.down_at = nil
      alt.other = false
      alt.started = false
      if down_at and started and not other then
        hl.exec_cmd("yue release")
      end
    else
      alt.down[keycode] = nil
    end
  end)
end)
