# Katta Castrum ziggurat Chaotic Manifestations - portal keys for tasks
# 600221-600223.
#
# Fork fix F73 follow-up (custom migration v639). Katta Castrum previously had
# no ziggurat manifestations: the ten 246xxx #Chaotic_Manifestation templates
# spawn only in takd and drop Takish-Hiz loot. v639 adds ten no-loot copies
# (npc 416900-416909, spawngroup 416900, spawn2 416900-416926) at the 27
# ziggurat points in kattacastrum, so this key table runs there and awards the
# 29 keys the three portal tasks need. The takd templates and spawns are
# unchanged and their locations are not in this table.
#
# Credit: Russianranger/Triptych-Triumvirate (fork tip d3b4e7162) for the
# Katta Castrum portal activation work and this key table.
#
# The key is chosen from abs(round(GetX()))_abs(round(GetY())) so one table
# covers the mirrored ziggurats. The v639 spawn signs are reconstructed in
# utils/sql/20261230_katta_ziggurat_manifestations_v639.sql.
#
sub EVENT_KILLED_MERIT {
    my $x = abs(sprintf("%.0f", $npc->GetX()));
    my $y = abs(sprintf("%.0f", $npc->GetY()));
    my $loc = $x . "_" . $y;
    my %ziggurat_keys = (
        "1096_2416" => [32865, 32874],
        "1050_2411" => [32869],
        "2046_2027" => [32868],
        "4503_1857" => [32866],
        "4604_1495" => [32867],
        "4142_2539" => [32870],
        "4129_2522" => [32872],
        "4505_1866" => [32871],
        "3756_3139" => [32873],
        "1966_1968" => [32876],
        "2137_1827" => [32875],
        "4496_1858" => [32884],
        "4148_2544" => [32883],
        "4727_1140" => [32885],
        "1862_4453" => [32881],
        "1132_4732" => [32880],
        "2540_4414" => [32882],
        "1858_4457" => [32878, 32877],
        "1122_4671" => [32879],
        "380_4846"  => [32866],
        "1135_4733" => [32887],
        "1864_4500" => [32886],
        "1136_4724" => [32891],
        "1856_4485" => [32893],
        "382_4858"  => [32889],
        "4466_1846" => [32892, 32894],
        "4650_1117" => [32890]
    );
    return unless exists $ziggurat_keys{$loc};
    return unless $client;
    foreach my $item_id (@{$ziggurat_keys{$loc}}) {
        $client->SummonItem($item_id);
    }
}
