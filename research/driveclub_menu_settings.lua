local settings = {devices=0, layout=0, gear1=0, gear2=0}
local russian
local function text(en,ru)
  return russian and ru or en
end
local layouts
local padSeat,padOptions
local settingsPage = "x_split_screen.settings"
local editing
local initialized, captureSeat, captureAction
local overrides = {{},{}}
local actionCount = 15

local function native(command, ...)
  return print("DCSplitMenu." .. command, ...)
end

local function loadSettings()
  if initialized then return end
  russian=native("russian")==true
  layouts={"WASD",text("Arrow keys","Стрелки")}
  for seat=1,2 do
    local field="name"..seat
    settings[field]=text("Player ","Игрок ")..seat
    local saved=native("read",field)
    if saved and string.sub(saved,1,1)=="@" then settings[field]=string.sub(saved,2) end
    local packed=native("read","keys"..seat) or ""
    local index=0
    for token in string.gmatch(packed,"[^,]+") do
      local code=tonumber(token)
      if index>=actionCount or not code or code< -1 or code>511 then break end
      overrides[seat][index]=code
      native("key_set",seat,index,code)
      index=index+1
    end
  end
  for field,limit in pairs({devices=4,layout=1,gear1=1,gear2=1}) do
    local value=tonumber((native("read",field)))
    if value and value==math.floor(value) and value>=0 and value<=limit then settings[field]=value end
  end
  native("bindings",settings.devices,settings.layout)
  local pair=native("read","pad_pair") or ""
  local first,second=string.match(pair,"^([%w%-]+)|([%w%-]+)$")
  if first and second then native("pad_pair",first,second) end
  initialized=true
end

local function readPads()
  native("pad_scan")
  local list={{key="keyboard",name=text("Keyboard","Клавиатура")}}
  local counts={}
  for slot=0,7 do
    local key,name=native("pad_entry",slot)
    if key then
      table.insert(list,{key=key,name=name,slot=slot})
      counts[name]=(counts[name] or 0)+1
    end
  end
  for _,p in ipairs(list) do
    if p.slot and counts[p.name]>1 then p.name=p.name.." #"..(p.slot+1) end
  end
  return list
end

local function showDevices()
  native("bindings",settings.devices,settings.layout)
  local list=readPads()
  for seat=1,2 do
    local current=native("pad_current",seat)
    local label=text("Disconnected","Отключено")
    for _,p in ipairs(list) do if p.key==current then label=p.name end end
    native("label","pad"..seat,label)
  end
end

local function refresh()
  native("label","name1",settings.name1)
  native("label","name2",settings.name2)
  native("label","devices",text("Select for each player","Выбрать для каждого игрока"))
  native("label","layout",layouts[settings.layout+1])
  local keyboard=layouts[settings.layout+1]
  for _,row in ipairs(overrides) do
    for _,key in pairs(row) do
      if key~=0 then keyboard=text("Custom layout","Своя раскладка"); break end
    end
  end
  local gears={}
  for seat=1,2 do
    local field="gear"..seat
    gears[seat]=settings[field]==1 and text("Manual","Механика") or text("Automatic","Автомат")
    native("label",field,gears[seat])
  end
  native("label","gearboxes",table.concat(gears," / "))
  native("label","keyboard",keyboard)
  native("label","keyswho1",settings.name1)
  native("label","keyswho2",settings.name2)
end

local function refreshKeys(seat)
  for i=0,actionCount-1 do native("label","binding"..i,native("key_label",seat,i)) end
end

local function bindKey(seat,action,code)
  local previous=native("effective_key",seat,action)
  if previous==code then return true end
  local row={}
  for i=0,actionCount-1 do
    local key=overrides[seat][i] or 0
    if i==action then key=code
    elseif native("effective_key",seat,i)==code then key=previous>0 and previous or -1 end
    row[i+1]=key
  end
  if not native("save","keys"..seat,table.concat(row,",")) then return false end
  for i=0,actionCount-1 do
    overrides[seat][i]=row[i+1]
    native("key_set",seat,i,row[i+1])
  end
  return true
end

