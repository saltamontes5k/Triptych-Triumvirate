// Generated 2026-12-25 from utils/sql/20261225_seasonal_floor_v610.sql (keep in sync).
inline const std::string kSeasonalFloorV610 = R"SEASONALFLOOR610(
-- v610 (2026-12-25) -- Seasonal z/floor warning cleanup (follow-up to v608).
--
-- Spawn2: 137 seasonal NPC spawns that still warned MINOR/DROP or MISSING but
-- had a floor at another height are set to that collision-map floor. This includes
-- one-step relocations for kaladima/Myra_Denghop (45010013) and grobb/Gorble (45010023),
-- which had no floor at their exact x/y but a valid floor 10-14u away.
--
-- Ground spawns: all 55 seasonal ground_spawns rows had fix_z=1, which means the
-- literal max_z is used (Object::FixZ is only called when fix_z=0). For the 22 boxes
-- whose 3x3 samples all had a collision floor, set fix_z=0 so the server computes
-- the floor height per random point. The 30 remaining boxes were shrunk to one
-- sampled floor point (min=max, max_z=floor, fix_z=1) because parts of the box
-- had no collision geometry. The 3 boxes with no floor within 600u are left alone:
-- ground_spawns 4033, 4034 (mistythicket) and 460003 (necropolis).
--
-- Reconciliation: all 137 spawn2 rows now report OK under the same collision-map
-- check. 27 MISSING spawns remain untouched: no collision geometry exists within 600u
-- of their x/y (sparse server maps; see tools/reports/seasonal-floor-v610-applied.md).
--
-- Twin: utils/sql/20261225_seasonal_floor_v610.sql (keep in sync).

