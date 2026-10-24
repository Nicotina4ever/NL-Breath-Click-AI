-- @description BreathClick Studio - respiri sulle take, revisione e nuove take annullabili
-- @version 0.1.0-preview
-- @author BreathClick
local here=debug.getinfo(1,'S').source:sub(2):match('^(.*)[/\\]')
local X=dofile(here..'/bc_studio_bridge.lua')
local UI={bridge=X,selected={},scroll=0,anchor=1,buttons={},last_mouse=0,refresh=-1}
local function invoke(fn)
    local previous=X.status; X.last_error=nil
    local ok,err=xpcall(fn,debug.traceback)
    if not ok then X.status=tostring(err); X.last_error=tostring(err) end
    if ok and X.status==previous then X.status='Pronto. Revisione e stato aggiornati.' end
    UI.refresh=-1
end
function UI.action(name)
    if name=='Analizza' then X.begin('analyze',X.selected_items())
    elseif name=='Applica incluse' then X.begin('render',X.selected_items())
    elseif name=='Annulla lavoro' then X.cancel()
    elseif name=='Da selezione' then X.add_manual()
    elseif name=='Includi' then X.include(UI.selected,true)
    elseif name=='Escludi' then X.include(UI.selected,false)
    elseif name=='Tutte' then
        UI.selected={}; if UI.ctx and UI.ctx.state then for i in ipairs(UI.ctx.state.plan.events) do UI.selected[i]=true end end
    elseif name=='Attenua' then X.set_mode(UI.selected,'attenuate')
    elseif name=='Silenzia' then X.set_mode(UI.selected,'silence')
    elseif name=='Taglia' then X.set_mode(UI.selected,'cut')
    elseif name=='Dimezza' then X.set_mode(UI.selected,'halve')
    elseif name=='Originale' then X.compare(false)
    elseif name=='Elaborato' then X.compare(true)
    elseif name=='Undo' then X.undo(false)
    elseif name=='Redo' then X.undo(true)
    elseif name=='Motore' then X.configure_engine()
    elseif name=='Fusion / DSP' then X.settings.detector=X.settings.detector=='fusion' and 'dsp' or 'fusion'; X.save_settings()
    elseif name=='Impostazioni' then
        local ok,text=reaper.GetUserInputs('BreathClick - trattamento',2,'Attenuazione dB,Fade ms',tostring(X.settings.reduction_db)..','..tostring(X.settings.fade_ms))
        if ok then
            local a,b=text:match('^([^,]+),([^,]+)$'); a=tonumber(a); b=tonumber(b)
            assert(a and b and a==a and b==b and a>=-120 and a<=0 and b>=0 and b<=500,'Usa attenuazione da -120 a 0 dB e fade da 0 a 500 ms')
            X.settings.reduction_db=a; X.settings.fade_ms=b
            X.save_settings()
        end
    elseif name=='Ascolta' then
        assert((reaper.GetPlayState()&4)==0,'Registrazione in corso: usa il trasporto REAPER')
        if reaper.GetPlayState()~=0 then
            if X.preview_end then X.stop_preview() else reaper.OnStopButton() end
            return
        end
        local index; for i in pairs(UI.selected) do index=index and math.min(index,i) or i end
        X.select_event(index,true)
    elseif name=='Bordi...' then
        local index; for i in pairs(UI.selected) do index=index and math.min(index,i) or i end
        local ctx=X.context(); local e=ctx and ctx.state and ctx.state.plan.events[index]
        assert(e,'Seleziona un respiro')
        local sr=ctx.state.plan.sample_rate
        local ok,text=reaper.GetUserInputs('Bordi respiro - secondi dall\'inizio item',2,'Inizio,Fine',string.format('%.6f,%.6f',e.start/sr,e['end']/sr))
        if ok then
            local a,b=text:match('^([^,]+),([^,]+)$'); a=tonumber(a); b=tonumber(b)
            assert(a and b and a>=0 and b>a and b<=ctx.state.length,'Intervallo non valido')
            X.review(function(state) local target=state.plan.events[index]; target.start=math.floor(a*sr+0.5); target['end']=math.floor(b*sr+0.5); target.bcs_edited=true end)
        end
    elseif name=='Aiuto' then
        reaper.ShowMessageBox('1. Salva un progetto di prova e seleziona uno o piu\' item audio.\n2. Analizza (Fusion o DSP). I marcatori A/B appartengono alla take.\n3. Seleziona i respiri nel pannello (Ctrl/Shift), sposta i bordi nella take oppure usa Bordi. Spazio ascolta; Canc esclude.\n4. Una selezione temporale + Da selezione aggiunge un intervento.\n5. Applica incluse crea nuove take. Originale/Elaborato confrontano anche la durata corretta. Ctrl+Z annulla.\n\nLe altre tracce, i marker e le regioni di progetto restano nelle loro posizioni. Taglia/Dimezza accorciano solo gli item scelti. I WAV originali restano intatti. Conserva la cartella BreathClick Media insieme al progetto.','BreathClick - REAPER preview',0)
    end
