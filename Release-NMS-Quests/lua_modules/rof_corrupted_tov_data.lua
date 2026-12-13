local layout = require("rof_corrupted_tov_layout")

local spec = {
    corrupted_tov=true, template=921180, name="Corrupted Temple of Veeshan",
    zone=124, version=31, prior={}, contact_zone=120, return_zone=120,
    contact=304125170, crystal=244, public_marker="corrupted_tov:western_custodian",
    entry_point=layout.entry, return_point=layout.public_return,
    custodian=layout.custodian, crystal_pad=layout.crystal, events={},
}

-- The phase sizes and reserve formations are project-authored. Each room owns its
-- own genuine terminal NPC, event receipt, lockout, and cache.
local rooms = {
    {"Aaryonar","Aaryonar",{2,3},"The high watch is heading toward the crossing.","The eastern reserve is approaching."},
    {"Cekenar","Cekenar",{3,2},"Hold the end of the passage.","Clear the wing guards before they gather again."},
    {"Dagarn the Destroyer","Dagarn_the_Destroyer",{2,4},"The first watch is clearing the landing.","A heavier line is coming down the passage."},
    {"Jorlleag","Jorlleag",{1,3,2},"Intercept the scout.","The watch answered the signal.","Their rear guard has arrived."},
    {"Lady Mirenilla","Lady_Mirenilla",{2,2,2},"The outer attendants are moving first.","The center line is changing places.","Clear the last watch in the room."},
    {"Lady Nevederia","Lady_Nevederia",{3,4},"Pull the patrol away from the gallery.","The gallery reserve is approaching."},
    {"Lord Feshlak","Lord_Feshlak",{2,1,3},"The side passage is under guard.","The gatekeeper has stepped forward.","The gatekeeper's reserve is coming through."},
    {"Lord Koi\096Doken","Lord_Koi\096Doken",{1,4},"Watch for the lead sentry.","The main company is coming up behind it."},
    {"Lord Kreizenn","Lord_Kreizenn",{4,2},"The entire front watch is approaching.","The rear watch is leaving its post."},
    {"Lord Vyemm","Lord_Vyemm",{3,3},"Cut off the first company before it reaches the hall.","The inner watch is following it."},
    {"Sevalak","Sevalak",{1,2,2},"The outer patrol has spotted us.","The next watch is leaving the alcove.","The inner watch is coming down the passage."},
    {"Zlexak","Zlexak",{2,3,1},"The passage patrol is advancing.","The hall watch is approaching.","The last sentinel has stepped forward."},
    {"Vulak\096Aerr","Vulak\096Aerr",{4,6,5},"Hold the approach against the advance company.","The heavy reserve has entered the final court.","The last watch is moving to reinforce the champion."},
}

for i, row in ipairs(rooms) do
    local name, room, waves = row[1],layout.rooms[row[2]],row[3]
    local actor = 304125100+(i-1)*5
    spec.events[i] = {id=304125000+i,name=name,lockout=name .. " Victory",
        boss=actor,guard=actor+1,guide=actor+2,cache=actor+3,guard_second=actor+4,
        guide_spawn=actor+200,guide_pad=room.guide,cache_pad=room.cache,pads=room.pads,
        waves=waves,orders={row[4],row[5],row[6]}}
end
local vulak = spec.events[13]
vulak.achievement=2012449
vulak.component=2012449
vulak.currency=true

return spec
