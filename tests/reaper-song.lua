-- Run by REAPER in tests/reaper-song.sh.
local dir, what = os.getenv("BEDRE_DIR"), os.getenv("BEDRE_DO")
local function log(s) local f = io.open(dir .. "/" .. what .. ".txt", "a"); f:write(s .. "\n"); f:close() end
local function later(n, f) local function go() n = n - 1; if n > 0 then reaper.defer(go) else f() end end; go() end
local function values(t) local v = {}; for i = 0, reaper.TrackFX_GetNumParams(t, 0) - 1 do v[#v + 1] = string.format("%.4f", reaper.TrackFX_GetParamNormalized(t, 0, i)) end; return v end
if what == "save" then
  reaper.InsertTrackAtIndex(0, false); local t = reaper.GetTrack(0, 0)
  if reaper.TrackFX_AddByName(t, "VST3i:Bedre", false, -1) < 0 then log("FAIL Bedre was not found"); return end
  math.randomseed(7); for i = 0, 200 do local _, n = reaper.TrackFX_GetParamName(t, 0, i, ""); if n:find("MIDI CC") then break end; reaper.TrackFX_SetParamNormalized(t, 0, i, math.random()) end -- not REAPER's own bypass, wet and delta
  later(30, function()
    local _, name = reaper.TrackFX_GetFXName(t, 0, ""); log("saved with " .. name)
    reaper.Main_SaveProjectEx(0, dir .. "/song.rpp", 0); reaper.Main_openProject("noprompt:" .. dir .. "/song.rpp")
    later(30, function() -- what this version itself reads back
      local f = io.open(dir .. "/values.txt", "w"); f:write(table.concat(values(reaper.GetTrack(0, 0)), "\n")); f:close(); log("ok")
    end)
  end)
else
  reaper.Main_openProject("noprompt:" .. dir .. "/song.rpp")
  later(30, function()
    local t = reaper.GetTrack(0, 0); if not t or reaper.TrackFX_GetCount(t) ~= 1 then log("FAIL no plugin in the song"); return end
    local _, name = reaper.TrackFX_GetFXName(t, 0, ""); local _, id = reaper.TrackFX_GetNamedConfigParm(t, 0, "fx_ident"); log("opened with " .. name .. ", " .. id)
    local v, i, wrong = values(t), 0, 0; for x in io.lines(dir .. "/values.txt") do i = i + 1; if not v[i] or math.abs(v[i] - x) > .002 then wrong = wrong + 1 end end
    log(i .. " settings, " .. wrong .. " different"); log((i == #v and i > 20 and wrong == 0) and "ok" or "FAIL")
  end)
end
