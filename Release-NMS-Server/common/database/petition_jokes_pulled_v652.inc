// Generated 2027-01-01 from utils/sql/20270101_petition_jokes_pulled_v652.sql (keep in sync).
// v652 pulls the two legacy joke petitions (tester accounts; name guard hashed) —
// the v649 delete was lost when a concurrent build compiled the pre-amendment
// manifest during the 12-31 bounce, so v649 normalized the rows without
// removing them; the manifest check is kept in
// database_update_manifest_custom.cpp.

inline const std::string kPetitionJokesPulledV652 =
R"PETJOKESV652(-- v652 (2027-01-01) -- Petition queue: pull the two legacy joke petitions
-- (maintainer ruling 2026-12-31). v649 was amended to delete these rows, but
-- the concurrent build that applied it compiled the pre-amendment manifest,
-- so the rows were normalized without being removed. This deletes them with
-- the same guards; full-row restores live in the v649 rollback twin.
DELETE FROM petitions
WHERE petid IN (28, 29)
  AND SHA2(LOWER(charname), 256) IN ('7f7e22dbd801bc211fe19717b614ed438cc3978f5c2e19952d65e6deffe1b873', '47f32be25346c6a1fb748b212845001a590e09617c7f02587aeb52e3f6ae8894');
)PETJOKESV652";
