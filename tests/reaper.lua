-- Run by REAPER in tests/reaper.sh: puts Bedre on a track, then writes down every item that lands on it, and plays the first one to a file.
local dir = os.getenv("BEDRE_DIR")
local function log(s) local f = io.open(dir .. "/log.txt", "a"); f:write(s .. "\n"); f:close() end
reaper.InsertTrackAtIndex(0, false); local t = reaper.GetTrack(0, 0); reaper.SetOnlyTrackSelected(t)
if reaper.TrackFX_AddByName(t, "VST3i:Bedre", false, -1) < 0 then log("FAIL Bedre was not found"); return end
local _, name = reaper.TrackFX_GetFXName(t, 0, ""); log("REAPER " .. reaper.GetAppVersion() .. " loaded " .. name)
reaper.TrackFX_Show(t, 0, 3); log("ready")
local seen = 0
local function watch()
  while seen < reaper.CountMediaItems(0) do
    local item = reaper.GetMediaItem(0, seen); local take = reaper.GetActiveTake(item); local what, notes, _ = "audio", 0; seen = seen + 1
    if reaper.TakeIsMIDI(take) then what = "midi"; _, notes = reaper.MIDI_CountEvts(take) end
    log(string.format("dropped %s, %d notes, %.2f seconds, %s", what, notes, reaper.GetMediaItemInfo_Value(item, "D_LENGTH"), reaper.GetTakeName(take)))
    if seen == 1 then
      reaper.GetSetProjectInfo(0, "RENDER_SETTINGS", 0, true); reaper.GetSetProjectInfo(0, "RENDER_BOUNDSFLAG", 1, true)
      reaper.GetSetProjectInfo_String(0, "RENDER_FILE", dir, true); reaper.GetSetProjectInfo_String(0, "RENDER_PATTERN", "played", true)
      reaper.GetSetProjectInfo_String(0, "RENDER_FORMAT", "ZXZhdyAAAQ==", true); reaper.Main_OnCommand(42230, 0); log("rendered") -- 32-bit float wav
    end
  end
  reaper.defer(watch)
end
watch()
