# Wake of Tranquility (Quellious' Wand of Tranquility, blessing task 700181)
#
# Intentionally inert. Spell 1541 is a level-1 AE pacify; it cannot land on
# the level 55/70/75 NPCs in this task. The wand click is credited, and the
# canonical Alla 4832 dialogue is emitted, in global/global_player.pl's
# EVENT_ITEM_CLICK_CAST_CLIENT handler. Keeping this hook empty means a
# landed calm can never double-credit or double-message those steps.

sub EVENT_SPELL_EFFECT_NPC {
    return;
}