-- NPC z/floor fixes (137 rows).
UPDATE `spawn2` s
  JOIN (
    SELECT 10940 AS id, -10.97 AS z
    UNION ALL SELECT 40668 AS id, -161 AS z
    UNION ALL SELECT 59028 AS id, -13.03 AS z
    UNION ALL SELECT 107665 AS id, -85.95 AS z
    UNION ALL SELECT 137093 AS id, 455.1 AS z
    UNION ALL SELECT 137094 AS id, 455.1 AS z
    UNION ALL SELECT 137418 AS id, 429.02 AS z
    UNION ALL SELECT 137434 AS id, -129 AS z
    UNION ALL SELECT 137449 AS id, -6.7 AS z
    UNION ALL SELECT 137468 AS id, -48.3 AS z
    UNION ALL SELECT 137487 AS id, -65 AS z
    UNION ALL SELECT 148643 AS id, -129 AS z
    UNION ALL SELECT 148644 AS id, -129 AS z
    UNION ALL SELECT 148654 AS id, -159.53 AS z
    UNION ALL SELECT 148656 AS id, -160.42 AS z
    UNION ALL SELECT 148676 AS id, -96 AS z
    UNION ALL SELECT 148697 AS id, 47.97 AS z
    UNION ALL SELECT 148698 AS id, 0 AS z
    UNION ALL SELECT 148699 AS id, 0 AS z
    UNION ALL SELECT 148700 AS id, 10 AS z
    UNION ALL SELECT 148701 AS id, -2.73 AS z
    UNION ALL SELECT 148702 AS id, 0 AS z
    UNION ALL SELECT 148703 AS id, 73.97 AS z
    UNION ALL SELECT 148704 AS id, -27.56 AS z
    UNION ALL SELECT 148705 AS id, 0 AS z
    UNION ALL SELECT 148706 AS id, 0 AS z
    UNION ALL SELECT 148707 AS id, -0.93 AS z
    UNION ALL SELECT 148708 AS id, 0 AS z
    UNION ALL SELECT 148709 AS id, -186 AS z
    UNION ALL SELECT 148710 AS id, -86.19 AS z
    UNION ALL SELECT 148711 AS id, -206.8 AS z
    UNION ALL SELECT 148763 AS id, -1 AS z
    UNION ALL SELECT 148764 AS id, 0 AS z
    UNION ALL SELECT 250649 AS id, -161 AS z
    UNION ALL SELECT 250658 AS id, -8.28 AS z
    UNION ALL SELECT 2141356 AS id, -10 AS z
    UNION ALL SELECT 45010001 AS id, -129 AS z
    UNION ALL SELECT 45010002 AS id, -128 AS z
    UNION ALL SELECT 45010006 AS id, -53.09 AS z
    UNION ALL SELECT 45010007 AS id, -53.09 AS z
    UNION ALL SELECT 45010008 AS id, -53.09 AS z
    UNION ALL SELECT 45010009 AS id, -53.09 AS z
    UNION ALL SELECT 45010010 AS id, 0 AS z
    UNION ALL SELECT 45010011 AS id, -8.85 AS z
    UNION ALL SELECT 45010014 AS id, -97.97 AS z
    UNION ALL SELECT 45010015 AS id, 121.64 AS z
    UNION ALL SELECT 45010018 AS id, -12 AS z
    UNION ALL SELECT 45010019 AS id, 100.36 AS z
    UNION ALL SELECT 45010020 AS id, 0 AS z
    UNION ALL SELECT 45010021 AS id, 0 AS z
    UNION ALL SELECT 45010024 AS id, -168 AS z
    UNION ALL SELECT 45010025 AS id, 114.41 AS z
    UNION ALL SELECT 45010105 AS id, -131.94 AS z
    UNION ALL SELECT 45010106 AS id, -3.28 AS z
    UNION ALL SELECT 45010107 AS id, -29.32 AS z
    UNION ALL SELECT 45010108 AS id, -46.39 AS z
    UNION ALL SELECT 45010111 AS id, -8.96 AS z
    UNION ALL SELECT 45010112 AS id, 1.43 AS z
    UNION ALL SELECT 45010114 AS id, 275.66 AS z
    UNION ALL SELECT 45020001 AS id, -44.27 AS z
    UNION ALL SELECT 45020002 AS id, -1.87 AS z
    UNION ALL SELECT 45020003 AS id, 25.22 AS z
    UNION ALL SELECT 45020005 AS id, 4.09 AS z
    UNION ALL SELECT 45020007 AS id, -3.84 AS z
    UNION ALL SELECT 45020008 AS id, -43.71 AS z
    UNION ALL SELECT 45020009 AS id, -57.12 AS z
    UNION ALL SELECT 45020011 AS id, -1 AS z
    UNION ALL SELECT 45020012 AS id, 0 AS z
    UNION ALL SELECT 45020013 AS id, 3.42 AS z
    UNION ALL SELECT 45020020 AS id, -4.07 AS z
    UNION ALL SELECT 45020021 AS id, 21.33 AS z
    UNION ALL SELECT 45020022 AS id, -7.84 AS z
    UNION ALL SELECT 45020026 AS id, -157.94 AS z
    UNION ALL SELECT 45020027 AS id, -27.2 AS z
    UNION ALL SELECT 45020029 AS id, -66.23 AS z
    UNION ALL SELECT 45020030 AS id, -3.94 AS z
    UNION ALL SELECT 45020031 AS id, -3.94 AS z
    UNION ALL SELECT 45020032 AS id, -3.94 AS z
    UNION ALL SELECT 45020033 AS id, -3.94 AS z
    UNION ALL SELECT 45020034 AS id, -3.94 AS z
    UNION ALL SELECT 45020035 AS id, -3.94 AS z
    UNION ALL SELECT 45020036 AS id, -3.94 AS z
    UNION ALL SELECT 45020037 AS id, -3.94 AS z
    UNION ALL SELECT 45020038 AS id, -106.36 AS z
    UNION ALL SELECT 45020042 AS id, -160 AS z
    UNION ALL SELECT 45020044 AS id, -129 AS z
    UNION ALL SELECT 45020048 AS id, -38.78 AS z
    UNION ALL SELECT 45020049 AS id, -46.44 AS z
    UNION ALL SELECT 45020050 AS id, -8.75 AS z
    UNION ALL SELECT 45020051 AS id, -23.66 AS z
    UNION ALL SELECT 45020052 AS id, 97.66 AS z
    UNION ALL SELECT 45020053 AS id, 97.71 AS z
    UNION ALL SELECT 45020054 AS id, 110.37 AS z
    UNION ALL SELECT 45020055 AS id, 97.66 AS z
    UNION ALL SELECT 45020056 AS id, -149.5 AS z
    UNION ALL SELECT 45020057 AS id, -149.5 AS z
    UNION ALL SELECT 45020058 AS id, -149.5 AS z
    UNION ALL SELECT 45020059 AS id, -149.5 AS z
    UNION ALL SELECT 45020060 AS id, -344.21 AS z
    UNION ALL SELECT 45020061 AS id, -236 AS z
    UNION ALL SELECT 45020062 AS id, -344.47 AS z
    UNION ALL SELECT 45020063 AS id, -226.29 AS z
    UNION ALL SELECT 45020080 AS id, -38.78 AS z
    UNION ALL SELECT 45020081 AS id, 98.38 AS z
    UNION ALL SELECT 45020082 AS id, -149.5 AS z
    UNION ALL SELECT 45020083 AS id, -344.47 AS z
    UNION ALL SELECT 45020092 AS id, -161 AS z
    UNION ALL SELECT 1500101101 AS id, -26.81 AS z
    UNION ALL SELECT 1500101102 AS id, 5.16 AS z
    UNION ALL SELECT 1500101103 AS id, -25.29 AS z
    UNION ALL SELECT 1500101104 AS id, -17.05 AS z
    UNION ALL SELECT 1500101105 AS id, -113.19 AS z
    UNION ALL SELECT 1500101107 AS id, -38.67 AS z
    UNION ALL SELECT 1500101108 AS id, -67.77 AS z
    UNION ALL SELECT 1500101109 AS id, -64.22 AS z
    UNION ALL SELECT 1500101110 AS id, 276.41 AS z
    UNION ALL SELECT 1500101111 AS id, 276.41 AS z
    UNION ALL SELECT 1500101112 AS id, 276.41 AS z
    UNION ALL SELECT 1500101113 AS id, 276.41 AS z
    UNION ALL SELECT 1500101114 AS id, -231.72 AS z
    UNION ALL SELECT 1500101115 AS id, 459.04 AS z
    UNION ALL SELECT 1500101116 AS id, 114.22 AS z
    UNION ALL SELECT 1500101117 AS id, -337.03 AS z
    UNION ALL SELECT 1500101118 AS id, 114.22 AS z
    UNION ALL SELECT 1500101119 AS id, 10.63 AS z
    UNION ALL SELECT 1500101121 AS id, -337.03 AS z
    UNION ALL SELECT 1500101122 AS id, -337.03 AS z
    UNION ALL SELECT 1500101124 AS id, 0 AS z
    UNION ALL SELECT 1500101125 AS id, 0 AS z
    UNION ALL SELECT 1500101126 AS id, 0 AS z
    UNION ALL SELECT 1500101127 AS id, -12.34 AS z
    UNION ALL SELECT 1500101128 AS id, 2 AS z
    UNION ALL SELECT 1500101129 AS id, 5 AS z
    UNION ALL SELECT 1500101131 AS id, 5.11 AS z
    UNION ALL SELECT 1520028450 AS id, -93.22 AS z
  ) f ON f.id = s.id
   SET s.z = f.z;
