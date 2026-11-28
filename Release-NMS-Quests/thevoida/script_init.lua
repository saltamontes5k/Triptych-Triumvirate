-- thevoida encounter bootstraps. The parser runs this file once at zone boot
-- (all versions); each eq.load_encounter creates the Encounter entity and
-- dispatches event_encounter_load in the encounter file -- without it the
-- encounter never binds and Xebuxoruk stands inert. Xebuxoruk's Void
-- arena is thevoida version 24 (moved off the potimea clocktower in v511).
eq.load_encounter("xebuxoruk_clone");
