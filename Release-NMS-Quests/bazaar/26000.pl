# Id-keyed memory hail mob -- npc_types 26000, "A Little Bird" (v509: formerly
# Herald_of_the_Deepwater, race 211 -> 558 aviak).
#
# ID-KEYED ON PURPOSE. The fleet herald and the newbie greeter share the name
# A_Little_Bird, and NPC scripts resolve zone-dir-before-global plus
# id-before-name (GetQIByNPCQuest in zone/quest_parser_collection.cpp), so a
# name lookup would hand the memory mob to <zone>/A_Little_Bird.pl -- the
# bazaar greeter would pay out newbie rewards, the potimea herald would offer
# an instance, and the subflag would never be written. Keeping a 26000.pl in
# global/ (and the bazaar/ and potimea/ shims) guarantees id dispatch.
#
# Behavior lives once in plugins/NMS_progression_utils.pl (MemorySpawn /
# MemoryHail / MemoryTimer); these files are shims only.
sub EVENT_SPAWN { plugin::MemorySpawn($npc); }
sub EVENT_SAY   { plugin::MemoryHail($client, $npc, $text); }
sub EVENT_TIMER { plugin::MemoryTimer($npc, $timer); }
