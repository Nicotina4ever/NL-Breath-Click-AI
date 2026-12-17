-- SPDX-License-Identifier: MPL-2.0
-- @description NL Breath Click Studio - respiri e click (motore locale)
-- @version 1.0.7
-- @author Nicola Lanci Voice Over
-- Load this action from the checkout. No deployment, plugin or global setting changes.
local here=debug.getinfo(1,'S').source:sub(2):match('^(.*)[/\\]')
local engine=here..'/../build/bin/Release/bc_studio_cli.exe'
if not reaper.file_exists(engine) then
    reaper.ShowMessageBox('Motore locale non trovato:\n'..engine,'NL Breath Click Studio',0)
    return
end
local previous=_G.BCS_PANEL_NO_RUN
_G.BCS_PANEL_NO_RUN=true
local ok,UI=pcall(dofile,here..'/BreathClickStudio.lua')
_G.BCS_PANEL_NO_RUN=previous
if not ok then reaper.ShowMessageBox(tostring(UI),'NL Breath Click Studio',0);return end
-- Pin this panel to the current engine, even if an older installed engine was
-- configured. This override belongs only to this action, never to REAPER.ini.
UI.bridge.engine=function() return engine end
UI.open('NL Breath Click Studio - respiri e click')
-- UI.open loads prior panel preferences synchronously, before its first frame.
-- Enable the requested combined analysis without overwriting saved preferences.
UI.bridge.settings.detect_breath=true
UI.bridge.settings.detect_clicks=true
UI.bridge.settings.detector='fusion'
UI.bridge.settings.reduction_db=-12
return UI
