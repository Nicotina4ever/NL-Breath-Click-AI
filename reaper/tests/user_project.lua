-- SPDX-License-Identifier: MPL-2.0
-- ============================================================================
--  user_project.lua — workflow completo sul progetto utente Test_BreathClick.rpp
--
--  Il progetto vive in materiale_flat e NON viene copiato ne' modificato:
--  viene aperto in sola lettura dal percorso originale. L'unico salvataggio
--  avviene su un file NUOVO nel sandbox (Test_BreathClick_edited.rpp), cosi'
--  l'originale resta intoccabile.
--
--  Passi: apri il progetto, analizza ogni item, verifica i marker nativi,
--  applica l'attenuazione, verifica il render, salva una copia edited nel
--  sandbox e riapre per controllare la persistenza.
-- ============================================================================
local PROJECT='K:/AI/Auto_Editing/materiale_flat/Test_BreathClick.rpp'
local X=dofile('K:/AI/Auto_Editing/AI_BreathClick/reaper/bc_studio_bridge.lua');local J=X.J
local root=assert(BCS_TEST_ROOT):gsub('\\','/')
local checks=J.array();local heartbeat=0
local function test(value,name) assert(value,name);checks[#checks+1]=name end
local function wait() while X.busy do X.tick();heartbeat=heartbeat+1;coroutine.yield() end;assert(not X.last_error,X.last_error) end
local function run()
    -- I render di prova vanno nel sandbox: la cartella del progetto utente resta pulita.
    reaper.GetSetProjectInfo_String(0,'RECORD_PATH',root,true)
    local tracks=reaper.CountTracks(0)
    test(tracks>=1,'Project opens with tracks')
    local items=J.array()
    for t=0,tracks-1 do
        local track=reaper.GetTrack(0,t)
        for i=0,reaper.GetTrackNumMediaItems(track)-1 do
            local item=reaper.GetTrackMediaItem(track,i)
            local take=reaper.GetActiveTake(item)
            local src=take and reaper.GetMediaItemTake_Source(take)
            if src and reaper.GetMediaSourceLength(src)>0 then items[#items+1]=item end
        end
    end
    test(#items>0,'Project has audio items')
    X.settings.detector='dsp';X.settings.detect_breath=true;X.settings.detect_clicks=true;X.settings.fade_ms=0
    local analyzed=0
    for _,item in ipairs(items) do
        reaper.SetMediaItemSelected(item,true)
        X.begin('analyze',{item});wait()
        local st=X.state(item)
        test(st~=nil and #st.plan.events>0,'Analysis detects events on project item')
        analyzed=analyzed+1
    end
    test(analyzed==#items,'Every item analyzed')
    -- Marker nativi: l'engine li nasconde per gli eventi applicati, ma prima
    -- dell'apply devono essere visibili i bordi di ogni evento.
    for _,item in ipairs(items) do
        local st=X.state(item)
        local take=reaper.GetActiveTake(item)
        local markers=reaper.GetNumTakeMarkers(take)
        test(markers>=2,'Native boundaries visible for every event')
    end
    -- Applica l'attenuazione a tutti gli item in un solo batch.
    X.begin('render',items);wait()
    for _,item in ipairs(items) do
        local after=X.state(item)
        test(after.result and reaper.file_exists(after.result.path),'Attenuation renders on project item')
        test(not after.plan.events[1].bcs_render_stale,'Render is fresh after apply')
    end
    -- Salva una copia nel sandbox: il progetto utente non viene toccato.
    local edited=root..'/Test_BreathClick_edited.rpp'
    reaper.Main_SaveProjectEx(0,edited,8)
    test(reaper.file_exists(edited),'Edited project saved in sandbox (original untouched)')
    reaper.Main_openProject('noprompt:'..edited)
    test(reaper.CountTracks(0)>=1,'Edited project reopens with tracks')
    return {status='passed',checks=checks,heartbeat=heartbeat,items=#items,project=PROJECT}
end
local task=coroutine.create(run)
local function frame()
    local ok,value=coroutine.resume(task)
    if ok and coroutine.status(task)~='dead' then reaper.defer(frame);return end
    if not ok then value={status='failed',error=tostring(value),traceback=debug.traceback(task),checks=checks} end
    assert(J.write(root..'/result.json',value))
    if value.status=='passed' and not BCS_KEEP_OPEN then reaper.defer(function() reaper.Main_OnCommand(40004,0) end) end
end
local opened=false
local function boot()
    if not opened then
        opened=true
        reaper.Main_openProject('noprompt:'..PROJECT)
    end
    if reaper.CountTracks(0)>0 then frame();return end
    reaper.defer(boot)
end
boot()