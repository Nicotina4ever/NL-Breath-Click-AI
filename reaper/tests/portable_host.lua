-- SPDX-License-Identifier: MPL-2.0
-- One process-bound dispatcher for the sacrificial portable only. Each request
-- runs as a separate ReaScript instance, preserving its own defer/atexit state.
local here=debug.getinfo(1,'S').source:sub(2):match('^(.*)[/\\]')
local J=dofile(here..'/../bc_json.lua')
local resource=reaper.GetResourcePath():gsub('\\','/')
assert(resource:lower():match('/build/reaper_sandbox/portable$'),'Test portable required')
local root=resource:match('^(.*)/portable$')
local repo=here:match('^(.*)/reaper/tests$') or here:match('^(.*)\\reaper\\tests$')
assert(repo,'Cannot locate test source directory')
repo=repo:gsub('\\','/')
local requests=root..'/host_requests'
assert(reaper.RecursiveCreateDirectory(requests,0)~=0)
local window=tostring(reaper.GetMainHwnd())
assert(J.write(root..'/host.json',{protocol=1,resource=resource,main_window=window}))
local function allowed(path)
    path=path:gsub('\\','/')
    return not path:find('/%.%./') and (path:sub(1,#root+1):lower()==(root..'/'):lower() or
        path:sub(1,#repo+8):lower()==(repo..'/reaper/'):lower())
end
local last=0
local function poll()
    if reaper.time_precise()-last>.1 then
        last=reaper.time_precise()
        reaper.EnumerateFiles(requests,-1) -- Refresh REAPER's directory cache.
        local names={};local i=0
        while true do local name=reaper.EnumerateFiles(requests,i);if not name then break end;i=i+1
            if name:match('^[%x%-]+%.request%.json$')then names[#names+1]=name end
        end
        for _,name in ipairs(names)do
            local path=requests..'/'..name
            local request=J.read(path)
            if request and os.rename(path,path..'.received')then
                local ok,err=xpcall(function()
                    assert(type(request.script)=='string' and allowed(request.script),'Request outside test/source perimeter')
                    local action=reaper.AddRemoveReaScript(true,0,request.script,true)
                    assert(action~=0,'Cannot register requested ReaScript')
                    reaper.Main_OnCommand(action,0)
                end,debug.traceback)
                assert(J.write(requests..'/'..name:gsub('%.request%.json$','.result.json'),
                    {status=ok and 'dispatched' or 'initialization_failed',error=ok and '' or tostring(err),main_window=window}))
            end
        end
    end
    reaper.defer(poll)
end
reaper.defer(poll)
