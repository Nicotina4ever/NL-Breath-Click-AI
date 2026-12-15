-- SPDX-License-Identifier: MPL-2.0
-- Native selected-track workflow, using only a private test COPY in the sandbox.
local here=debug.getinfo(1,'S').source:sub(2):match('^(.*)[/\\]')
local J=dofile(here..'/../bc_json.lua')
local root=assert(BCS_TEST_ROOT):gsub('\\','/');local source=assert(BCS_TEST_AUDIO)
local checks=J.array();local heartbeat=0;local X
local function test(v,name) assert(v,name);checks[#checks+1]=name end
local function wait() while X.busy do X.tick();heartbeat=heartbeat+1;coroutine.yield() end;assert(not X.last_error,X.last_error) end
local function run()
    test(reaper.CountTracks(0)==0,'Fresh isolated tab')
    for n=0,2 do reaper.InsertTrackAtIndex(n,false) end
    local function item_on(track,pos,offset,length,rate)
        local item=reaper.AddMediaItemToTrack(reaper.GetTrack(0,track));local take=reaper.AddTakeToMediaItem(item)
        assert(reaper.SetMediaItemTake_Source(take,assert(reaper.PCM_Source_CreateFromFile(source))))
        reaper.SetMediaItemInfo_Value(item,'D_POSITION',pos);reaper.SetMediaItemInfo_Value(item,'D_LENGTH',length)
        reaper.SetMediaItemTakeInfo_Value(take,'D_STARTOFFS',offset);reaper.SetMediaItemTakeInfo_Value(take,'D_PLAYRATE',rate)
        reaper.SetMediaItemInfo_Value(item,'D_FADEINLEN',0);reaper.SetMediaItemInfo_Value(item,'D_FADEOUTLEN',0)
        return item,take
    end
    local one,take1=item_on(0,0,0,20,1)
    local two,take2=item_on(0,10,20,16,1.25) -- overlap: sources must remain independent
    local three,take3=item_on(1,35,0,25,1)
    local cue,cuetake=item_on(2,55,0,2,1)
    reaper.AddMediaItemToTrack(reaper.GetTrack(0,1)) -- unsupported empty item
    local fx=reaper.TakeFX_AddByName(take1,'JS: BreathClickTestGain',1)
    test(fx>=0,'Existing take FX present')
    local fxguid=reaper.TakeFX_GetFXGUID(take1,fx)
    local tfx=reaper.TrackFX_AddByName(reaper.GetTrack(0,0),'JS: BreathClickTestGain',false,1)
    test(tfx>=0,'Existing track FX present')
    local trackfxguid=reaper.TrackFX_GetFXGUID(reaper.GetTrack(0,0),tfx)
    reaper.SetTrackSelected(reaper.GetTrack(0,0),true);reaper.SetTrackSelected(reaper.GetTrack(0,1),true)
    reaper.SetMediaItemSelected(one,true)
    reaper.Main_SaveProjectEx(0,root..'/Track review.rpp',8)
    local errors={};reaper.ShowMessageBox=function(s) errors[#errors+1]=tostring(s);return 0 end
    local UI=dofile(here..'/../NL_Breath_Click_Studio_RC3.lua');X=UI.bridge
    -- Start exactly as a user: no preparatory bridge analysis or synthetic state.
    UI.draw();UI.action('Analizza');wait();UI.draw()
    local st=X.state(one);local breaths,clicks=0,0
    for _,e in ipairs(st.plan.events) do if e.kind==1 then clicks=clicks+1 else breaths=breaths+1 end end
    test(breaths>0 and clicks>0,'Fresh RC3 action detects breaths and clicks on a single real-voice item')
    test(X.status:find('respiri',1,true)~=nil,'Analysis reports explicit category counts')
    UI.filter=1;UI.order_events=nil;UI.draw();UI.action('Tutte')
    test(next(UI.selected)~=nil,'Fresh single-item panel lists selectable breaths')
    UI.action('Includi');UI.action('Applica incluse');wait();UI.draw()
    test(X.context(one).processed,'Fresh single-item apply replaces only the same take source')
    X.undo(false);test(not X.context(one).processed,'Single-item Undo restores original source')
    X.undo(true);test(X.context(one).processed,'Single-item Redo restores processed source')
    local _,cue_chunk=reaper.GetItemStateChunk(cue,'',false)
    UI.filter=0;UI.action('Analizza tracce');wait();UI.draw()
    local T=UI.track_review
    test(T.active and #T.items==3 and #T.skipped==1,'Native selected tracks gather three supported items and report the empty item')
    test(not X.state(cue),'Unselected cue track is not analyzed')
    test(#T.rows>0,'Unified panel shows detected events')
    local seen={}
    for i,row in ipairs(T.rows) do seen[row.item]=true;if i>1 then test(T.rows[i-1].a<=row.a,'Unified chronological order') end end
    test(seen[one] and seen[two] and seen[three] and not seen[cue],'Unified list covers only the three selected-track active takes')
    T.anchor=1;T.step(1);local row=T.rows[T.anchor]
    test(reaper.GetSelectedMediaItem(0,0)==row.item,'Unified keyboard navigation focuses the correct item')
    -- This portable's output device fails to open while the professional host
    -- is using it. Check transport dispatch without reopening/changing devices.
    local play=reaper.OnPlayButtonEx;local requested
    reaper.OnPlayButtonEx=function(project) requested=project end
    T.action('Ascolta');reaper.OnPlayButtonEx=play
    test(requested==reaper.EnumProjects(-1,'') and X.preview_end>row.a,'Audition dispatch targets the real selected project/event (transport stub only)')
    X.stop_preview()
    local audition='not_executed: physical playback; portable output device fails to open, professional configuration untouched'
    UI.filter=1;T.refresh=nil;UI.draw();T.action('Tutte');T.action('Includi')
    local approved=0
    for _,item in ipairs(T.items) do for _,e in ipairs(X.state(item).plan.events) do if e.kind==0 and e.approved then approved=approved+1 end end end
    test(approved>0,'Unified approval applies to the corresponding source plans')
    -- Include/exclude is editorial only, never an implicit training label.
    T.action('Escludi');wait();T.action('Includi');wait()
    local originals={}
    for _,item in ipairs(T.items) do
        local ctx=X.context(item);local st=ctx.state
        originals[item]={path=st.source_path,position=reaper.GetMediaItemInfo_Value(item,'D_POSITION'),length=reaper.GetMediaItemInfo_Value(item,'D_LENGTH')}
    end
    T.action('Applica incluse');wait();UI.draw()
    local outputs=J.array()
    for _,item in ipairs(T.items) do
        local st,ctx=X.state(item)
        test(ctx.processed,'Track batch uses the original take on each item')
        test(reaper.CountTakes(item)==1,'No additional take')
        test(st.result.map.original_frames==st.result.map.edited_frames,'Breath attenuation and click repair preserve duration')
        test(reaper.GetMediaItemInfo_Value(item,'D_POSITION')==originals[item].position,'Item position unchanged')
        test(math.abs(reaper.GetMediaItemInfo_Value(item,'D_LENGTH')-originals[item].length)<1/48000,'Trimmed/rate-adjusted item length unchanged')
        test(st.source_path==originals[item].path,'Immutable original source reference retained')
        outputs[#outputs+1]={source=X.media_path(st.prepared_rel),output=st.result.path}
    end
    local _,cue_after=reaper.GetItemStateChunk(cue,'',false)
    test(cue_chunk==cue_after,'Unselected cue item remains byte-for-byte unchanged')
    test(reaper.TakeFX_GetFXGUID(take1,fx)==fxguid and reaper.TrackFX_GetFXGUID(reaper.GetTrack(0,0),tfx)==trackfxguid,'Take and track FX identities preserved')
    test(reaper.CountTracks(0)==3,'No duplicate track')
    T.action('Undo');T.action('Redo')
    test(X.context(two).processed and X.context(three).processed,'One Undo/Redo restores the entire multi-item batch')
    T.action('Dettaglio');test(not T.active,'Unified detail returns to existing editable single-item waveform')
    reaper.SelectAllMediaItems(0,false);reaper.SetMediaItemSelected(one,true)
    reaper.GetSet_LoopTimeRange2(0,true,false,1.5,1.9,false)
    local id=X.add_manual('missed_breath',0);local manual
    for i,e in ipairs(X.state(one).plan.events) do if e.bcs_id==id then manual=i end end
    test(manual and X.state(one).plan.events[manual].learning_label=='missed_breath','Manual missed breath persists as an explicit label')
    X.settings.keep_fraction=.3
    X.set_timing('sync');wait();X.apply_selected({[manual]=true},'halve');wait()
    local sync=X.state(one)
    test(sync.plan.events[manual].keep_fraction==.3,'Retained percentage reaches the shared edit plan')
    test(sync.result.map.original_frames==sync.result.map.edited_frames,'Thirty percent treatment preserves sync when requested')
    X.set_timing('compact');wait();local compact=X.state(one)
    test(compact.result.map.original_frames-compact.result.map.edited_frames==13440,'Free editing removes exactly 70 percent of the 400 ms region')
    test(reaper.GetMediaItemTakeInfo_Value(take1,'D_PLAYRATE')==1,'Free editing preserves speed and pitch')
    X.undo(false);X.undo(false);X.undo(false);X.undo(false)
    UI.draw();test(#errors==0,'Real deferred entry/panel completes without initialization or GUI errors: '..table.concat(errors,'; '))
    reaper.Main_SaveProjectEx(0,root..'/Track review.rpp',8)
    X.close_waveforms();UI.wave.close();gfx.quit()
    return {status='passed',checks=checks,heartbeat=heartbeat,professional=true,source=source,outputs=outputs,audition=audition}
end
local task=coroutine.create(run)
local function frame()
    local ok,result=coroutine.resume(task)
    if ok and coroutine.status(task)~='dead' then reaper.defer(frame);return end
    if not ok then
        result={status='failed',error=tostring(result),traceback=debug.traceback(task),checks=checks}
        if X then X.cancel();X.stop_preview();X.close_waveforms() end;gfx.quit()
    end
    assert(J.write(root..'/result.json',result))
end
frame()
