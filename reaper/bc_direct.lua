-- SPDX-License-Identifier: MPL-2.0
-- Sample coordinates always refer to the immutable prepared original. The
-- native renderer receives the full applied set once, never processed audio.
return function(X,H)
local J,check=X.J,H.check
local function clone(value) return J.decode(J.encode(value)) end
local function round(n) return math.floor(n+.5) end
local function same(a,b) return a:gsub('\\','/'):lower()==b:gsub('\\','/'):lower() end
local function path(take) return reaper.GetMediaSourceFileName(reaper.GetMediaItemTake_Source(take),'') end
local function absolute(rel)
    if rel:match('^%a:[/\\]') or rel:sub(1,1)=='/' then return rel end
    return X.project_path()..'/'..rel
end
X.media_path=absolute
-- Rendered outcome is independent of approval, training labels and feedback.
function X.event_status(e)
    if e.bcs_review_conflict then return 'BORDI DA RIVEDERE' end
    if not e.approved and e.decision_source=='user' then return 'ESCLUSO' end
    if e.bcs_declined then return 'INTATTO: SICUREZZA' end
    if e.bcs_bypassed then return 'INTATTO: SCELTA' end
    if e.bcs_applied then return e.bcs_repaired and 'RIPARATO' or 'APPLICATO' end
    if e.approved and e.enabled~=false then return 'DA APPLICARE' end
    return 'DA RIVEDERE'
end
function X.record_outcomes(state,report)
    for _,e in ipairs(state.plan.events) do
        e.bcs_repaired=nil
        for _,op in ipairs(report.operations or {}) do
            if e.kind==op.kind and e.start==op.start and e['end']==op['end'] and (not op.mode or e.mode==op.mode) then
                e.bcs_applied=op.applied==true
                e.bcs_declined=op.declined and (op.note or 'Protezione della voce') or nil
                e.bcs_bypassed=op.bypassed or nil
                e.bcs_render_stale=nil
                local method=op.click_strategy and op.click_strategy.selected
                e.bcs_repaired=op.applied and e.kind==1 and e.repair and e.mode=='attenuate' and (method=='linear' or method=='predictive') or nil
                break
            end
        end
    end
end
local function identity(state)
    return {original_frames=state.frames,edited_frames=state.frames,
        time_map=J.array{{original_start=0,original_end=state.frames,edited_start=0,edited_end=state.frames}}}
end
local function mapping(ctx) return ctx.residual and identity(ctx.state) or ctx.processed and ctx.state.result.map or identity(ctx.state) end
local function forward(map,frame)
    if frame==map.original_frames then return map.edited_frames,false end
    return X.map_frame(map,frame)
end
local function inverse(map,frame,left)
    if frame>=map.edited_frames then return map.original_frames,false end
    if left then for _,s in ipairs(map.time_map) do if frame==s.edited_end then return s.original_end,false end end end
    for _,s in ipairs(map.time_map) do
        if frame>=s.edited_start and frame<s.edited_end then return s.original_start+frame-s.edited_start,false end
    end
    local best=0
    for _,s in ipairs(map.time_map) do if s.edited_end<=frame then best=math.max(best,s.original_end) end end
    return best,true
