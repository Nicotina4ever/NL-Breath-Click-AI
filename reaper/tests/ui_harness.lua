local here=debug.getinfo(1,'S').source:sub(2):match('^(.*)[/\\]')
assert(BCS_TEST_ROOT and BCS_TEST_PROJECT and BCS_TEST_RESOURCE,'Isolated UI runner required')
reaper.Main_openProject('noprompt:'..BCS_TEST_PROJECT)
_G.BCS_PANEL_NO_RUN=true
local UI=dofile(here..'/../BreathClickStudio.lua'); _G.BCS_PANEL_NO_RUN=nil
local X,J=UI.bridge,UI.bridge.J
local root=BCS_TEST_ROOT:gsub('\\','/')
local item=reaper.GetMediaItem(0,0)
reaper.SelectAllMediaItems(0,false); reaper.SetMediaItemSelected(item,true)
local state,ctx=X.state(item)
assert(state and state.last_result,'A completed synthetic integration project is required')
if ctx.active~=ctx.take then X.compare(false) end
local id,index,old_mode
state=X.state(item)
for i,e in ipairs(state.plan.events) do
    if e.manual_operation and e.approved then id,index,old_mode=e.bcs_id,i,e.mode; break end
end
assert(id and old_mode~='silence','Expected reviewed manual event')
local previous_repeat=reaper.GetSetRepeat(-1); reaper.GetSetRepeat(1)
X.load_settings()
gfx.init('BreathClick Studio - REAPER preview',920,630,0)
UI.draw(); UI.selected={[index]=true}; UI.scroll=math.max(0,index-1); UI.draw()
reaper.atexit(function() X.cancel(); X.stop_preview(); gfx.quit() end)
local ready={title='BreathClick Studio - REAPER preview',buttons=UI.buttons,row={x=25,y=218+(index-UI.scroll-1)*27+12},manual_id=id}
assert(J.write(root..'/ui_ready.json',ready))
local phase,started,checks=1,reaper.time_precise(),J.array()
local before_takes
local function mark(number,label)
    checks[#checks+1]=label
    assert(J.write(root..'/step_'..number..'.json',{passed=true,label=label}))
end
local function finish(status,err)
    local debug_state={status=X.status,busy=X.busy,phase=phase,mouse_x=gfx.mouse_x,mouse_y=gfx.mouse_y,mouse_cap=gfx.mouse_cap}
    -- Restore only the generated sacrificial project; never save test clicks over it.
    X.stop_preview(); reaper.GetSetRepeat(previous_repeat)
    reaper.Main_openProject('noprompt:'..BCS_TEST_PROJECT)
    assert(J.write(root..'/result.json',{status=status,error=err or '',checks=checks,
        resource=reaper.GetResourcePath(),project=BCS_TEST_PROJECT,version=reaper.GetAppVersion(),debug_state=debug_state}))
    if not BCS_KEEP_OPEN then gfx.quit(); reaper.defer(function() reaper.Main_OnCommand(40004,0) end)
    else
        local function keepalive() if UI.draw() then reaper.defer(keepalive) end end
        reaper.defer(keepalive)
    end
end
local function tick()
    local ok,err=xpcall(function()
        assert(UI.draw(),'Panel closed before GUI test completed')
        assert(reaper.time_precise()-started<100,'UI input test timed out at phase '..phase)
        assert(not X.last_error,X.last_error)
        local current,context=X.state(item); local event
        for _,e in ipairs(current.plan.events) do if e.bcs_id==id then event=e; break end end
        assert(event,'Manual event lost during GUI test')
        if phase==1 and event.mode=='silence' then mark(1,'Mouse: Silenzia updates the actual take review'); phase=2
        elseif phase==2 and event.mode==old_mode then mark(2,'Keyboard Ctrl+Z restores treatment'); phase=3
        elseif phase==3 and not event.approved then mark(3,'Mouse checkbox excludes selected event'); phase=4
        elseif phase==4 and event.approved then mark(4,'Keyboard Ctrl+Z restores inclusion'); phase=5
        elseif phase==5 and (reaper.GetPlayState()&1)==1 then mark(5,'Space starts real REAPER audition'); phase=6
        elseif phase==6 and reaper.GetPlayState()==0 then
            assert(reaper.GetSetRepeat(-1)==1,'Repeat setting not restored')
            mark('5_stopped','Space stops audition and restores repeat'); phase=7
        elseif phase==7 and reaper.GetPlayState()==1 then mark('5_auto_started','Audition starts even with repeat enabled'); phase=8
        elseif phase==8 and reaper.GetPlayState()==0 then
            assert(reaper.GetSetRepeat(-1)==1,'Repeat setting not restored after context')
            mark('5_auto_stopped','Audition stops at context end and restores repeat'); phase=9
        elseif phase==9 and context.active~=context.take then mark(6,'Mouse Elaborato selects processed take'); phase=10
        elseif phase==10 and context.active==context.take then mark(7,'Mouse Originale restores original take'); phase=11
        elseif phase==11 and X.busy then mark('8_started','Mouse Analizza launches worker without blocking panel'); phase=12
        elseif phase==12 and not X.busy then mark(8,'GUI analysis completes and preserves manual review'); before_takes=reaper.GetMediaItemNumTakes(item); phase=13
        elseif phase==13 and X.busy then mark('9_started','Mouse Applica launches shared render'); phase=14
        elseif phase==14 and not X.busy and context.active~=context.take then
            assert(reaper.GetMediaItemNumTakes(item)==before_takes+1,'Expected one rendered take')
            mark(9,'GUI apply attaches a real rendered take'); phase=15
        elseif phase==15 and context.active==context.take and reaper.GetMediaItemNumTakes(item)==before_takes then
            mark(10,'Keyboard Ctrl+Z removes rendered take in one Undo'); phase=16
        elseif phase==16 and reaper.file_exists(root..'/capture_done') then finish('passed'); return true end
        return false
    end,debug.traceback)
    if not ok then finish('failed',tostring(err)); return end
    if not err then reaper.defer(tick) end
end
reaper.defer(tick)
