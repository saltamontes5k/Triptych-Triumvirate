-- AA strike damage scaling.
--
-- Ported from Ascendant-Server server/mods/ascendant_aa_scaling.lua (2026-12-04).
-- Their DB damage values were tuned for level 85-95 Live, but the same ranks are
-- available here at level 70: scale each listed damage base from MIN_PCT at level
-- 70 linearly to 100% at the level it was designed for. Raising the level cap
-- raises the damage on its own; only the damage base slots listed below change.
--
-- EQS's spells_new has three different damage bases from Ascendant's copy:
--   21812 Turn Undead        -24750 (Asc -16500), full 85
--   32345 Turn Undead        -48750 (Asc -32500), full 90
--   33919 Turn Summoned       -6750 (Asc  -4500), full 95
-- The keys below are EQS's values. Other slots (hate, stun, etc.) are untouched.
local MIN_LEVEL = 70
local MIN_PCT   = 0.20

-- spell_id = { full = level at which the tuned damage applies,
--              dmg = the damage base values to scale, name = for reading only }
local SCALED = {
	[32377] = { full = 90, dmg = { [-22500] = true }, name = "Virulent Strike (Virulent Talon proc), 22500" },
	[38137] = { full = 95, dmg = { [-10275] = true }, name = "Force of Flame, 10275" },
	[38140] = { full = 95, dmg = { [-10275] = true }, name = "Force of Ice, 10275" },
	[30800] = { full = 90, dmg = { [-8500] = true }, name = "Disruptive Persecution, 8500" },
	[23536] = { full = 85, dmg = { [-5000] = true }, name = "Disruptive Persecution, 5000" },
	[32353] = { full = 90, dmg = { [-4600] = true, [-2650] = true }, name = "Storm Strike, 4600 + 2650" },
	[32154] = { full = 90, dmg = { [-4000] = true }, name = "Inquisitor's Judgment Effect, 4000" },
	[32345] = { full = 90, dmg = { [-48750] = true }, name = "Turn Undead, 48750 (EQS base)" },
	[21812] = { full = 85, dmg = { [-24750] = true }, name = "Turn Undead, 24750 (EQS base)" },
	[33919] = { full = 95, dmg = { [-6750] = true }, name = "Turn Summoned, 6750 (EQS base)" },
}

-- Formulas these spells use: 0/100 = flat base. Anything else falls back to the normal code.
local FLAT = { [0] = true, [100] = true }

function CalcSpellEffectValue_formula(e)
	local s = SCALED[e.spell_id]
	if s == nil or not FLAT[e.formula] or not s.dmg[e.base_value] then
		e.IgnoreDefault = false
		return e
	end
	local lvl = e.caster_level
	if lvl >= s.full then
		e.IgnoreDefault = false
		return e
	end
	local pct = MIN_PCT
	if lvl > MIN_LEVEL then
		pct = MIN_PCT + (1.0 - MIN_PCT) * (lvl - MIN_LEVEL) / (s.full - MIN_LEVEL)
	end
	local v = math.floor(-e.base_value * pct + 0.5)
	if v < 1 then v = 1 end
	e.IgnoreDefault = true
	e.ReturnValue = -v
	return e
end