end
X.inverse_frame=inverse
local legacy_context=X.context
function X.context(item)
    local ctx=legacy_context(item); if not ctx or not ctx.state then return ctx end
    local st=ctx.state
    if st.schema~=2 then
        -- Import P1 preview review, keeping old take versions available to Undo.
        st.schema=2; st.source_path=path(ctx.take); st.rate=1
        st.user_markers=J.array(); st.next_marker=1
        for i=0,reaper.GetNumTakeMarkers(ctx.take)-1 do
            local p,n,c=reaper.GetTakeMarker(ctx.take,i)
            if not n:match('^BC%[') then st.user_markers[#st.user_markers+1]={frame=round((p-st.offset)*st.plan.sample_rate),name=n,color=c} end
        end
        if st.last_result then
            local take=reaper.GetMediaItemTakeByGUID(0,st.last_result.take_guid)
            local link=take and H.get(take,H.LINK)
            local report=link and J.read(absolute(link.report_rel))
            if report then
                local ok,rendered=pcall(J.decode,st.last_result.signature or '')
                check(ok and rendered.events,'La vecchia preview non contiene il piano applicato: scegli la take originale e rianalizza')
                local applied={}
                for _,e in ipairs(rendered.events) do if e.approved and e.enabled then applied[e.bcs_id]=true end end
                st.result={path=path(take),map=report}
                for _,e in ipairs(st.plan.events) do e.bcs_applied=applied[e.bcs_id] or false end
                X.record_outcomes(st,report)
            end
        end
    end
    st.take_guid=H.take_guid(ctx.take) -- split items receive their own native GUID
    ctx.residual=st.residual and same(path(ctx.active),st.residual.path) or false
    ctx.processed=ctx.residual or st.result and same(path(ctx.active),st.result.path) or false
    check(ctx.processed or same(path(ctx.active),st.source_path),'Sorgente sostituita fuori da BreathClick: revisione conservata, analizza una nuova take')
    return ctx
end
function X.state(item) local ctx=X.context(item); return ctx and ctx.state,ctx end
function X.view(ctx)
    local st,sr=ctx.state,ctx.state.plan.sample_rate
    local off=reaper.GetMediaItemTakeInfo_Value(ctx.active,'D_STARTOFFS')
    local rate=reaper.GetMediaItemTakeInfo_Value(ctx.active,'D_PLAYRATE')
    local length=reaper.GetMediaItemInfo_Value(ctx.item,'D_LENGTH')
    local a,b
    if ctx.processed then
        local m=mapping(ctx)
        a=inverse(m,round(off*sr),false); b=inverse(m,round((off+length*rate)*sr),true)
        local v=st.view
        if v and math.abs(off-v.offset)<1/sr and math.abs(length*rate*sr-v.count)<.6 then a,b=v.first,v.last end
    else a=round((off-st.offset)*sr); b=a+round(length*rate*sr) end
    check(a>=0 and b>a and b<=st.frames+1,'Trim fuori dalla copia originale: espandi soltanto entro l\'intervallo analizzato')
    return a,math.min(st.frames,b),rate
end
function X.event_interval(ctx,event)
    local sr=ctx.state.plan.sample_rate
    local offset=reaper.GetMediaItemTakeInfo_Value(ctx.active,'D_STARTOFFS')
    local rate=reaper.GetMediaItemTakeInfo_Value(ctx.active,'D_PLAYRATE')
    local a,b=event.start,event['end']
    if ctx.processed then a=forward(mapping(ctx),a); b=forward(mapping(ctx),b)
    else offset=offset-ctx.state.offset end
    return (a/sr-offset)/rate,(b/sr-offset)/rate
end
local function from_timeline(ctx,time,left)
    local st,sr=ctx.state,ctx.state.plan.sample_rate
    local pos=reaper.GetMediaItemInfo_Value(ctx.item,'D_POSITION')
    local rate=reaper.GetMediaItemTakeInfo_Value(ctx.active,'D_PLAYRATE')
    local off=reaper.GetMediaItemTakeInfo_Value(ctx.active,'D_STARTOFFS')
    local f=round((off+(time-pos)*rate)*sr)
    if ctx.processed then return inverse(mapping(ctx),f,left) end
    return f-round(st.offset*sr)
end
local function short_ids(st)
    st.next_marker=st.next_marker or 1
    for _,e in ipairs(st.plan.events) do
        if not e.bcs_short then e.bcs_short=st.next_marker; st.next_marker=st.next_marker+1 end
    end
end
local function marker_key(name,st)
    local id,edge=name:match('^BC%[([%w%-]+)%]:([AB]) ')
    if id then return id,edge end
    local number; number,edge=name:match('^BC(%d+) ([AB])')
    if number then for _,e in ipairs(st.plan.events) do if e.bcs_short==tonumber(number) then return e.bcs_id,edge end end end
end
local function write_markers(ctx)
    local st,sr=ctx.state,ctx.state.plan.sample_rate; short_ids(st)
    -- All user markers are stored in original source samples and remapped too.
    local conflicts={}
    for _,e in ipairs(st.plan.events) do if e.bcs_review_conflict then conflicts[e.bcs_id]=true end end
    for i=reaper.GetNumTakeMarkers(ctx.take)-1,0,-1 do
        local _,name=reaper.GetTakeMarker(ctx.take,i);local id=marker_key(name,st)
        if not conflicts[id] then reaper.DeleteTakeMarker(ctx.take,i) end
    end
    local map=mapping(ctx)
    for _,m in ipairs(st.user_markers or {}) do
        if not ctx.processed or (m.frame>=0 and m.frame<=st.frames) then
            local f=ctx.processed and forward(map,m.frame) or m.frame
            local position=f/sr+(ctx.processed and 0 or st.offset)
            check(reaper.SetTakeMarker(ctx.take,-1,m.name,position,m.color)>=0,'Marcatore utente non ripristinato')
        end
    end
    for _,e in ipairs(st.plan.events) do
        e.bcs_markers_hidden=e.bcs_applied==true
        if not e.bcs_markers_hidden and not e.bcs_review_conflict and (e.approved or e.decision_source~='user') then
            local a,b=e.start,e['end']
            if ctx.processed then a=forward(map,a); b=forward(map,b) end
            local base=ctx.processed and 0 or st.offset
            local suffix=' '..X.event_status(e):lower()
            local color=reaper.ColorToNative(e.bcs_applied and 80 or 235,e.bcs_applied and 190 or 195,70)|0x1000000
            check(reaper.SetTakeMarker(ctx.take,-1,string.format('BC%02d A',e.bcs_short)..suffix,base+a/sr,color)>=0)
            check(reaper.SetTakeMarker(ctx.take,-1,string.format('BC%02d B',e.bcs_short),base+b/sr,color)>=0)
        end
    end
    st.markers_version=2
    H.put(ctx.take,H.KEY,st)
end
function X.sync_markers(ctx,allow)
    if not ctx.state then return end
    local st,sr=ctx.state,ctx.state.plan.sample_rate; short_ids(st)
    local found,users,duplicates={},J.array(),{}
    ctx.incomplete={}
    local previous_users,matched=st.user_markers or {},{}
    local marker_take=ctx.take~=ctx.active and ctx.take or ctx.active
    local marker_processed=ctx.processed and marker_take==ctx.active
    for i=0,reaper.GetNumTakeMarkers(marker_take)-1 do
        local p,n,c=reaper.GetTakeMarker(marker_take,i); local id,edge=marker_key(n,st)
        if id then found[id]=found[id] or {}; if found[id][edge] then duplicates[id]=true end; found[id][edge]=round((p-(marker_processed and 0 or st.offset))*sr)
        else
            local f=marker_processed and inverse(mapping(ctx),round(p*sr),false) or round((p-st.offset)*sr)
            -- A cue inside a cut maps to a seam. Keep its stable original
            -- anchor if it has not actually moved; inverse(seam) is ambiguous.
            for old_index,old in ipairs(previous_users) do
                local expected=marker_processed and forward(mapping(ctx),old.frame) or old.frame
                if not matched[old_index] and old.name==n and old.color==c and round((p-(marker_processed and 0 or st.offset))*sr)==expected then
                    f=old.frame; matched[old_index]=true; break
                end
            end
            users[#users+1]={frame=f,name=n,color=c}
        end
    end
    if marker_processed then
        for _,old in ipairs(previous_users) do
            if old.frame<0 or old.frame>st.frames then users[#users+1]=old end
        end
    end
    st.user_markers=users
    for _,e in ipairs(st.plan.events) do
        local pair=found[e.bcs_id]
        e.bcs_review_conflict=nil
        if duplicates[e.bcs_id] then e.bcs_review_conflict='Bordo duplicato'
        elseif pair and pair.A and pair.B then
            local expectedA,expectedB=e.start,e['end']
            if marker_processed then expectedA=forward(mapping(ctx),expectedA); expectedB=forward(mapping(ctx),expectedB) end
            -- Do not round-trip collapsed cuts through an ambiguous inverse.
            if pair.A~=expectedA or pair.B~=expectedB then
                local a,b=pair.A,pair.B
                if marker_processed then
                    -- An unmoved edge at a compacted seam keeps its stable
                    -- source anchor; a round trip through inverse loses it.
                    a=pair.A==expectedA and e.start or inverse(mapping(ctx),a,false)
                    b=pair.B==expectedB and e['end'] or inverse(mapping(ctx),b,true)
                end
                if a<0 or b<=a or b>st.frames then e.bcs_review_conflict='Bordi fuori item o invertiti'
                else
                    e.start=a; e['end']=b; e.bcs_edited=true
                    if e.bcs_applied then e.bcs_render_stale=true end
                end
            end
        elseif not pair and e.bcs_applied and e.bcs_markers_hidden then
            -- Applied borders remain in the plan and editable in our waveform;
            -- their intentional absence is not a deleted-marker conflict.
        elseif pair or e.approved or e.bcs_applied or (st.markers_version==2 and e.decision_source~='user') then
            e.bcs_review_conflict='Bordo mancante: usa selezione o Bordi'
        end
        if e.bcs_review_conflict then ctx.incomplete[e.bcs_id]=e.bcs_review_conflict end
    end
end
local function context()
    check(not X.busy,'Attendi o annulla il lavoro corrente')
    local ctx=X.context(); check(ctx and ctx.state,'Analizza prima la take')
    X.view(ctx); X.sync_markers(ctx,true); return ctx
end
function X.review(mutator)
    local ctx=context()
    H.transaction('revisione respiri',{ctx},function()
        mutator(ctx.state,ctx); short_ids(ctx.state)
        write_markers(ctx)
    end)
end
local function selected_events(state,indices,fn)
    local count=0
    for i in pairs(indices) do local e=state.plan.events[i]; if e then fn(e); count=count+1 end end
    check(count>0,'Seleziona un respiro nella lista o con la selezione temporale')
end
local start_render
function X.include(indices,included)
    local ctx=context(); local st=clone(ctx.state); local rendered=false
    selected_events(st,indices,function(e)
        e.approved=included; e.bcs_edited=true; e.decision_source='user'
        if not included then e.bcs_review_conflict=nil;e.bcs_render_stale=nil end
        if not included and e.bcs_applied then e.bcs_applied=false; rendered=true end
        -- An editorial decision never erases a separate explicit human label.
    end)
    if rendered then start_render({ctx},{st},'esclusione editoriale')
    else X.review(function(s) s.plan=st.plan end) end
end
function X.set_mode(indices,mode)
    X.review(function(st) selected_events(st,indices,function(e)
        if e.mode~=mode and not e.bcs_applied then e.bcs_declined=nil;e.bcs_bypassed=nil;e.bcs_repaired=nil end
        if e.bcs_applied and e.mode~=mode then e.bcs_render_stale=true end
        e.mode=mode; e.bcs_edited=true
    end) end)
end
function X.apply_selected(indices,mode)
    local ctx=context(); local st=clone(ctx.state)
    selected_events(st,indices,function(e)
        check(({attenuate=true,silence=true,cut=true,halve=true,repair=true})[mode],'Modo non valido')
        local a,b=X.view(ctx); check(e.start>=a and e['end']<=b,'Intervento oltre il trim: correggi i bordi prima di applicare')
        check(e.kind~=1 or (mode~='cut' and mode~='halve'),'I click non accorciano la durata: usa Ripara click')
        if mode=='repair' then check(e.kind==1,'Seleziona un click');e.repair=true;e.manual_operation=false end
        if e.kind==1 and mode~='repair' then e.repair=false end
        if mode=='halve' then e.keep_fraction=X.settings.keep_fraction or .5 end
        e.mode=mode=='repair' and 'attenuate' or mode; e.approved=true; e.enabled=true; e.bcs_applied=true; e.bcs_edited=true
        e.bcs_declined=nil;e.bcs_bypassed=nil;e.bcs_repaired=nil
        e.event_reduction_db=X.settings.reduction_db; e.fade_ms=X.settings.fade_ms
    end)
    start_render({ctx},{st},mode)
end
function X.add_manual(label,kind)
    local created=H.guid()
    X.review(function(st,ctx)
        local a,b=reaper.GetSet_LoopTimeRange2(0,false,false,0,0,false)
        local pos,len=reaper.GetMediaItemInfo_Value(ctx.item,'D_POSITION'),reaper.GetMediaItemInfo_Value(ctx.item,'D_LENGTH')
        check(a>=pos and b>a and b<=pos+len+1e-9,'Seleziona un intervallo dentro l\'item')
        local first,last=from_timeline(ctx,a,false),from_timeline(ctx,b,true)
        check(last>first,'La selezione cade interamente in una pausa generata')
        st.plan.events[#st.plan.events+1]={kind=kind or 0,repair=kind==1,start=first,['end']=last,mode='attenuate',approved=true,enabled=true,
            state='manual',source='manual',classification='manual',manual_operation=label~='missed_breath' and label~='missed_click',bcs_manual=true,
            decision_source='user',training_eligible=label=='missed_breath' or label=='missed_click',learning_label=label or '',
            fade_ms=X.settings.fade_ms,keep_fraction=.5,bcs_id=created,bcs_edited=true,score=0}
    end)
    return created
end
function X.set_bounds(indices,a,b)
    local ctx=context(); local st=clone(ctx.state); local applied=false;local changed=false
    selected_events(st,indices,function(e)
        local first,last=X.view(ctx)
        check(a>=first and b>a and b<=last,'Bordi fuori dall\'item visibile')
        changed=changed or e.start~=a or e['end']~=b or e.bcs_review_conflict~=nil
        if (e.start~=a or e['end']~=b) and not e.bcs_applied then e.bcs_declined=nil;e.bcs_bypassed=nil;e.bcs_repaired=nil end
        e.start=a; e['end']=b; e.bcs_edited=true; applied=applied or e.bcs_applied
        e.bcs_review_conflict=nil
    end)
    if not changed then return end
    if applied then start_render({ctx},{st},'correzione bordi')
    else X.review(function(s) s.plan=st.plan end) end
end
function X.bounds_from_selection(indices)
    local n=0; for _ in pairs(indices) do n=n+1 end
    check(n==1,'Seleziona un solo respiro per correggerne i bordi')
    local ctx=context(); local a,b=reaper.GetSet_LoopTimeRange2(0,false,false,0,0,false)
    check(b>a,'Trascina una selezione temporale in REAPER')
    X.set_bounds(indices,from_timeline(ctx,a,false),from_timeline(ctx,b,true))
end
function X.label(indices,label)
    local ctx=context(); local st=clone(ctx.state); local render=false
    selected_events(st,indices,function(e)
        local click=label=='click_confirmed' or label=='click_false_positive' or label=='missed_click' or label=='mouth_click_confirmed' or label=='vocal_transient'
        check(label=='editorial_exclusion' or (click and e.kind==1) or (not click and e.kind==0),'Etichetta incompatibile con la categoria selezionata')
        check((label~='missed_breath' and label~='missed_click') or e.bcs_manual or e.source=='manual','Per un mancato crea prima una regione dalla selezione')
        e.state=(label=='false_positive' or label=='click_false_positive' or label=='vocal_transient') and 'rejected' or label=='editorial_exclusion' and 'excluded' or 'confirmed'
        e.learning_label=label; e.training_eligible=label~='editorial_exclusion'; e.decision_source='user'; e.bcs_edited=true
        if label~='editorial_exclusion' then e.manual_operation=false end
        if label=='false_positive' or label=='click_false_positive' or label=='vocal_transient' or label=='editorial_exclusion' then
            e.approved=false; render=render or e.bcs_applied; e.bcs_applied=false
            e.bcs_review_conflict=nil;e.bcs_render_stale=nil
        else e.approved=true; e.enabled=true; e.manual_operation=false end
    end)
    if render then start_render({ctx},{st},'etichetta '..label)
    else X.review(function(s) s.plan=st.plan end) end
end
function X.repair_method(indices,method)
    check(method=='auto' or method=='linear' or method=='predictive' or method=='none','Algoritmo non valido')
    local ctx=context();local st=clone(ctx.state);local applied=false
    selected_events(st,indices,function(e)
        check(e.kind==1,'Seleziona un click')
        if e.repair_method~=method and not e.bcs_applied then e.bcs_declined=nil;e.bcs_bypassed=nil;e.bcs_repaired=nil end
        e.repair_method=method;e.repair=true;e.bcs_edited=true;applied=applied or e.bcs_applied
    end)
    if applied then start_render({ctx},{st},'algoritmo de-click') else X.review(function(s)s.plan=st.plan end) end
end
function X.repair_feedback(indices,unsatisfactory)
    X.review(function(state)
        selected_events(state,indices,function(e)
            e.repair_feedback=unsatisfactory and 'unsatisfactory' or nil
            e.repair_feedback_method=unsatisfactory and (e.repair and (e.repair_method or 'auto') or e.mode or 'attenuate') or nil
        end)
    end)
    X.status='Giudizio salvato; audio e classificazione invariati.'
end
function X.select_event(index,play)
    local ctx=X.context(); local event=ctx and ctx.state and ctx.state.plan.events[index]; check(event,'Seleziona un respiro')
    local pos=reaper.GetMediaItemInfo_Value(ctx.item,'D_POSITION'); local a,b=X.event_interval(ctx,event)
    local length=reaper.GetMediaItemInfo_Value(ctx.item,'D_LENGTH')
    a=math.max(0,math.min(length,a)); b=math.max(a,math.min(length,b))
    reaper.GetSet_LoopTimeRange2(0,true,false,pos+a,pos+b,false)
    reaper.SetEditCurPos(math.max(pos,pos+a-.15),true,false)
    if play then
        X.preview_end=math.min(pos+length,pos+b+.2); X.preview_project=H.project()
        X.preview_repeat=reaper.GetSetRepeatEx(X.preview_project,-1); reaper.GetSetRepeatEx(X.preview_project,0)
        reaper.OnPlayButtonEx(X.preview_project)
    end
end
local function queue(entries,mode,commit,label)
    check(#entries>0,'Seleziona almeno un item audio')
    X.project=H.project(); X.entries=entries; X.index=1; X.mode=mode; X.cancelled=false; X.last_error=nil
    for _,entry in ipairs(entries) do entry.request.direct=true end
    X.on_complete=commit; X.commit_label=label
    X.completion_status=nil
    H.launch(entries[1]); X.busy=true; X.status=mode=='analyze' and 'Analisi in corso...' or 'Aggiornamento della take in corso...'
end
local function state_for(s,entry,plan)
    local old=entry.ctx.state
    if old then
        check(old.source_sha256==entry.result.source_sha256,'Originale cambiato: revisione conservata')
        H.merge_review(plan,old,old.offset,old.frames)
        for _,e in ipairs(plan.events) do if e.enabled==false then e.approved=false end end
        old.plan=plan; short_ids(old); return old
    end
    local st={schema=2,take_guid=s.take_guid,source_path=s.sorgente,source_sha256=entry.result.source_sha256,
        offset=s.off,rate=s.rate,length=s.len,frames=entry.result.frames,prepared_rel=H.relative(entry.result.prepared,entry.root),
        plan=plan,user_markers=J.array(),next_marker=1}
    for _,e in ipairs(plan.events) do
        e.bcs_id=H.guid(); e.approved=H.automatic_approval(e); e.training_eligible=false; e.decision_source='automatic'
    end
    for i=0,reaper.GetNumTakeMarkers(s.take)-1 do
        local p,n,c=reaper.GetTakeMarker(s.take,i)
        st.user_markers[#st.user_markers+1]={frame=round((p-st.offset)*plan.sample_rate),name=n,color=c}
    end
    short_ids(st); return st
end
local function commit_analysis(entries)
    local contexts={};local breaths,clicks=0,0
    for _,entry in ipairs(entries) do
        local plan,err=J.read(entry.result.plan); check(plan,err)
        entry.ctx.state=state_for(entry.snapshot,entry,plan); contexts[#contexts+1]=entry.ctx
        for _,e in ipairs(entry.ctx.state.plan.events) do
            if e.kind==1 then clicks=clicks+1 else breaths=breaths+1 end
        end
    end
    H.transaction('analisi e marcatori',contexts,function()
        for _,ctx in ipairs(contexts) do write_markers(ctx) end
    end)
    X.completion_status=string.format('Analisi: %d item, %d respiri, %d click. Originali intatti.',#contexts,breaths,clicks)
end
local function validate_chunk(entry)
    local ok,chunk=reaper.GetItemStateChunk(entry.snapshot.item,'',false)
    check(ok and chunk==entry.snapshot.chunk_originale,'Item, FX o revisione cambiati durante il render: risultato non applicato')
end
local function install_source(ctx,sourcepath,processed,first,last,rate)
    local st,sr=ctx.state,ctx.state.plan.sample_rate
    local source=reaper.PCM_Source_CreateFromFile(sourcepath); check(source,'Sorgente non apribile')
    local previous=reaper.GetMediaItemTake_Source(ctx.take)
    if not reaper.SetMediaItemTake_Source(ctx.take,source) then reaper.PCM_Source_Destroy(source); error('Sostituzione sorgente fallita',0) end
    -- REAPER explicitly leaves the replaced PCM_source owned by the caller.
    -- Release only a detached source, never one referenced by another take.
    local referenced=false
    if previous then
        local p=0
        while true do
            local project=reaper.EnumProjects(p,''); if not project then break end
            for i=0,reaper.CountMediaItems(project)-1 do
                local item=reaper.GetMediaItem(project,i)
                for t=0,reaper.CountTakes(item)-1 do
                    if reaper.GetMediaItemTake_Source(reaper.GetTake(item,t))==previous then referenced=true end
                end
            end
            p=p+1
        end
        if not referenced then reaper.PCM_Source_Destroy(previous) end
    end
    ctx.active=ctx.take; ctx.processed=processed; reaper.SetActiveTake(ctx.take)
    local a,b=first,last
    if processed then a=forward(mapping(ctx),a); b=forward(mapping(ctx),b) end
    check(b>a,'L\'intervento eliminerebbe l\'intero item visibile')
    local off=(processed and 0 or st.offset)+a/sr
    check(reaper.SetMediaItemTakeInfo_Value(ctx.take,'D_STARTOFFS',off))
    check(reaper.SetMediaItemTakeInfo_Value(ctx.take,'D_PLAYRATE',rate))
    check(reaper.SetMediaItemInfo_Value(ctx.item,'D_LENGTH',(b-a)/(sr*rate)))
    st.view={first=first,last=last,offset=off,count=b-a}
    write_markers(ctx)
    X.watch_waveform(ctx.item)
    reaper.UpdateItemInProject(ctx.item)
end
local function commit_render(entries)
    local contexts={};local declined=0
    for _,entry in ipairs(entries) do
        validate_chunk(entry)
        local report,err=J.read(entry.result.report); check(report,err)
        check(report.rejected_events==0 and report.edited_frames>0,'Il motore ha rifiutato il piano: take conservata')
        X.record_outcomes(entry.next_state,report)
        -- A declined auto repair remains a proposal, never a training decision.
        if (report.declined_events or 0)>0 then entry.next_state.signature=nil end
        declined=declined+(report.declined_events or 0)
        entry.next_state.result={path=entry.result.output,map=report}
        contexts[#contexts+1]=entry.ctx
    end
    H.transaction(X.commit_label or 'applica respiro',contexts,function()
        for _,entry in ipairs(entries) do
            entry.ctx.state=entry.next_state;entry.ctx.residual=false;entry.ctx.state.residual=nil
            install_source(entry.ctx,entry.result.output,true,entry.first,entry.last,entry.rate)
        end
    end)
    if declined>0 then X.completion_status=string.format('%d click conservati: previsione incerta. Altri interventi applicati; confronta le alternative in anteprima.',declined) end
end
local function validate_render_regions(ctx,st)
    local first,last=X.view(ctx)
    for _,e in ipairs(st.plan.events) do if e.bcs_applied then
        check(not e.bcs_review_conflict,string.format('BC%02d: %s. Rivedi solo questi bordi.',e.bcs_short or 0,e.bcs_review_conflict or ''))
        if e.bcs_render_stale then check(e.start>=first and e['end']<=last,'Bordi modificati oltre il trim: rivedi l\'intervento interessato') end
    end end
end
start_render=function(contexts,states,label,skip_unchanged)
    local entries={}; local root=X.project_path()
    for i,ctx in ipairs(contexts) do
        local s=H.snapshot(ctx.item); local st=states[i]; local a,b,rate=X.view(ctx)
        validate_render_regions(ctx,st)
        local plan=clone(st.plan)
        plan.source=absolute(st.prepared_rel); plan.source_relative=''
        plan.preserve_duration=(st.timing or 'compact')=='sync'
        for _,e in ipairs(plan.events) do
            e.approved=e.bcs_applied==true; e.enabled=e.approved
            e.repair_feedback=nil;e.repair_feedback_method=nil -- metadata must not trigger another render
            -- Adapter IDs, source anchors and observed outcomes never affect
            -- DSP. Marker synchronization may add them after the first render.
            for key in pairs(e) do if type(key)=='string' and key:sub(1,4)=='bcs_' then e[key]=nil end end
        end
        local signature=J.encode(plan)
        if st.signature==signature then
            check(skip_unchanged,'Questo intervento e\' gia\' applicato; nessun secondo passaggio')
        else
            local folder=H.new_job(root);st.signature=signature
            local planpath=folder..'/applied.json'; check(J.write(planpath,plan))
            entries[#entries+1]={snapshot=s,ctx=ctx,next_state=st,root=root,folder=folder,first=a,last=b,rate=rate,
                request={mode='render',exe=X.engine(),source=st.source_path,source_sha256=st.source_sha256,prepared=plan.source,plan=planpath}}
        end
    end
    if #entries==0 then X.status='Nessun nuovo intervento da applicare.';return end
    queue(entries,'render',commit_render,label)
end
function X.begin(mode,items)
    check(not X.busy and reaper.GetPlayState()==0,'Ferma il trasporto e attendi il worker')
    local root=X.project_path(); local entries,contexts,states={},{},{}
    for _,item in ipairs(items) do
        local ctx=X.context(item); local s=H.snapshot(item)
        if mode=='render' then
            check(ctx and ctx.state,'Analizza prima la take')
            X.sync_markers(ctx); local st=clone(ctx.state); local a,b=X.view(ctx)
            for _,e in ipairs(st.plan.events) do
                if e.start>=a and e['end']<=b then
                    local applied=e.approved and e.enabled or false
                    if applied or e.bcs_applied then e.bcs_applied=applied;e.bcs_edited=true end
                    if applied then e.event_reduction_db=e.event_reduction_db or X.settings.reduction_db end
                end
            end
            contexts[#contexts+1]=ctx; states[#states+1]=st
        else
            check(mode=='analyze','Modo non valido')
            if ctx.state then X.sync_markers(ctx); X.view(ctx) end
            local st=ctx.state; local folder=H.new_job(root)
            local request={mode='analyze',exe=X.engine(),source=st and st.source_path or s.sorgente,
                offset=s.off,duration=s.len*s.rate,detector=X.settings.detector,reduction_db=X.settings.reduction_db,fade_ms=X.settings.fade_ms}
            if st then request.prepared=absolute(st.prepared_rel); request.source_sha256=st.source_sha256 end
            request.detect_breath=X.settings.detect_breath~=false
            request.detect_clicks=X.settings.detect_clicks==true
            request.detect_clips=X.settings.detect_clips==true
            request.detect_plosives=X.settings.detect_plosives==true
            request.click_sensitivity=X.settings.click_sensitivity or .5
            if X.settings.profile_active then request.profile=X.settings.profile_path end
            if X.settings.click_profile_active then request.click_profile=X.settings.click_profile_path end
            entries[#entries+1]={snapshot=s,ctx=ctx,root=root,folder=folder,request=request}
        end
    end
    if mode=='render' then start_render(contexts,states,'applica batch',true) else queue(entries,mode,commit_analysis) end
end
-- Native track enumeration, with the same source/FX preflight as single items.
-- Unsupported items are reported, never consolidated or rendered from a mix.
function X.track_items()
    check(not X.busy,'Attendi il lavoro in corso')
    local items,skipped={},{}
    for t=0,reaper.CountSelectedTracks(0)-1 do
        local track=reaper.GetSelectedTrack(0,t)
        for n=0,reaper.CountTrackMediaItems(track)-1 do
            local item=reaper.GetTrackMediaItem(track,n)
            local ok,reason=pcall(H.snapshot,item)
            if ok then items[#items+1]=item
            else skipped[#skipped+1]=string.format('Traccia %d, item %d: %s',t+1,n+1,tostring(reason)) end
        end
    end
    check(#items>0,'Nessun item audio supportato sulle tracce selezionate. '..table.concat(skipped,'; '))
    return items,skipped
end
function X.include_many(groups,included)
    check(not X.busy,'Attendi il lavoro in corso')
    local contexts,states={},{};local render=false
    for _,group in ipairs(groups) do
        local ctx=X.context(group.item);check(ctx and ctx.state,'Analizza prima gli item')
        X.view(ctx);X.sync_markers(ctx,true)
        local st=clone(ctx.state)
        selected_events(st,group.indices,function(e)
            e.approved=included;e.enabled=included;e.bcs_edited=true;e.decision_source='user'
            if not included then
                e.bcs_review_conflict=nil;e.bcs_render_stale=nil
                if e.bcs_applied then e.bcs_applied=false;render=true end
            end
        end)
        contexts[#contexts+1]=ctx;states[#states+1]=st
    end
    check(#contexts>0,'Seleziona gli eventi nella lista')
    if render then start_render(contexts,states,'esclusione multipla',true)
    else H.transaction('revisione multipla',contexts,function()
        for i,ctx in ipairs(contexts) do ctx.state=states[i];write_markers(ctx) end
    end) end
end
function X.set_timing(mode)
    check(mode=='compact' or mode=='sync','Modalita\' temporale non valida')
    local ctx=context(); local st=clone(ctx.state); st.timing=mode
    if st.result then start_render({ctx},{st},mode=='sync' and 'mantieni sincronizzazione' or 'compatta voce')
    else X.review(function(s) s.timing=mode end) end
end
function X.compare(processed)
    check(not X.busy,'Attendi il worker'); X.stop_preview()
    local ctx=context(); check(ctx.state.result,'Nessun intervento applicato')
    if processed then
        validate_render_regions(ctx,ctx.state)
        for _,e in ipairs(ctx.state.plan.events) do if e.bcs_applied and e.bcs_render_stale then
            start_render({ctx},{clone(ctx.state)},'aggiorna regioni modificate');return
        end end
    end
    if ctx.processed==processed and not ctx.residual then return end
    local a,b,rate=X.view(ctx)
    H.transaction(processed and 'ascolta Elaborato' or 'ascolta Originale',{ctx},function()
        ctx.residual=false
        install_source(ctx,processed and ctx.state.result.path or ctx.state.source_path,processed,a,b,rate)
    end)
end
function X.difference()
    check(not X.busy and reaper.GetPlayState()==0,'Ferma il trasporto e attendi il worker')
    local ctx=context();check(ctx.state.result,'Applica prima un intervento')
    validate_render_regions(ctx,ctx.state)
    local root=X.project_path();local folder=H.new_job(root);local st=clone(ctx.state);local plan=clone(st.plan)
    local a,b,rate=X.view(ctx)
    plan.source=absolute(st.prepared_rel);plan.source_relative='';plan.preserve_duration=(st.timing or 'compact')=='sync'
    for _,e in ipairs(plan.events) do e.approved=e.bcs_applied==true;e.enabled=e.approved end
    local planpath=folder..'/difference.json';check(J.write(planpath,plan))
    local entry={snapshot=H.snapshot(ctx.item),ctx=ctx,folder=folder,root=root,
        request={mode='difference',exe=X.engine(),source=st.source_path,source_sha256=st.source_sha256,prepared=plan.source,plan=planpath}}
    queue({entry},'difference',function(entries)
        validate_chunk(entries[1])
        H.transaction('ascolta solo rimosso',{ctx},function()
            ctx.state=st;st.residual={path=entries[1].result.output};ctx.residual=true
            install_source(ctx,st.residual.path,true,a,b,rate)
        end)
        X.status='SOLO RIMOSSO: differenza allineata all originale; Originale/Elaborato per tornare'
    end)
end
function X.learning_plan(ctx)
    X.sync_markers(ctx,true)
    local st=ctx.state;local plan=clone(st.plan);local events=J.array();local skipped=0
    plan.source=st.source_path;plan.source_relative='';plan.source_sha256=st.source_sha256
    for _,e in ipairs(plan.events) do
        if e.bcs_review_conflict then
            if e.training_eligible then skipped=skipped+1 end
        else
            e.start=e.start+round(st.offset*plan.sample_rate);e['end']=e['end']+round(st.offset*plan.sample_rate)
            events[#events+1]=e
        end
    end
    plan.events=events
    return plan,skipped
end
function X.export_or_train(train,kind)
    kind=kind or 'breath'
    check(kind=='breath' or kind=='click','Categoria profilo non valida')
    check(not X.busy,'Attendi il worker')
    local root=X.project_path(); local folder=H.new_job(root); local plans=J.array(); local skipped=0
    local items=train and X.selected_items() or {reaper.GetSelectedMediaItem(0,0)}
    for _,item in ipairs(items) do
        local ctx=X.context(item); local st=ctx and ctx.state
        if st then
            local plan,count=X.learning_plan(ctx);skipped=skipped+count
            local f=folder..'/labels_'..(#plans+1)..'.json'; check(J.write(f,plan)); plans[#plans+1]=f
        end
    end
    check(#plans>0,'Seleziona item analizzati con etichette esplicite')
    local output
    if train then
        output=folder..(kind=='click' and '/personal_click_profile.ini' or '/personal_profile.ini')
    else output=folder..'/labels.bcnstudio.json' end
    local entry={folder=folder,request={mode=train and 'profile-train' or 'labels-export',exe=X.engine(),plans=plans,output=output,kind=kind},
        snapshot=H.snapshot(items[1])}
    queue({entry},'learning',function()
        if train then
            -- Automazione: il profilo appena creato si attiva subito, cosi'
            -- ogni analisi successiva lo ricarica da sola senza passi manuali.
            if kind=='click' then X.settings.click_profile_path=output;X.settings.click_profile_active=true
            else X.settings.profile_path=output; X.settings.profile_active=true end
            X.save_settings()
        end
        X.status=train and ('Profilo validato e attivato: '..output..'. Verra\' ricaricato automaticamente alle prossime analisi.') or ('Sessione etichette standalone: '..output)
        if skipped>0 then X.status=X.status..string.format('; %d esempi con bordi ambigui esclusi dal file, da rivedere nel progetto',skipped) end
    end)
end
function X.profile(kind)
    local path=kind=='click' and 'click_profile_path' or 'profile_path'
    local active=kind=='click' and 'click_profile_active' or 'profile_active'
    if X.settings[path] and reaper.file_exists(X.settings[path]) then
        X.settings[active]=not X.settings[active]; X.save_settings()
        X.status=(kind=='click' and 'Profilo click: ' or 'Profilo respiri: ')..(X.settings[active] and 'attivo nelle prossime analisi' or 'disattivato')
    else X.choose_profile(kind) end
end
function X.choose_profile(kind)
    local path=kind=='click' and 'click_profile_path' or 'profile_path'
    local active=kind=='click' and 'click_profile_active' or 'profile_active'
    local ok,p=reaper.GetUserFileNameForRead(X.settings[path] or '',kind=='click' and 'Apri profilo click (.ini)' or 'Apri profilo respiri (.ini)','ini')
    if ok then X.settings[path]=p; X.settings[active]=true; X.save_settings() end
end
-- Replacing a PCM source invalidates REAPER's arrange peaks. UpdateArrange
-- alone does not build the new cache. Build only these sources, incrementally;
-- also watch native Undo/Redo, without rebuilding other tracks or changing prefs.
local wave_items,wave_jobs={},{}
function X.watch_waveform(item)
    wave_items[item]=false
end
function X.ensure_waveform(item)
    if wave_items[item]==nil then wave_items[item]=false end
end
function X.peaks_pending()
    if next(wave_jobs) then return true end
    for _,source in pairs(wave_items) do if not source then return true end end
    return false
end
function X.close_waveforms()
    for _,job in pairs(wave_jobs) do
        if job.started and reaper.ValidatePtr(job.source,'PCM_source*') then
            reaper.PCM_Source_BuildPeaks(job.source,2)
        end
    end
    wave_items={};wave_jobs={}
end
local function tick_peaks()
    -- Invalidating items during a worker changes the snapshot being validated.
    if X.busy or not reaper.PCM_Source_BuildPeaks then return end
    for item,last in pairs(wave_items) do
        if not reaper.ValidatePtr(item,'MediaItem*') then wave_items[item]=nil;wave_jobs[item]=nil
        else
            local take=reaper.GetActiveTake(item)
            local source=take and reaper.GetMediaItemTake_Source(take)
            local filename=source and reaper.GetMediaSourceFileName(source,'')
            if source and (not last or source~=last.source or filename~=last.path) then
                wave_items[item]={source=source,path=filename};wave_jobs[item]={source=source,path=filename,started=false}
                if reaper.MarkTrackItemsDirty then reaper.MarkTrackItemsDirty(reaper.GetMediaItemTrack(item),item) end
            end
        end
    end
    local deadline=reaper.time_precise()+.008
    for item,job in pairs(wave_jobs) do
        -- Undo or A/B can destroy the previous source: never touch its pointer.
        if not wave_items[item] or wave_items[item].source~=job.source or wave_items[item].path~=job.path then wave_jobs[item]=nil
        else
            local was_started=job.started
            local more=reaper.PCM_Source_BuildPeaks(job.source,was_started and 1 or 0)
            job.started=true
            if more==0 then
                if was_started then reaper.PCM_Source_BuildPeaks(job.source,2) end
                wave_jobs[item]=nil
                if reaper.MarkTrackItemsDirty then reaper.MarkTrackItemsDirty(reaper.GetMediaItemTrack(item),item) end
                reaper.UpdateItemInProject(item);reaper.UpdateArrange()
            end
        end
        if reaper.time_precise()>=deadline then break end
    end
end
local worker_tick=X.tick
function X.tick() worker_tick();tick_peaks() end
local native_undo=X.undo
function X.undo(redo)
    native_undo(redo)
    for item in pairs(wave_items) do wave_items[item]=false end
    tick_peaks()
end
X.direct=true
end