end
local function color(r,g,b,a) gfx.set(r,g,b,a or 1) end
local function text(x,y,value,r,g,b)
    color(r or .9,g or .91,b or .93); gfx.x=x; gfx.y=y; gfx.drawstr(value)
end
local function inside(x,y,w,h) return gfx.mouse_x>=x and gfx.mouse_x<x+w and gfx.mouse_y>=y and gfx.mouse_y<y+h end
local function button(name,x,y,w,clicked)
    local hover=inside(x,y,w,29)
    color(hover and .24 or .16,hover and .34 or .23,hover and .43 or .29)
    gfx.rect(x,y,w,29,1); text(x+8,y+6,name)
    UI.buttons[name]={x=x,y=y,w=w,h=29}
    if clicked and hover then invoke(function() UI.action(name) end) end
end
function UI.draw()
    X.tick()
    local changed=reaper.GetProjectStateChangeCount(0)
    local item=reaper.GetSelectedMediaItem(0,0)
    if changed~=UI.refresh or item~=UI.item or UI.was_busy~=X.busy then
        local selected_ids={}
        if item==UI.item and UI.ctx and UI.ctx.state then
            for i in pairs(UI.selected) do local e=UI.ctx.state.plan.events[i]; if e then selected_ids[e.bcs_id]=true end end
        end
        if item~=UI.item then UI.selected={}; UI.anchor=1; UI.scroll=0 end
        UI.refresh=changed; UI.item=item; UI.was_busy=X.busy
        local ok,ctx=pcall(X.context,item); UI.ctx=ok and ctx or nil
        if not ok then X.status='Revisione non leggibile: '..tostring(ctx); X.last_error=X.status end
        if UI.ctx and UI.ctx.state then
            UI.selected={}; for i,e in ipairs(UI.ctx.state.plan.events) do if selected_ids[e.bcs_id] then UI.selected[i]=true end end
        end
        if UI.ctx and UI.ctx.state and UI.ctx.active==UI.ctx.take then
            local valid,err=pcall(X.sync_markers,UI.ctx); if not valid then X.status=err end
        end
    end
    local clicked=(gfx.mouse_cap&1)==1 and (UI.last_mouse&1)==0
    UI.last_mouse=gfx.mouse_cap
    color(.075,.095,.12); gfx.rect(0,0,gfx.w,gfx.h,1)
    gfx.setfont(1,'Segoe UI',17)
    text(14,10,'BreathClick Studio · REAPER preview',.55,.87,.95)
    text(14,34,string.format('%s  |  %.1f dB · fade %.0f ms',X.settings.detector:upper(),X.settings.reduction_db,X.settings.fade_ms))
    local rows={
        {{'Analizza',98},{'Applica incluse',133},{'Annulla lavoro',133},{'Da selezione',121},{'Impostazioni',118},{'Fusion / DSP',119}},
        {{'Tutte',63},{'Includi',78},{'Escludi',78},{'Attenua',82},{'Silenzia',82},{'Taglia',72},{'Dimezza',88},{'Bordi...',80}},
        {{'Originale',98},{'Elaborato',98},{'Ascolta',90},{'Undo',73},{'Redo',73},{'Motore',82},{'Aiuto',70}},
    }
    for row,buttons in ipairs(rows) do local x=14; for _,b in ipairs(buttons) do button(b[1],x,54+(row-1)*35,b[2],clicked); x=x+b[2]+6 end end
    local ctx=UI.ctx; local events=ctx and ctx.state and ctx.state.plan.events or {}
    local name=ctx and reaper.GetTakeName(ctx.active) or 'Nessuna take selezionata'
    local included=0; for _,e in ipairs(events) do if e.approved then included=included+1 end end
    text(14,165,name:sub(1,100))
    local outside=ctx and ctx.state and #(ctx.state.outside_review or {}) or 0
    text(14,188,string.format('%d respiri/eventi · %d inclusi · %d esclusi%s',#events,included,#events-included,
        outside>0 and (' · '..outside..' correzioni fuori item conservate') or ''),.65,.75,.8)
    local top,bottom,height=218,gfx.h-67,27
    local visible=math.max(1,math.floor((bottom-top)/height))
    if gfx.mouse_wheel~=0 then UI.scroll=UI.scroll-math.floor(gfx.mouse_wheel/120)*3; gfx.mouse_wheel=0 end
    UI.scroll=math.max(0,math.min(UI.scroll,math.max(0,#events-visible)))
    local modes={attenuate='Attenua',silence='Silenzia',cut='Taglia',halve='Dimezza'}
    for row=1,visible do
        local index=row+UI.scroll; local e=events[index]; if not e then break end
        local y=top+(row-1)*height
        if UI.selected[index] then color(.12,.30,.41); gfx.rect(12,y,gfx.w-24,height-2,1) end
        local sr=ctx.state.plan.sample_rate
        text(19,y+3,(e.approved and '[x]' or '[ ]')..string.format(' %03d   %8.3f → %8.3f    %-8s  %s%s',index,e.start/sr,e['end']/sr,modes[e.mode] or e.mode,e.kind==1 and 'Click' or 'Respiro',e.bcs_edited and ' · rivisto' or ''),e.approved and .91 or .48,e.approved and .86 or .52,e.approved and .65 or .56)
        if clicked and inside(12,y,gfx.w-24,height) then
            if (gfx.mouse_cap&4)~=0 then UI.selected[index]=not UI.selected[index] or nil
            elseif (gfx.mouse_cap&8)~=0 then for i=math.min(UI.anchor,index),math.max(UI.anchor,index) do UI.selected[i]=true end
            else UI.selected={[index]=true}; UI.anchor=index end
            if gfx.mouse_x<50 then invoke(function() X.include({[index]=true},not e.approved) end)
            elseif ctx.active==ctx.take then invoke(function() X.select_event(index,false) end) end
        end
    end
    local status=X.status:match('^[^\r\n]*') or X.status
    text(14,gfx.h-50,status:sub(1,125),X.last_error and 1 or .6,X.last_error and .55 or .84,.63)
    text(14,gfx.h-27,'Ctrl/Shift: selezione multipla · Spazio: ascolta · Canc: escludi · Ctrl+Z/Y: Undo/Redo',.5,.6,.67)
    local key=gfx.getchar()
    if key==32 then invoke(function() UI.action('Ascolta') end)
    elseif key==6579564 or key==127 then invoke(function() UI.action('Escludi') end)
    elseif key==26 then invoke(function() UI.action('Undo') end)
    elseif key==25 then invoke(function() UI.action('Redo') end) end
    gfx.update()
    return key>=0 and key~=27
end
function UI.open()
    X.load_settings()
    gfx.init('BreathClick Studio - REAPER preview',920,630,0)
    reaper.atexit(function() X.cancel(); X.stop_preview(); gfx.quit() end)
    local function frame()
        local ok,keep=xpcall(UI.draw,debug.traceback)
        if ok and keep then reaper.defer(frame)
        elseif not ok then X.cancel(); reaper.ShowMessageBox(tostring(keep),'BreathClick',0) end
    end
    frame()
end
if _G.BCS_PANEL_NO_RUN then return UI end
UI.open()
