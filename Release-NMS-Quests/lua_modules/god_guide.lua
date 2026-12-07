-- Gates of Discord progression guide, shared by the Abysmal Sea dialogue
-- (Saney Jakis) and the clicky guide item (global/items/9015301.lua).

local M = {}

M.CLICKY_ID = 9015301

M.sections = {
    "GoD GUIDE 1/6 - OVERVIEW / BREAKDOWN IN COMMUNICATION: " ..
    "Begin in the Abysmal Sea with Fezbin Fizzles. Speak to Taminoa Bialu, Vaifan Cogswin and " ..
    "L`diava Rexxen, complete their scouting reports, then return to Fezbin. Beanalle Banoam " ..
    "then sends you for the four Shards of Dark Matter from Qvic, Inktu'ta, Txevu and Tacvi. " ..
    "Fezbin Fizzles replaces a lost BiC stone or sealer; the shards go to Beanalle.",

    "GoD GUIDE 2/6 - GROUP INSTANCES: " ..
    "In Barindu, Apprentice Udranda opens the way. The Sewers of Nihilia: Purifying Plant is " ..
    "first (destroy the aged stonemites, then the Ancient Kayserops). Then Vxed - speak to " ..
    "Stonespiritist Ekikoa - and Tipt - solve Rikabi the Riddler's riddle. Finish with the " ..
    "Outer Regions scouting report and return to Vaifan Cogswin with the charged power pack.",

    "GoD GUIDE 3/6 - KOD'TAZ: " ..
    "Speak to Kevren Nalavat, then Tublik Narwethar. Complete the three group Ikkinz trials " ..
    "(Gazak Klelkek, Maroley Nazuey, Kenra Kalekkio). Static events: Temple of the Damned " ..
    "(/open the bones), Pit of the Lost (collect four Minor Relics of Energy from the Forlorn " ..
    "Relic Devotee, combine in Tublik's Bag, then kill the Ageless Relic Protector), and the " ..
    "Summoner Ring (nine Pixtt Priest Summoners, then the Grand Summoner).",

    "GoD GUIDE 4/6 - IKKINZ RAIDS: " ..
    "Tublik Narwethar opens the three Ikkinz sanctuaries: Righteousness, Glorification " ..
    "(root the Guardian, kill the Glorified Bolsterers) and Transcendence. The Sentinel of " ..
    "the Altar opens the fourth, the Antechamber of Destruction. The Stalwart Caretaker " ..
    "handles the research step even when your trio has no intelligence caster.",

    "GoD GUIDE 5/6 - UQUA / QVIC / INKTU'TA: " ..
    "Jerimo Jiao in Yxtta opens Uqua, the Ocean God Chantry. Carry an item of Destructive " ..
    "Protection for the Aura of Destruction. Kill the Guardian of Destruction before Vrex " ..
    "Barxt Qurat, then hail the Specter of Barxt for the Fragment of the High Temple. " ..
    "With that Fragment and the Sliver from Kod'Taz, the Kod'Taz and Yxtta barriers (or " ..
    "Madronoa in Natimbi) let you into Qvic. In Inktu'ta, clear Kelekdrix, the stonemite " ..
    "exiles, the clay monoliths (save or let Jomica die) and Noqufiel's Cursecaller event; " ..
    "hail An Ancient Sentinel for the Splinter of the High Temple.",

    "GoD GUIDE 6/6 - TXEVU / TACVI: " ..
    "Hand the Sliver, Fragment and Splinter to Brevik Kalaner in Abysmal Sea for the Cipher " ..
    "of Txevu. Txevu: free the Ukun Bloodfeaster, kill the bearers that empower the Ancient " ..
    "Cragbeast Matriarch, then the Matriarch herself, then Zun`Muram Tkarish Zyk - keep the " ..
    "Ikaav Ritualists alive to slow his adds. Tacvi: Pixtt Xxeric Kex, Pixtt Kretv Krakxt, " ..
    "Pixtt Riel Tavas, Zun`Muram Kvxe Pirik (balance the four scales; hail a scale to force " ..
    "the check), Zun`Muram Shaldn Boc, Zun`Muram Mordl Delt, Zun`Muram Yihst Vor, then " ..
    "Tunat`Muram Cuu Vauax. Each boss has its own 14 hour lockout; the zone does not share " ..
    "one. Tunat's memory opens Omens of War and half of Depths of Darkhollow.",
}

function M.show(client)
    if client == nil then return end
    for _, text in ipairs(M.sections) do
        client:Message(MT.Yellow, text)
    end
end

return M
