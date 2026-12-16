-- SPDX-License-Identifier: MPL-2.0
-- One review list; audio remains in each original item, before existing FX.
return function(UI,X,invoke,text,color,inside)
local T={active=false,selected={},scroll=0,rows={}}
function T.start(items,skipped)
    T.items=items;T.skipped=skipped;T.project=reaper.EnumProjects(-1,'')
    T.active=true;T.selected={};T.scroll=0;T.anchor=1;T.refresh=nil
end
local function rebuild()
    local changed=reaper.GetProjectStateChangeCount(0)
    if T.refresh==changed and T.was_busy==X.busy and T.filter==UI.filter then return end
    T.refresh=changed;T.was_busy=X.busy;T.filter=UI.filter;T.rows={}
    for _,item in ipairs(T.items or {}) do
        if reaper.ValidatePtr2(T.project,item,'MediaItem*') then
            local ctx=X.context(item)
            if ctx and ctx.state then
                if not X.busy then X.sync_markers(ctx) end
                for index,e in ipairs(ctx.state.plan.events) do
                    if UI.event_visible(e) then
                        local a,b=X.event_interval(ctx,e)
                        local offset=reaper.GetMediaItemInfo_Value(item,'D_POSITION')
                        T.rows[#T.rows+1]={item=item,index=index,e=e,a=offset+a,b=offset+b,
                            id=ctx.state.take_guid..':'..e.bcs_id,name=reaper.GetTakeName(ctx.active)}
                    end
                end
            end
        end
    end
    table.sort(T.rows,function(a,b) if a.a~=b.a then return a.a<b.a end;return a.id<b.id end)
end
function T.focus(row,play)
    assert(not X.busy,'Attendi il lavoro in corso')
    assert(row,'Seleziona un evento nella lista')
    reaper.SelectAllMediaItems(0,false);reaper.SetMediaItemSelected(row.item,true)
    UI.selected={[row.index]=true};UI.anchor=row.index;UI.reveal_index=row.index;UI.refresh=-1
    X.select_event(row.index,play or false)
