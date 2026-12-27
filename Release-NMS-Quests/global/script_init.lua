require("string_ext");
require("command");
require("client_ext");
require("mob_ext");
require("npc_ext");
require("entity_list_ext");
require("general_ext");
require("bit");
require("directional");
-- instance_version.* names used by the delve/stillmoon/thenest/thundercrest script_init files
require("constants/instance_versions");

-- Armour glamour looks: material-only armour glamours shown to every client, not just the wearer.
eq.load_encounter("glamour_looks");
