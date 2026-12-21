local epic_disabled = false; -- re-enabled 2026-12-21 (1.5 pass) -- Disabling for omens (epics) cannot reference perl expansion vars from lua.

if not epic_disabled then
    eq.load_encounter('berserkerepic_1_5');
end