UPDATE `spawn2` SET `x` = 220, `y` = 210, `z` = 10 WHERE `id` = 45010013;
UPDATE `spawn2` SET `x` = 90, `y` = 75, `z` = 15.98 WHERE `id` = 45010023;

-- Ground spawns with all 9 samples on a floor: enable per-point FixZ.
UPDATE `ground_spawns` SET `fix_z` = 0 WHERE `id` IN (4002,4003,4008,4020,4023,4025,4026,4028,4029,4030,4031,4032,4035,4037,4038,4040,4041,4042,4043,1500102003,1500102005,1520007441);

-- 30 partial/no-floor boxes: pin to one sampled collision floor point.
UPDATE `ground_spawns` SET `min_x`=-216.5, `max_x`=-216.5, `min_y`=-276.75, `max_y`=-276.75, `max_z`=109.32, `fix_z`=1 WHERE `id`=4001;
UPDATE `ground_spawns` SET `min_x`=216.5, `max_x`=216.5, `min_y`=-156.75, `max_y`=-156.75, `max_z`=63.08, `fix_z`=1 WHERE `id`=4004;
UPDATE `ground_spawns` SET `min_x`=-356.5, `max_x`=-356.5, `min_y`=489.75, `max_y`=489.75, `max_z`=0, `fix_z`=1 WHERE `id`=4005;
UPDATE `ground_spawns` SET `min_x`=-125.5, `max_x`=-125.5, `min_y`=509.75, `max_y`=509.75, `max_z`=0, `fix_z`=1 WHERE `id`=4006;
UPDATE `ground_spawns` SET `min_x`=95.5, `max_x`=95.5, `min_y`=503.75, `max_y`=503.75, `max_z`=0, `fix_z`=1 WHERE `id`=4007;
UPDATE `ground_spawns` SET `min_x`=-380.4, `max_x`=-380.4, `min_y`=-483.37, `max_y`=-483.37, `max_z`=17, `fix_z`=1 WHERE `id`=4009;
UPDATE `ground_spawns` SET `min_x`=-262.8, `max_x`=-262.8, `min_y`=-469.37, `max_y`=-469.37, `max_z`=16, `fix_z`=1 WHERE `id`=4010;
UPDATE `ground_spawns` SET `min_x`=-195.2, `max_x`=-195.2, `min_y`=-419.37, `max_y`=-419.37, `max_z`=34, `fix_z`=1 WHERE `id`=4011;
UPDATE `ground_spawns` SET `min_x`=-137.6, `max_x`=-137.6, `min_y`=-359.37, `max_y`=-359.37, `max_z`=61.44, `fix_z`=1 WHERE `id`=4012;
UPDATE `ground_spawns` SET `min_x`=-390.4, `max_x`=-390.4, `min_y`=100.37, `max_y`=100.37, `max_z`=10.64, `fix_z`=1 WHERE `id`=4013;
UPDATE `ground_spawns` SET `min_x`=-262.8, `max_x`=-262.8, `min_y`=130.37, `max_y`=130.37, `max_z`=14, `fix_z`=1 WHERE `id`=4014;
UPDATE `ground_spawns` SET `min_x`=-145.2, `max_x`=-145.2, `min_y`=130.37, `max_y`=130.37, `max_z`=0, `fix_z`=1 WHERE `id`=4015;
UPDATE `ground_spawns` SET `min_x`=-27.6, `max_x`=-27.6, `min_y`=132.37, `max_y`=132.37, `max_z`=12.58, `fix_z`=1 WHERE `id`=4016;
UPDATE `ground_spawns` SET `min_x`=-197.49, `max_x`=-197.49, `min_y`=-161.77, `max_y`=-161.77, `max_z`=-119.94, `fix_z`=1 WHERE `id`=4017;
UPDATE `ground_spawns` SET `min_x`=-90.33, `max_x`=-90.33, `min_y`=-161.77, `max_y`=-161.77, `max_z`=-110.97, `fix_z`=1 WHERE `id`=4018;
UPDATE `ground_spawns` SET `min_x`=10.83, `max_x`=10.83, `min_y`=-157.77, `max_y`=-157.77, `max_z`=-70.74, `fix_z`=1 WHERE `id`=4019;
UPDATE `ground_spawns` SET `min_x`=-157.49, `max_x`=-157.49, `min_y`=266.91, `max_y`=266.91, `max_z`=-23.36, `fix_z`=1 WHERE `id`=4021;
UPDATE `ground_spawns` SET `min_x`=-92.33, `max_x`=-92.33, `min_y`=266.91, `max_y`=266.91, `max_z`=-70.22, `fix_z`=1 WHERE `id`=4022;
UPDATE `ground_spawns` SET `min_x`=123.99, `max_x`=123.99, `min_y`=270.91, `max_y`=270.91, `max_z`=17, `fix_z`=1 WHERE `id`=4024;
UPDATE `ground_spawns` SET `min_x`=720.72, `max_x`=720.72, `min_y`=-2254.97, `max_y`=-2254.97, `max_z`=38.77, `fix_z`=1 WHERE `id`=4027;
UPDATE `ground_spawns` SET `min_x`=55, `max_x`=55, `min_y`=20, `max_y`=20, `max_z`=-119.94, `fix_z`=1 WHERE `id`=4036;
UPDATE `ground_spawns` SET `min_x`=270, `max_x`=270, `min_y`=-3500, `max_y`=-3500, `max_z`=275.66, `fix_z`=1 WHERE `id`=4039;
UPDATE `ground_spawns` SET `min_x`=-203, `max_x`=-203, `min_y`=-380, `max_y`=-380, `max_z`=4.32, `fix_z`=1 WHERE `id`=4044;
UPDATE `ground_spawns` SET `min_x`=-1829, `max_x`=-1829, `min_y`=677, `max_y`=677, `max_z`=-0.62, `fix_z`=1 WHERE `id`=4045;
UPDATE `ground_spawns` SET `min_x`=-130, `max_x`=-130, `min_y`=-700, `max_y`=-700, `max_z`=48.97, `fix_z`=1 WHERE `id`=460001;
UPDATE `ground_spawns` SET `min_x`=-2337, `max_x`=-2337, `min_y`=256, `max_y`=256, `max_z`=66.12, `fix_z`=1 WHERE `id`=460002;
UPDATE `ground_spawns` SET `min_x`=1300, `max_x`=1300, `min_y`=925, `max_y`=925, `max_z`=-610, `fix_z`=1 WHERE `id`=1500102001;
UPDATE `ground_spawns` SET `min_x`=400, `max_x`=400, `min_y`=-40, `max_y`=-40, `max_z`=299.6, `fix_z`=1 WHERE `id`=1500102002;
UPDATE `ground_spawns` SET `min_x`=1800, `max_x`=1800, `min_y`=-200, `max_y`=-200, `max_z`=97.2, `fix_z`=1 WHERE `id`=1500102004;
UPDATE `ground_spawns` SET `min_x`=1450, `max_x`=1450, `min_y`=1750, `max_y`=1750, `max_z`=401.39, `fix_z`=1 WHERE `id`=1500102006;
)SEASONALFLOOR610";