end
function T.groups()
    local groups,by_item={},{}
    for _,row in ipairs(T.rows) do if T.selected[row.id] then
        local group=by_item[row.item]
        if not group then group={item=row.item,indices={}};by_item[row.item]=group;groups[#groups+1]=group end
        group.indices[row.index]=true
    end end
    return groups
end
function T.action(name)
    assert(T.project==reaper.EnumProjects(-1,''),'Torna al progetto analizzato')
    rebuild()
    if name=='Singolo item' then T.active=false;UI.refresh=-1;return end
    if name=='Filtro' then UI.action('Filtro');T.selected={};rebuild();return end
    if name=='Annulla lavoro' then X.cancel();return end
    assert(not X.busy,'Attendi il lavoro in corso')
    if name=='Tutte' then for _,row in ipairs(T.rows) do T.selected[row.id]=true end
    elseif name=='Includi' or name=='Escludi' then X.include_many(T.groups(),name=='Includi')
    elseif name=='Applica incluse' then
        local items={}
        for _,item in ipairs(T.items or {}) do if reaper.ValidatePtr2(T.project,item,'MediaItem*') then
            local ctx=X.context(item)
            if ctx and ctx.state then
                local a,b=X.view(ctx)
                for _,e in ipairs(ctx.state.plan.events) do
                    if e.start>=a and e['end']<=b and ((e.enabled~=false and e.approved) or e.bcs_applied) then
                        items[#items+1]=item;break
                    end
                end
            end
        end end
        assert(#items>0,'Nessuna correzione inclusa: approva le proposte desiderate')
        X.begin('render',items)
    elseif name=='Ascolta' then
        if reaper.GetPlayState()~=0 then X.stop_preview();reaper.OnStopButton()
        else T.focus(T.rows[T.anchor],true) end
    elseif name=='Undo' or name=='Redo' then X.undo(name=='Redo')
    elseif name=='Dettaglio' then T.focus(T.rows[T.anchor]);T.active=false
    end
    T.refresh=nil
end
function T.step(delta)
    rebuild();if #T.rows==0 then return end
    T.anchor=math.max(1,math.min(#T.rows,(T.anchor or 1)+delta))
    local row=T.rows[T.anchor];T.selected={[row.id]=true};T.reveal=true;T.focus(row)
end
function T.draw(key)
    if T.project~=reaper.EnumProjects(-1,'') then T.active=false;UI.refresh=-1;return true end
    rebuild()
    local clicked=(gfx.mouse_cap&1)==1 and (UI.last_mouse&1)==0;UI.last_mouse=gfx.mouse_cap
    color(.094,.063,.145);gfx.rect(0,0,gfx.w,gfx.h,1);gfx.setfont(1,'Segoe UI',17)
    text(14,12,'NL Breath Click Studio · revisione tracce',.77,.58,1)
    text(14,38,string.format('%d item · %d eventi nel filtro · %d item non supportati',#(T.items or {}),#T.rows,#(T.skipped or {})))
    if #(T.skipped or {})>0 then text(14,62,T.skipped[1]:sub(1,120),.95,.7,.4) end
    local x,y=14,90
    for _,name in ipairs{'Singolo item','Dettaglio','Tutte','Includi','Escludi','Applica incluse','Filtro','Ascolta','Undo','Redo','Annulla lavoro'} do
        local caption=({['Applica incluse']='Applica approvate',Includi='Approva',Escludi='Ignora',Dettaglio='Modifica evento',Tutte='Seleziona tutte'})[name] or name
        local w=math.max(64,#caption*9+18)
        if x+w>gfx.w-14 then x=14;y=y+34 end
        color(.125,.086,.204);gfx.rect(x,y,w,29,1);text(x+8,y+6,caption)
        if clicked and inside(x,y,w,29) and (not X.busy or name=='Annulla lavoro' or name=='Singolo item') then invoke(function()T.action(name)end) end
        x=x+w+6
    end
    local top=y+40;local visible=math.max(1,math.floor((gfx.h-65-top)/27))
    if gfx.mouse_wheel~=0 then T.scroll=T.scroll-math.floor(gfx.mouse_wheel/120)*3;gfx.mouse_wheel=0 end
    if T.reveal then
        if T.anchor<=T.scroll then T.scroll=T.anchor-1
        elseif T.anchor>T.scroll+visible then T.scroll=T.anchor-visible end
        T.reveal=nil
    end
    T.scroll=math.max(0,math.min(T.scroll,math.max(0,#T.rows-visible)))
    for n=1,visible do
        local index=T.scroll+n;local row=T.rows[index];if not row then break end
        local ry=top+(n-1)*27
        if T.selected[row.id] then color(.30,.16,.52);gfx.rect(12,ry,gfx.w-24,25,1) end
        text(18,ry+3,string.format('%s %8.3f–%8.3f  BC%02d  %s · %s · %s',row.e.approved and '[x]' or '[ ]',row.a,row.b,
            row.e.bcs_short or row.index,row.e.kind==1 and 'Click' or 'Respiro',X.event_status(row.e),row.name):sub(1,125))
        if clicked and inside(12,ry,gfx.w-24,27) then
            if (gfx.mouse_cap&4)~=0 then T.selected[row.id]=not T.selected[row.id] or nil
            elseif (gfx.mouse_cap&8)~=0 then
                for j=math.min(T.anchor,index),math.max(T.anchor,index) do T.selected[T.rows[j].id]=true end
            else T.selected={[row.id]=true} end
            T.anchor=index;invoke(function()T.focus(row)end)
        end
    end
    text(14,gfx.h-42,(X.status:match('^[^\r\n]*') or X.status):sub(1,125),.6,.84,.63)
    text(14,gfx.h-20,'Su/Giu: evento · Spazio: ascolta · A/R: includi/escludi · Invio: applica · Dettaglio: modifica bordi')
    if X.busy then gfx.update();return key>=0 and key~=27 end
    if key==30064 then invoke(function()T.step(-1)end)
    elseif key==1685026670 then invoke(function()T.step(1)end)
    elseif key==32 then invoke(function()T.action('Ascolta')end)
    elseif key==97 or key==65 then invoke(function()T.action('Includi')end)
    elseif key==114 or key==82 or key==6579564 then invoke(function()T.action('Escludi')end)
    elseif key==13 then invoke(function()T.action('Applica incluse')end)
    elseif key==26 then invoke(function()T.action('Undo')end)
    elseif key==25 then invoke(function()T.action('Redo')end) end
    gfx.update();return key>=0 and key~=27
end
return T
end