local function updateEditor()
  if captureSeat then
    local code=native("capture_poll")
    if not code then return end
    local seat=captureSeat
    if code>0 and not bindKey(seat,captureAction,code) then
      native("label","capture",text("Could not save settings. Esc to go back","Не удалось сохранить настройки. Esc — назад"))
      native("capture_begin")
      return
    end
    captureSeat=nil
    refresh()
    refreshKeys(seat)
    Selector.PopToPage("x_split_screen.keys"..seat)
    return
  end
  if not editing then return end
  local text = native("poll")
  if text == nil then return end
  if type(text) == "string" then
    text = string.match(text,"^%s*(.-)%s*$")
    local _,length = string.gsub(text,"[^\128-\191]","")
    if length<=24 and not string.find(text,"%c") then
      local name=text=="" and ((russian and "Игрок " or "Player ")..string.sub(editing,-1)) or text
      if native("save",editing,"@"..name) then settings[editing]=name end
    end
  end
  editing=nil
  refresh()
  Selector.PopToPage(settingsPage)
end

local function handlePage(page,status)
  loadSettings()
  if page=="x_split_screen.setup" then
    refresh()
    assert(native("freeplay"),"Split Screen menu unavailable for this build")
  elseif page=="x_split_screen.devices" then
    showDevices()
  elseif string.match(page,"^x_split_pad%.seat[12]$") then
    padSeat=tonumber(string.sub(page,-1))
    padOptions=readPads()
    for i,p in ipairs(padOptions) do native("label","option"..(i-1),p.name) end
    Selector.PopToPage("x_split_screen.devices")
    Selector.PushPage("x_split_pad.list"..(#padOptions-1))
  elseif string.match(page,"^x_split_pad%.pick%d+$") then
    local selected=padOptions and padOptions[1+tonumber(string.match(page,"%d+$"))]
    for _,p in ipairs(readPads()) do
      if selected and p.key==selected.key then
        local keys={native("pad_current",1),native("pad_current",2)}
        local other=3-padSeat
        if p.key~="keyboard" and keys[other]==p.key then keys[other]=keys[padSeat] end
        keys[padSeat]=p.key
        if native("save","pad_pair",keys[1].."|"..keys[2]) then native("pad_pair",keys[1],keys[2]) end
        break
      end
    end
    showDevices()
    Selector.PopToPage("x_split_screen.devices")
  elseif page==settingsPage or page=="x_split_screen.gearboxes" or page=="x_split_screen.keyboard" then
    refresh()
  elseif page=="x_split_screen.garage1" or page=="x_split_screen.garage2" then
    native("garage",string.sub(page,-1))
  elseif page=="x_split_screen.reselect" then
    Selector.PopToPage("x_freeplay.details")
    Selector.PushPage("x_split_screen.garage1")
  elseif page=="x_split_screen.start" then
    native("bindings",tostring(settings.devices),tostring(settings.layout))
    native("gearboxes",settings.gear1,settings.gear2)
    assert(native("start_mode"),"Split Screen initialization failed")
    rawset(_G,"DCSplitScreenRace",{names={settings.name1,settings.name2},manual={settings.gear1==1,settings.gear2==1},laps=1,rain="",retail=true})
    native("name","name1",settings.name1)
    native("name","name2",settings.name2)
    assert(native("launch_event"),"Could not start the selected race")
  else
    local seat,action=string.match(page,"^x_split_bind%.p([12])%.(%d+)$")
    if seat then
      if native("capture_begin") then
        captureSeat,captureAction=tonumber(seat),tonumber(action)
        native("label","capture",text("Esc to cancel","Esc — отмена"))
      else Selector.PopToPage("x_split_screen.keys"..seat) end
      return
    end
    seat=string.match(page,"^x_split_screen%.keys([12])$")
    if seat then refreshKeys(tonumber(seat)); return end
    local key,choice=string.match(page,"^x_split_pick%.(%w+)%.(%d+)$")
    if key=="gear1" or key=="gear2" then
      if native("save",key,choice) then settings[key]=tonumber(choice) end
      refresh()
      Selector.PopToPage("x_split_screen.gearboxes")
      return
    end
    if key and (key=="devices" or key=="layout") then
      if native("save",key,choice) then settings[key]=tonumber(choice) end
      native("bindings",settings.devices,settings.layout)
      refresh()
      Selector.PopToPage(key=="layout" and "x_split_screen.keyboard" or settingsPage)
      return
    end
    key=string.match(page,"^x_split_screen%.edit_(name[12])$")
    if key then
      local n=string.sub(key,-1)
      if native("open",text("Player "..n.." name","Имя игрока "..n),settings[key]) then
        editing=key
      else
        Selector.PopToPage(settingsPage)
      end
    end
  end
end
local function leavePage(page)
  if captureSeat then
    native("capture_end")
    captureSeat=nil
  end
end
return handlePage,updateEditor,leavePage
