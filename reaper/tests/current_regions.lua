-- SPDX-License-Identifier: MPL-2.0
-- Real native marker edits without notifying the adapter. Runs on a real audio
-- COPY (BCS_TEST_AUDIO): the engine detects the actual breaths/clicks present,
-- and the test adapts to whatever events are produced instead of assuming a
-- synthetic fixture. Originals are never touched; only a build-local copy.
local here=debug.getinfo(1,'S').source:sub(2):match('^(.*)[/\\]')
local X=dofile(here..'/../bc_studio_bridge.lua');local J=X.J
local root=assert(BCS_TEST_ROOT):gsub('\\','/')
local source=assert(BCS_TEST_AUDIO):gsub('\\','/')
local checks=J.array();local heartbeat=0
local function test(value,name) assert(value,name);checks[#checks+1]=name end
local function wait() while X.busy do X.tick();heartbeat=heartbeat+1;coroutine.yield() end;assert(not X.last_error,X.last_error) end
local function run()
    test(reaper.CountTracks(0)==0,'Fresh isolated project')
    reaper.InsertTrackAtIndex(0,false)
    local item=reaper.AddMediaItemToTrack(reaper.GetTrack(0,0))
    local take=reaper.AddTakeToMediaItem(item)
    local src=assert(reaper.PCM_Source_CreateFromFile(source))
    assert(reaper.SetMediaItemTake_Source(take,src))
    -- Place the item at the timeline origin with the full source visible so the
    -- detected events fall inside the item and the trim never clips them.
    local dur=reaper.GetMediaSourceLength(src)
    reaper.SetMediaItemInfo_Value(item,'D_POSITION',0)
    reaper.SetMediaItemInfo_Value(item,'D_LENGTH',dur)
    reaper.SetMediaItemTakeInfo_Value(take,'D_STARTOFFS',0)
    reaper.SetMediaItemInfo_Value(item,'D_FADEINLEN',0);reaper.SetMediaItemInfo_Value(item,'D_FADEOUTLEN',0)
    reaper.SetMediaItemSelected(item,true)
    reaper.Main_SaveProjectEx(0,root..'/Current regions.rpp',8)
    -- Detect breaths (real recordings contain breaths); clicks optional.
    X.settings.detector='dsp';X.settings.detect_breath=true;X.settings.detect_clicks=true;X.settings.fade_ms=0
    X.begin('analyze',{item});wait()
    local st=X.state(item)
    local events=st.plan.events
    test(#events>0,'Real audio produces at least one detected event')
    test(reaper.GetNumTakeMarkers(take)==2*#events,'Every proposal has visible native boundaries before treatment')
    local function marker(index,edge)
        local short=events[index].bcs_short
        for i=0,reaper.GetNumTakeMarkers(take)-1 do
            local p,n,c=reaper.GetTakeMarker(take,i)
            if n:match('^BC'..string.format('%02d',short)..' '..edge) then return i,p,n,c end
        end
        error('Marker not found')
    end
    -- Add a manual region on the real audio (a short selection inside the item).
    -- Manual events keep their native markers visible (unlike applied detected
    -- events, whose markers are hidden), so the marker-move target is stable.
    local pos=reaper.GetMediaItemInfo_Value(item,'D_POSITION')
    local sr=st.plan.sample_rate
    local sel_a=pos+1.0; local sel_b=pos+1.02
    reaper.GetSet_LoopTimeRange2(0,true,false,sel_a,sel_b,false)
    local manual_id=X.add_manual(nil,0)
    local first=nil
    for i,e in ipairs(X.state(item).plan.events) do if e.bcs_id==manual_id then first=i; break end end
    test(first~=nil,'Manual region added on the real audio')
    events=X.state(item).plan.events
    -- Move the manual event's B marker natively (no BreathClick notification)
    -- while it is still visible (not yet applied), then apply and confirm the
    -- engine re-reads the moved boundary instead of cached coordinates.
    local m,_,name,color=marker(first,'B')
    local moved=events[first]['end']+sr -- shift the boundary one second later
    reaper.SetTakeMarker(take,m,name,(moved/sr)+st.offset,color) -- no BreathClick notification
    X.apply_selected({[first]=true},'silence');wait()
    local after=X.state(item)
    test(after.plan.events[first]['end']==moved,'Boundary equals the moved native marker position')
    test(after.plan.events[first].bcs_applied,'Moved region is applied with the corrected boundary')
    test(after.result and reaper.file_exists(after.result.path),'Fresh render produces an output file')
    test(not after.plan.events[first].bcs_render_stale,'Successful render clears the stale flag')
    -- Label the event and export learning labels; the export must reread the
    -- current native boundary rather than a cached position.
    X.label({[first]=true},'breath_confirmed')
    X.export_or_train(false);wait()
    local labels=assert(J.read(X.entries[1].result.output))
    local current_label=false
    for _,r in ipairs(labels.regions) do if r.start==after.plan.events[first].start then current_label=r['end']==moved end end
    test(current_label,'Learning export rereads native boundaries and maps them to the original offset')
    -- Position/rate changes must map current source bounds correctly.
    reaper.SetMediaItemInfo_Value(item,'D_POSITION',2)
    reaper.SetMediaItemTakeInfo_Value(take,'D_PLAYRATE',1.25)
    local a,b=X.event_interval(X.context(item),X.state(item).plan.events[first])
    test(a<b and a>=0,'Native position/rate changes map current source bounds correctly')
    local output=X.state(item).result.path
    reaper.Main_SaveProjectEx(0,root..'/Current regions.rpp',8)
    reaper.Main_openProject('noprompt:'..root..'/Current regions.rpp')
    test(X.state(reaper.GetMediaItem(0,0)).plan.events[first]['end']==moved,'Save/reopen preserves corrected original-sample boundary')
    return {status='passed',checks=checks,heartbeat=heartbeat,source=source,prepared=X.media_path(st.prepared_rel),output=output}
end
local task=coroutine.create(run)
local function frame()
    local ok,value=coroutine.resume(task)
    if ok and coroutine.status(task)~='dead' then reaper.defer(frame);return end
    if not ok then value={status='failed',error=tostring(value),traceback=debug.traceback(task),checks=checks} end
    assert(J.write(root..'/result.json',value))
end
frame()
