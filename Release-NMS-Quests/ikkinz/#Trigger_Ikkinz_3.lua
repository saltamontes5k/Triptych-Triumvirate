-- 294597
-- #Trigger_Ikkinz_3
local counter = 0;
local el = nil;

function event_spawn(e)
  counter = tonumber(e.self:GetEntityVariable("counter")) or 0; -- kept across zone restarts

  eq.spawn2(294632, 0, 0, 726, -713, -50, 386); -- NPC: doorman
  eq.spawn2(294632, 0, 0, 659, -213, -50, 120); -- NPC: doorman

  eq.set_timer("checkdoors", 5 * 1000);
end

function event_signal(e)
  if (e.signal == 1) then
    counter = counter + 1;
    e.self:SetEntityVariable("counter", tostring(counter));
    eq.debug("counter is: " .. tostring(counter))
  elseif (e.signal == 9) then
    el = eq.get_entity_list();

    if (not el:IsMobSpawnedByNpcTypeID(294590) and
        not el:IsMobSpawnedByNpcTypeID(294587) and
        not el:IsMobSpawnedByNpcTypeID(294588) and
        not el:IsMobSpawnedByNpcTypeID(294509) and
        not el:IsMobSpawnedByNpcTypeID(294589)) then
      eq.depop_all(294632);
    end
  end

  if (counter == 4) then
    eq.spawn2(294594,0,0,534,-210,-50, 144); -- NPC: Vrex_Xalkak`s_Marauder
  end
end

function event_timer(e)
  if e.timer:find("^enc_") or e.timer:find("^pet_aura_apply_") or e.timer:find("^af_heckle") then return; end -- [Ascendant] global scaling/aura timers are not this script's
  if (e.timer == "checkdoors") then 
    eq.stop_timer(e.timer);

  end
end
