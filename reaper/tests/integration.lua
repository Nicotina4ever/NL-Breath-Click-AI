-- Real REAPER integration, exclusively in run_isolated.ps1's sacrificial profile.
local here=debug.getinfo(1,'S').source:sub(2):match('^(.*)[/\\]')
local X=dofile(here..'/../bc_studio_bridge.lua')
local J=X.J
assert(BCS_TEST_ROOT and reaper.CountTracks(0)==0 and reaper.CountMediaItems(0)==0,'Fresh isolated project required')
local root=BCS_TEST_ROOT:gsub('\\','/')
local tests,heartbeat=J.array(),0
local outputs=J.array()
local function test(value,name)
    assert(value,name); tests[#tests+1]=name
end
local function near(a,b,eps) return math.abs(a-b)<(eps or 1e-8) end
local function wait()
    while X.busy do X.tick(); heartbeat=heartbeat+1; coroutine.yield() end
    assert(not X.last_error,X.last_error)
end
local function selected(items)
    reaper.SelectAllMediaItems(0,false)
    for _,item in ipairs(items) do reaper.SetMediaItemSelected(item,true) end
end
local function fixture(path,seconds)
    local rate=48000; local frames=math.floor(rate*seconds); local parts={}
    math.randomseed(142)
    for i=0,frames-1 do
        local t=i/rate; local sample=.08*math.sin(2*math.pi*220*t)+.02*math.sin(2*math.pi*440*t)
        if (t>1.8 and t<2.2) or (t>4.1 and t<4.5) then sample=.035*(math.random()*2-1) end
        parts[#parts+1]=string.pack('<f',sample)
    end
    local data=table.concat(parts)
    local f=assert(io.open(path,'wb'))
    f:write('RIFF',string.pack('<I4',36+#data),'WAVEfmt ',string.pack('<I4I2I2I4I4I2I2',16,3,1,rate,rate*4,4,32),'data',string.pack('<I4',#data),data)
    f:close()
end
local function item(track,source,pos,length,offset)
    local it=reaper.AddMediaItemToTrack(track); local take=reaper.AddTakeToMediaItem(it)
    assert(reaper.SetMediaItemTake_Source(take,assert(reaper.PCM_Source_CreateFromFile(source))))
    reaper.SetMediaItemInfo_Value(it,'D_POSITION',pos); reaper.SetMediaItemInfo_Value(it,'D_LENGTH',length)
    reaper.SetMediaItemInfo_Value(it,'D_FADEINLEN',0); reaper.SetMediaItemInfo_Value(it,'D_FADEOUTLEN',0)
    reaper.SetMediaItemTakeInfo_Value(take,'D_STARTOFFS',offset)
    reaper.SetMediaItemTakeInfo_Value(take,'D_PLAYRATE',1)
    reaper.GetSetMediaItemTakeInfo_String(take,'P_NAME','Voce prova',true)
    reaper.SetActiveTake(take); return it,take
end
local function manual_only(it,a,b)
    selected{it}
    local state=X.state(it); local all={}; for i in ipairs(state.plan.events) do all[i]=true end
    X.include(all,false)
    local pos=reaper.GetMediaItemInfo_Value(it,'D_POSITION')
    reaper.GetSet_LoopTimeRange2(0,true,false,pos+a,pos+b,false); X.add_manual()
    state=X.state(it); return #state.plan.events,state.plan.events[#state.plan.events].bcs_id
end
local function run()
    test(reaper.GetResourcePath():gsub('\\','/')==BCS_TEST_RESOURCE,'Single shared portable resource directory is isolated')
    local source=root..'/source.wav'; fixture(source,8)
    reaper.InsertTrackAtIndex(0,false); local voice=reaper.GetTrack(0,0)
    reaper.InsertTrackAtIndex(1,false); local backing=reaper.GetTrack(0,1)
    reaper.GetSetMediaTrackInfo_String(voice,'P_NAME','Voce / prove BreathClick',true)
    reaper.GetSetMediaTrackInfo_String(backing,'P_NAME','Traccia intoccata',true)
    local a,ta=item(voice,source,10,4.5,.75)
    local b,tb=item(voice,source,20,4,1.25)
    local untouched,tc=item(backing,source,10,7,0)
    local _,untouched_chunk=reaper.GetItemStateChunk(untouched,'',false)
    -- First take has no TAKE wrapper, second one does: historical GUID corner case.
    local alt=reaper.AddTakeToMediaItem(a)
    assert(reaper.SetMediaItemTake_Source(alt,assert(reaper.PCM_Source_CreateFromFile(source))))
    reaper.SetActiveTake(ta)
    reaper.SetMediaItemTakeInfo_Value(tb,'D_PAN',.2)
    reaper.SetTakeMarker(ta,-1,'Cue voce',1.75,0)
    local marker=reaper.AddProjectMarker2(0,false,12,0,'Cue progetto',-1,0)
    local region=reaper.AddProjectMarker2(0,true,11,14,'Regione utente',-1,0)
    local function timeline_unchanged()
        local found={}
        for i=0,select(2,reaper.CountProjectMarkers(0))+select(3,reaper.CountProjectMarkers(0))-1 do
            local _,is_region,pos,finish,name,id=reaper.EnumProjectMarkers3(0,i)
            found[id..tostring(is_region)]={pos,finish,name}
        end
        test(found[marker..'false'] and near(found[marker..'false'][1],12),'Project cue remains at 12 seconds')
        test(found[region..'true'] and near(found[region..'true'][1],11) and near(found[region..'true'][2],14),'User region unchanged')
        local _,chunk=reaper.GetItemStateChunk(untouched,'',false)
        test(chunk==untouched_chunk,'Overlapping backing item unchanged')
    end
    reaper.Main_SaveProjectEx(0,root..'/BreathClick prova.rpp',8)
    test(select(2,reaper.EnumProjects(-1,''))~='','Project saved in sandbox')
    selected{a,b}
    X.begin('analyze',{a,b}); wait()
    local sa=X.state(a); local sb=X.state(b)
    test(sa.take_guid~=sb.take_guid,'Analysis associated with distinct take GUIDs')
    test(sa.plan.ai_inference_frames>0 and sa.plan.effective_detector=='fusion','Fusion actually ran in shared engine')
    test(sa.frames==216000 and sb.frames==192000,'Offsets and item lengths sliced sample-exactly')
    test(heartbeat>20,'REAPER defer loop stayed active during worker jobs')
    timeline_unchanged()
    local index,id=manual_only(a,.9,1.2)
    sa=X.state(a)
    test(sa.plan.events[index].training_eligible==false,'Editorial manual edit is not an automatic training label')
    -- Move both actual native take marker edges.
    for i=0,reaper.GetNumTakeMarkers(ta)-1 do
        local _,name,color=reaper.GetTakeMarker(ta,i)
        if name:find('BC['..id..']:A',1,true) then reaper.SetTakeMarker(ta,i,name,.75+.8,color)
        elseif name:find('BC['..id..']:B',1,true) then reaper.SetTakeMarker(ta,i,name,.75+1.25,color) end
    end
    local ctx=X.context(a); X.sync_markers(ctx)
    test(ctx.state.plan.events[index].start==38400 and ctx.state.plan.events[index]['end']==60000,'Dragged native marker edges read in source coordinates')
    X.include({[index]=true},true)
    local edge
    for i=0,reaper.GetNumTakeMarkers(ta)-1 do
        local position,name,color=reaper.GetTakeMarker(ta,i)
        if name:find('BC['..id..']:B',1,true) then edge={i,position,name,color} end
    end
    assert(edge); reaper.DeleteTakeMarker(ta,edge[1])
    test(not pcall(X.begin,'render',{a}),'Incomplete native marker pair blocks application')
    X.include({[index]=true},false)
    test(not X.state(a).plan.events[index].approved,'Incomplete pair can be safely excluded and repaired')
    X.include({[index]=true},true)
    X.begin('analyze',{a}); wait()
    sa=X.state(a); index=nil
    for i,e in ipairs(sa.plan.events) do if e.bcs_id==id then index=i end end
    test(index and sa.plan.events[index].start==38400,'Reanalysis preserves reviewed manual interval and identity')
    local all={}; for i in ipairs(sa.plan.events) do all[i]=true end
    X.include(all,false); X.include({[index]=true},true)
    X.begin('render',{a}); wait()
    ctx=X.context(a); sa=ctx.state
    test(ctx.active~=ta and reaper.GetMediaItemNumTakes(a)==3,'Rendered audio installed as new take; originals retained')
    test(near(reaper.GetMediaItemInfo_Value(a,'D_LENGTH'),4.5),'Attenuate preserves item duration')
    outputs[#outputs+1]={mode='attenuate',path=reaper.GetMediaSourceFileName(reaper.GetMediaItemTake_Source(ctx.active),'')}
    test(near(reaper.GetMediaItemTakeInfo_Value(ta,'D_STARTOFFS'),.75),'Original take offset untouched')
    X.undo(false)
    test(reaper.GetMediaItemNumTakes(a)==2 and reaper.GetActiveTake(a)==ta,'One Undo restores original active take and count')
    X.undo(true)
    test(reaper.GetMediaItemNumTakes(a)==3,'Redo restores rendered take')
    X.compare(false); test(reaper.GetActiveTake(a)==ta and near(reaper.GetMediaItemInfo_Value(a,'D_LENGTH'),4.5),'A/B Original restores original duration')
    X.set_mode({[index]=true},'cut'); X.begin('render',{a}); wait()
    ctx=X.context(a); local edited=ctx.active
    local cutpath=reaper.GetMediaSourceFileName(reaper.GetMediaItemTake_Source(edited),'')
    outputs[#outputs+1]={mode='cut',path=cutpath}
    test(near(reaper.GetMediaItemInfo_Value(a,'D_LENGTH'),4.05),'Cut shortens only target item by planned 21600 frames')
    test(near(reaper.GetMediaItemInfo_Value(a,'D_POSITION'),10) and near(reaper.GetMediaItemInfo_Value(b,'D_POSITION'),20),'Cut does not ripple item positions')
    local remapped=false
    for i=0,reaper.GetNumTakeMarkers(edited)-1 do
        local pos,name=reaper.GetTakeMarker(edited,i)
        if name=='Cue voce [dentro taglio]' then remapped=near(pos,.8) end
    end
    test(remapped,'User take marker inside cut mapped and labelled using TimeMap')
    timeline_unchanged()
    X.compare(false); test(near(reaper.GetMediaItemInfo_Value(a,'D_LENGTH'),4.5),'Original A/B after cut restores full original length')
    X.compare(true); test(near(reaper.GetMediaItemInfo_Value(a,'D_LENGTH'),4.05),'Processed A/B restores edited length')
    X.compare(false)
    -- Inject a native attachment failure, after the worker has rendered successfully.
    local original_source_function=reaper.SetMediaItemTake_Source
    local before_failure=reaper.GetMediaItemNumTakes(a)
    local _,chunk_before_failure=reaper.GetItemStateChunk(a,'',false)
    X.set_mode({[index]=true},'silence')
    local _,expected_failure_state=reaper.GetItemStateChunk(a,'',false)
    X.begin('render',{a})
    reaper.SetMediaItemTake_Source=function() return false end
    while X.busy do X.tick(); coroutine.yield() end
    reaper.SetMediaItemTake_Source=original_source_function
    test(X.last_error~=nil,'Injected native attachment failure is reported')
    test(reaper.GetMediaItemNumTakes(a)==before_failure,'Failed attachment rolls back added take')
    local _,after_failure_state=reaper.GetItemStateChunk(a,'',false)
    test(after_failure_state==expected_failure_state,'Failed attachment restores full item chunk and review metadata')
    X.last_error=nil
    ta=reaper.GetMediaItemTakeByGUID(0,sa.take_guid)
    X.begin('render',{a}); wait()
    outputs[#outputs+1]={mode='silence',path=reaper.GetMediaSourceFileName(reaper.GetMediaItemTake_Source(reaper.GetActiveTake(a)),'')}
    test(near(reaper.GetMediaItemInfo_Value(a,'D_LENGTH'),4.5),'Silence installs a real new take without changing duration')
    X.compare(false)
    X.set_mode({[index]=true},'halve')
    local bindex=manual_only(b,.5,.7)
    selected{a,b}
    local beforeA,beforeB=reaper.GetMediaItemNumTakes(a),reaper.GetMediaItemNumTakes(b)
    X.begin('render',{a,b}); wait()
    test(reaper.GetMediaItemNumTakes(a)==beforeA+1 and reaper.GetMediaItemNumTakes(b)==beforeB+1,'Batch installs both reviewed takes')
    local bctx=X.context(b)
    test(near(reaper.GetMediaItemTakeInfo_Value(bctx.active,'D_PAN'),.2),'Take pan preserved on new version')
    outputs[#outputs+1]={mode='halve',path=reaper.GetMediaSourceFileName(reaper.GetMediaItemTake_Source(reaper.GetActiveTake(a)),'')}
    X.undo(false)
    test(reaper.GetMediaItemNumTakes(a)==beforeA and reaper.GetMediaItemNumTakes(b)==beforeB,'One Undo restores every item in batch')
    X.undo(true); timeline_unchanged()
    selected{a}; X.compare(false)
    local _,stateBefore=reaper.GetSetMediaItemTakeInfo_String(ta,'P_EXT:BreathClickStudio','',false)
    X.begin('analyze',{a}); X.cancel(); wait()
    local _,stateAfter=reaper.GetSetMediaItemTakeInfo_String(ta,'P_EXT:BreathClickStudio','',false)
    test(stateAfter==stateBefore,'Cancelled analysis leaves persistent review unchanged')
    -- Stale job: move target after launching; no edit/marker transaction may commit.
    X.begin('analyze',{a})
    reaper.SetMediaItemInfo_Value(a,'D_POSITION',10.1)
    while X.busy do X.tick(); coroutine.yield() end
    test(X.last_error~=nil,'Changed item while worker active rejects stale result')
    reaper.SetMediaItemInfo_Value(a,'D_POSITION',10); X.last_error=nil
    local _,afterStale=reaper.GetSetMediaItemTakeInfo_String(ta,'P_EXT:BreathClickStudio','',false)
    test(afterStale==stateBefore,'Stale result does not overwrite manual corrections')
    -- Unsupported takes fail before any project mutation.
    reaper.SetMediaItemTakeInfo_Value(ta,'D_PLAYRATE',1.2)
    test(not pcall(X.begin,'analyze',{a}),'Non-unit playback rate rejected explicitly')
    reaper.SetMediaItemTakeInfo_Value(ta,'D_PLAYRATE',1)
    -- Trimming is reconciled in source coordinates; off-screen human edits persist.
    reaper.SetMediaItemTakeInfo_Value(ta,'D_STARTOFFS',.85)
    reaper.SetMediaItemInfo_Value(a,'D_LENGTH',4.3)
    X.begin('analyze',{a}); wait()
    local shifted=X.state(a); local moved
    for _,e in ipairs(shifted.plan.events) do if e.bcs_id==id then moved=e end end
    test(moved and moved.start==33600,'Trimmed source offset rebases reviewed interval without drift')
    reaper.SetMediaItemTakeInfo_Value(ta,'D_STARTOFFS',2.25)
    reaper.SetMediaItemInfo_Value(a,'D_LENGTH',2.8)
    X.begin('analyze',{a}); wait()
    local cropped=X.state(a); local outside=false
    for _,e in ipairs(cropped.outside_review) do if e.bcs_id==id then outside=true end end
    test(outside,'Reviewed interval outside cropped item is preserved, not discarded')
    reaper.SetMediaItemTakeInfo_Value(ta,'D_STARTOFFS',.75)
    reaper.SetMediaItemInfo_Value(a,'D_LENGTH',4.5)
    X.begin('analyze',{a}); wait()
    local expanded=X.state(a); local restored_index
    for i,e in ipairs(expanded.plan.events) do if e.bcs_id==id and e.start==38400 then restored_index=i end end
    test(restored_index~=nil,'Expanding item restores the reviewed source interval exactly')
    local exclude={}; for i in ipairs(expanded.plan.events) do exclude[i]=true end
    X.include(exclude,false); X.include({[restored_index]=true},true)
    X.begin('render',{a}); wait()
    -- Persistent metadata survives an actual save/close/reopen in the same isolated process.
    reaper.Main_SaveProjectEx(0,root..'/BreathClick prova.rpp',8)
    local takeId=sa.take_guid
    reaper.Main_openProject(root..'/BreathClick prova.rpp')
    local restored=reaper.GetMediaItemTakeByGUID(0,takeId)
    test(restored~=nil,'Take GUID survives project reopen')
    local ok,persisted=reaper.GetSetMediaItemTakeInfo_String(restored,'P_EXT:BreathClickStudio','',false)
    local state=ok and J.decode(persisted)
    local manual=false; for _,e in ipairs(state.plan.events) do if e.bcs_id==id then manual=true end end
    test(manual and state.last_result~=nil,'Review and rendered take link survive actual project reopen')
    test(reaper.CountTracks(0)==2,'No extra tracks created by integration')
    -- Load and draw the actual user panel in the same test project.
    _G.BCS_PANEL_NO_RUN=true
    local UI=dofile(here..'/../BreathClickStudio.lua'); _G.BCS_PANEL_NO_RUN=nil
    selected{reaper.GetMediaItemTake_Item(restored)}
    gfx.init('BreathClick Studio - REAPER preview',920,630,0)
    UI.draw(); test(gfx.w>=900 and gfx.h>=600,'Native panel draws without ReaImGui/SWS')
    gfx.quit()
    return {status='passed',version=reaper.GetAppVersion(),resource=reaper.GetResourcePath(),checks=tests,
        heartbeat=heartbeat,outputs=outputs,source=source,project=root..'/BreathClick prova.rpp'}
end
local task=coroutine.create(run)
local function frame()
    local ok,result=coroutine.resume(task)
    if ok and coroutine.status(task)~='dead' then reaper.defer(frame); return end
    if not ok then result={status='failed',error=tostring(result),traceback=debug.traceback(task),checks=tests} end
    -- Only a sacrificial project is saved, including failure evidence for inspection.
    reaper.Main_SaveProjectEx(0,root..'/BreathClick prova.rpp',8)
    assert(J.write(root..'/result.json',result))
    if not BCS_KEEP_OPEN then reaper.defer(function() reaper.Main_OnCommand(40004,0) end) end
end
frame()
